// SurvivalDosGuri - Inventário em grid com stack e peso (replicado só para o dono)

#include "Survival/Items/SurvivalInventoryComponent.h"
#include "Survival/Items/SurvivalItemPickup.h"
#include "Survival/SurvivalStatsComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

namespace
{
	constexpr float MessageDuration = 2.5f;
}

USurvivalInventoryComponent::USurvivalInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void USurvivalInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority())
	{
		Slots.SetNum(Columns * Rows);
	}
}

void USurvivalInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Os outros jogadores não precisam saber o que tem na sua mochila
	DOREPLIFETIME_CONDITION(USurvivalInventoryComponent, Slots, COND_OwnerOnly);
	DOREPLIFETIME(USurvivalInventoryComponent, EquippedItem);
}

void USurvivalInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateFocus();
}

// ================== Consulta ==================

float USurvivalInventoryComponent::GetTotalWeight() const
{
	float Total = 0.f;
	for (const FSurvivalInventorySlot& Slot : Slots)
	{
		if (const FSurvivalItemDef* Def = SurvivalItems::Find(Slot.ItemId))
		{
			Total += Def->Weight * Slot.Count;
		}
	}
	return Total;
}

int32 USurvivalInventoryComponent::CountItem(FName ItemId) const
{
	int32 Total = 0;
	for (const FSurvivalInventorySlot& Slot : Slots)
	{
		if (Slot.ItemId == ItemId)
		{
			Total += Slot.Count;
		}
	}
	return Total;
}

int32 USurvivalInventoryComponent::GetRoomFor(FName ItemId) const
{
	const FSurvivalItemDef* Def = SurvivalItems::Find(ItemId);
	if (!Def)
	{
		return 0;
	}

	// Espaço: o que falta nos stacks do mesmo item + slots vazios
	int32 BySpace = 0;
	for (const FSurvivalInventorySlot& Slot : Slots)
	{
		if (Slot.IsEmpty())
		{
			BySpace += Def->MaxStack;
		}
		else if (Slot.ItemId == ItemId)
		{
			BySpace += FMath::Max(Def->MaxStack - Slot.Count, 0);
		}
	}

	// Peso: não passa do máximo
	int32 ByWeight = MAX_int32;
	if (Def->Weight > 0.f)
	{
		const float FreeWeight = MaxWeight - GetTotalWeight();
		ByWeight = FMath::Max(FMath::FloorToInt((FreeWeight + KINDA_SMALL_NUMBER) / Def->Weight), 0);
	}

	return FMath::Min(BySpace, ByWeight);
}

bool USurvivalInventoryComponent::HasRecentMessage() const
{
	const UWorld* World = GetWorld();
	return World && !LastMessage.IsEmpty() && (World->GetTimeSeconds() - LastMessageTime) < MessageDuration;
}

// ================== Servidor ==================

int32 USurvivalInventoryComponent::AddItem(FName ItemId, int32 Count)
{
	const FSurvivalItemDef* Def = SurvivalItems::Find(ItemId);
	if (!GetOwner()->HasAuthority() || !Def || Count <= 0)
	{
		return Count;
	}

	int32 ToAdd = FMath::Min(Count, GetRoomFor(ItemId));
	const int32 Leftover = Count - ToAdd;

	// 1º completa os stacks que já existem
	for (FSurvivalInventorySlot& Slot : Slots)
	{
		if (ToAdd <= 0)
		{
			break;
		}
		if (Slot.ItemId == ItemId && Slot.Count < Def->MaxStack)
		{
			const int32 Moved = FMath::Min(ToAdd, Def->MaxStack - Slot.Count);
			Slot.Count += Moved;
			ToAdd -= Moved;
		}
	}

	// 2º usa slots vazios
	for (FSurvivalInventorySlot& Slot : Slots)
	{
		if (ToAdd <= 0)
		{
			break;
		}
		if (Slot.IsEmpty())
		{
			const int32 Moved = FMath::Min(ToAdd, Def->MaxStack);
			Slot.ItemId = ItemId;
			Slot.Count = Moved;
			ToAdd -= Moved;
		}
	}

	if (Leftover != Count)
	{
		NotifyChanged();
	}
	return Leftover;
}

bool USurvivalInventoryComponent::RemoveItem(FName ItemId, int32 Count)
{
	if (!GetOwner()->HasAuthority() || Count <= 0 || CountItem(ItemId) < Count)
	{
		return false;
	}

	// Tira dos últimos slots primeiro
	for (int32 i = Slots.Num() - 1; i >= 0 && Count > 0; --i)
	{
		FSurvivalInventorySlot& Slot = Slots[i];
		if (Slot.ItemId == ItemId)
		{
			const int32 Taken = FMath::Min(Count, Slot.Count);
			Slot.Count -= Taken;
			Count -= Taken;
			if (Slot.Count <= 0)
			{
				Slot.Clear();
			}
		}
	}
	NotifyChanged();
	return true;
}

void USurvivalInventoryComponent::DropAll()
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}

	const FVector Center = GetOwner()->GetActorLocation();
	int32 Index = 0;
	for (FSurvivalInventorySlot& Slot : Slots)
	{
		if (!Slot.IsEmpty())
		{
			// Espalha em círculo em volta do corpo
			const float Angle = Index * 2.399f; // "ângulo dourado": não empilha
			const float Radius = 40.f + 12.f * Index;
			const FVector Offset(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.f);
			ASurvivalItemPickup::SpawnDropped(GetWorld(), Slot.ItemId, Slot.Count, Center + Offset);
			Slot.Clear();
			++Index;
		}
	}
	if (Index > 0)
	{
		NotifyChanged();
	}
}

void USurvivalInventoryComponent::NotifyChanged()
{
	ValidateEquipped();
	OnInventoryChanged.Broadcast();
}

void USurvivalInventoryComponent::ValidateEquipped()
{
	if (GetOwner()->HasAuthority() && !EquippedItem.IsNone() && CountItem(EquippedItem) <= 0)
	{
		EquippedItem = NAME_None;
	}
}

void USurvivalInventoryComponent::OnRep_Slots()
{
	NotifyChanged();
}

// ================== Pedidos do jogador ==================

void USurvivalInventoryComponent::RequestPickupFocused()
{
	if (ASurvivalItemPickup* Pickup = FocusedPickup.Get())
	{
		ServerPickup(Pickup);
	}
}

void USurvivalInventoryComponent::ServerPickup_Implementation(ASurvivalItemPickup* Pickup)
{
	const USurvivalStatsComponent* Stats = GetOwner()->FindComponentByClass<USurvivalStatsComponent>();
	if (!IsValid(Pickup) || (Stats && Stats->IsDead()))
	{
		return;
	}

	// O servidor confere a distância (o cliente poderia mentir)
	const float MaxDist = PickupRange + 150.f;
	if (FVector::DistSquared(Pickup->GetActorLocation(), GetOwner()->GetActorLocation()) > FMath::Square(MaxDist))
	{
		return;
	}

	const int32 Leftover = AddItem(Pickup->ItemId, Pickup->Count);
	if (Leftover <= 0)
	{
		Pickup->Destroy();
	}
	else
	{
		if (Leftover < Pickup->Count)
		{
			Pickup->SetItem(Pickup->ItemId, Leftover);
		}
		// Não coube: foi o peso ou o espaço?
		const FSurvivalItemDef* Def = SurvivalItems::Find(Pickup->ItemId);
		const bool bTooHeavy = Def && GetTotalWeight() + Def->Weight > MaxWeight + KINDA_SMALL_NUMBER;
		ShowMessage(bTooHeavy ? TEXT("Muito peso!") : TEXT("Mochila cheia!"));
	}
}

void USurvivalInventoryComponent::RequestUseSlot(int32 SlotIndex)
{
	ServerUseSlot(SlotIndex);
}

void USurvivalInventoryComponent::ServerUseSlot_Implementation(int32 SlotIndex)
{
	if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty())
	{
		return;
	}

	FSurvivalInventorySlot& Slot = Slots[SlotIndex];
	const FSurvivalItemDef* Def = SurvivalItems::Find(Slot.ItemId);
	USurvivalStatsComponent* Stats = GetOwner()->FindComponentByClass<USurvivalStatsComponent>();
	if (!Def || !Stats || Stats->IsDead())
	{
		return;
	}
	// Arma branca: "usar" = equipar / guardar
	if (Def->bIsMeleeWeapon)
	{
		const bool bEquip = EquippedItem != Def->Id;
		EquippedItem = bEquip ? Def->Id : NAME_None;
		const FString Name = Def->DisplayName.ToString();
		ShowMessage(bEquip ? FString::Printf(TEXT("Na mão: %s  (F para golpear)"), *Name) : FString::Printf(TEXT("Guardou: %s"), *Name));
		NotifyChanged();
		return;
	}

	if (!Def->IsUsable())
	{
		ShowMessage(FString::Printf(TEXT("%s não pode ser usado"), *Def->DisplayName.ToString()));
		return;
	}

	if (Def->Hunger > 0.f)
	{
		Stats->Eat(Def->Hunger);
	}
	if (Def->Thirst > 0.f)
	{
		Stats->Drink(Def->Thirst);
	}
	if (Def->HealAmount > 0.f)
	{
		Stats->AddHealOverTime(Def->HealAmount, Def->HealDuration);
	}

	Slot.Count -= 1;
	if (Slot.Count <= 0)
	{
		Slot.Clear();
	}
	NotifyChanged();
}

void USurvivalInventoryComponent::RequestDropSlot(int32 SlotIndex, int32 Count)
{
	ServerDropSlot(SlotIndex, Count);
}

void USurvivalInventoryComponent::ServerDropSlot_Implementation(int32 SlotIndex, int32 Count)
{
	if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty())
	{
		return;
	}

	FSurvivalInventorySlot& Slot = Slots[SlotIndex];
	const int32 ToDrop = (Count <= 0) ? Slot.Count : FMath::Min(Count, Slot.Count);

	if (ASurvivalItemPickup::SpawnDropped(GetWorld(), Slot.ItemId, ToDrop, GetDropLocation()))
	{
		Slot.Count -= ToDrop;
		if (Slot.Count <= 0)
		{
			Slot.Clear();
		}
		NotifyChanged();
	}
}

void USurvivalInventoryComponent::RequestMoveSlot(int32 FromIndex, int32 ToIndex)
{
	ServerMoveSlot(FromIndex, ToIndex);
}

void USurvivalInventoryComponent::ServerMoveSlot_Implementation(int32 FromIndex, int32 ToIndex)
{
	if (FromIndex == ToIndex || !Slots.IsValidIndex(FromIndex) || !Slots.IsValidIndex(ToIndex) || Slots[FromIndex].IsEmpty())
	{
		return;
	}

	FSurvivalInventorySlot& From = Slots[FromIndex];
	FSurvivalInventorySlot& To = Slots[ToIndex];

	if (To.ItemId == From.ItemId)
	{
		// Mesmo item: junta o que couber no stack de destino
		const FSurvivalItemDef* Def = SurvivalItems::Find(From.ItemId);
		const int32 Moved = Def ? FMath::Min(From.Count, Def->MaxStack - To.Count) : 0;
		To.Count += Moved;
		From.Count -= Moved;
		if (From.Count <= 0)
		{
			From.Clear();
		}
	}
	else
	{
		// Item diferente ou vazio: troca de lugar
		Swap(From, To);
	}
	NotifyChanged();
}

// ================== Mensagens e foco ==================

void USurvivalInventoryComponent::ShowMessage(const FString& Message)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (Pawn && Pawn->IsLocallyControlled())
	{
		ClientShowMessage_Implementation(Message);
	}
	else
	{
		ClientShowMessage(Message);
	}
}

void USurvivalInventoryComponent::ClientShowMessage_Implementation(const FString& Message)
{
	LastMessage = Message;
	LastMessageTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void USurvivalInventoryComponent::UpdateFocus()
{
	FocusedPickup = nullptr;

	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !Pawn->IsLocallyControlled())
	{
		return;
	}
	if (const USurvivalStatsComponent* Stats = Pawn->FindComponentByClass<USurvivalStatsComponent>(); Stats && Stats->IsDead())
	{
		return;
	}

	// Raio "grosso" saindo da câmera, para não precisar mirar com precisão
	FVector ViewLocation;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector End = ViewLocation + ViewRotation.Vector() * PickupRange;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ItemFocus), false, GetOwner());
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, ViewLocation, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(12.f), Params))
	{
		FocusedPickup = Cast<ASurvivalItemPickup>(Hit.GetActor());
	}
}

FVector USurvivalInventoryComponent::GetDropLocation() const
{
	const AActor* Owner = GetOwner();
	return Owner->GetActorLocation() + Owner->GetActorForwardVector() * 80.f;
}
