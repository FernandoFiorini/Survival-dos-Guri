// SurvivalDosGuri - Golpe corpo a corpo (soco, faca, machado). Silencioso e gasta stamina.

#include "Survival/Combat/SurvivalMeleeComponent.h"
#include "Survival/SurvivalStatsComponent.h"
#include "Survival/Items/SurvivalInventoryComponent.h"
#include "Survival/Items/SurvivalItemTypes.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	constexpr float SwingVisualTime = 0.25f;
	constexpr float HitMarkerTime = 0.35f;
}

USurvivalMeleeComponent::USurvivalMeleeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

FSurvivalMeleeStats USurvivalMeleeComponent::GetCurrentStats() const
{
	const USurvivalInventoryComponent* Inventory = GetOwner()->FindComponentByClass<USurvivalInventoryComponent>();
	const FSurvivalItemDef* Def = Inventory ? SurvivalItems::Find(Inventory->GetEquippedItem()) : nullptr;

	FSurvivalMeleeStats Stats;
	if (Def && Def->bIsMeleeWeapon)
	{
		Stats.Damage = Def->MeleeDamage;
		Stats.Range = Def->MeleeRange;
		Stats.StaminaCost = Def->MeleeStaminaCost;
		Stats.Cooldown = Def->MeleeCooldown;
		Stats.Windup = Def->MeleeWindup;
		Stats.NoiseRange = Def->MeleeNoiseRange;
	}
	else
	{
		Stats.Damage = FistDamage;
		Stats.Range = FistRange;
		Stats.StaminaCost = FistStaminaCost;
		Stats.Cooldown = FistCooldown;
		Stats.Windup = FistWindup;
		Stats.NoiseRange = FistNoiseRange;
	}
	return Stats;
}

FText USurvivalMeleeComponent::GetCurrentWeaponName() const
{
	const USurvivalInventoryComponent* Inventory = GetOwner()->FindComponentByClass<USurvivalInventoryComponent>();
	const FSurvivalItemDef* Def = Inventory ? SurvivalItems::Find(Inventory->GetEquippedItem()) : nullptr;
	return Def ? Def->DisplayName : FText::FromString(TEXT("Soco"));
}

float USurvivalMeleeComponent::GetStaminaCost(const FSurvivalMeleeStats& Stats) const
{
	const USurvivalStatsComponent* SurvivalStats = GetOwner()->FindComponentByClass<USurvivalStatsComponent>();
	return Stats.StaminaCost * (SurvivalStats ? SurvivalStats->GetStaminaCostMultiplier() : 1.f);
}

bool USurvivalMeleeComponent::IsOwnerBusy() const
{
	const USurvivalStatsComponent* SurvivalStats = GetOwner()->FindComponentByClass<USurvivalStatsComponent>();
	const USurvivalInventoryComponent* Inventory = GetOwner()->FindComponentByClass<USurvivalInventoryComponent>();
	return (SurvivalStats && SurvivalStats->IsDead()) || (Inventory && Inventory->bListOpen);
}

// ================== Jogador local ==================

void USurvivalMeleeComponent::RequestAttack()
{
	const UWorld* World = GetWorld();
	if (!World || IsOwnerBusy())
	{
		return;
	}

	const FSurvivalMeleeStats Stats = GetCurrentStats();
	const double Now = World->GetTimeSeconds();
	if (Now - LocalLastAttackTime < Stats.Cooldown)
	{
		return; // ainda recuperando do último golpe
	}

	// Sem fôlego não golpeia (o servidor confere de novo)
	const USurvivalStatsComponent* SurvivalStats = GetOwner()->FindComponentByClass<USurvivalStatsComponent>();
	if (SurvivalStats && SurvivalStats->GetStamina() < GetStaminaCost(Stats))
	{
		return;
	}

	LocalLastAttackTime = Now;
	LocalLastCooldown = Stats.Cooldown;
	ServerAttack();
}

float USurvivalMeleeComponent::GetSwingAlpha() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.f;
	}
	const float T = static_cast<float>(World->GetTimeSeconds() - LocalLastAttackTime) / SwingVisualTime;
	return (T >= 0.f && T <= 1.f) ? FMath::Sin(T * PI) : 0.f;
}

bool USurvivalMeleeComponent::HasRecentHit() const
{
	const UWorld* World = GetWorld();
	return World && (World->GetTimeSeconds() - LastHitTime) < HitMarkerTime;
}

void USurvivalMeleeComponent::ClientHitConfirmed_Implementation(bool bKilled)
{
	LastHitTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	bLastHitKilled = bKilled;
}

// ================== Servidor ==================

void USurvivalMeleeComponent::ServerAttack_Implementation()
{
	UWorld* World = GetWorld();
	if (!World || IsOwnerBusy() || World->GetTimerManager().IsTimerActive(WindupTimer))
	{
		return;
	}

	const FSurvivalMeleeStats Stats = GetCurrentStats();
	const double Now = World->GetTimeSeconds();

	// Tolerância de 20% para o atraso da rede
	if (Now - ServerLastAttackTime < Stats.Cooldown * 0.8f)
	{
		return;
	}

	USurvivalStatsComponent* SurvivalStats = GetOwner()->FindComponentByClass<USurvivalStatsComponent>();
	if (SurvivalStats && !SurvivalStats->ConsumeStamina(GetStaminaCost(Stats)))
	{
		return;
	}

	ServerLastAttackTime = Now;
	PendingStats = Stats;

	if (Stats.Windup > 0.f)
	{
		World->GetTimerManager().SetTimer(WindupTimer, this, &USurvivalMeleeComponent::PerformHit, Stats.Windup, false);
	}
	else
	{
		PerformHit();
	}
}

void USurvivalMeleeComponent::PerformHit()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || IsOwnerBusy())
	{
		return;
	}

	// Da altura dos olhos para onde o jogador está olhando (o servidor conhece a mira do jogador)
	const FVector Start = Pawn->GetPawnViewLocation();
	const FVector Direction = Pawn->GetBaseAimRotation().Vector();
	const FVector End = Start + Direction * PendingStats.Range;

	// Acerta o primeiro que estiver no caminho: pessoa, boneco, objeto ou parede
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MeleeSwing), false, Pawn);

	FHitResult Hit;
	if (!GetWorld()->SweepSingleByObjectType(Hit, Start, End, FQuat::Identity, Objects, FCollisionShape::MakeSphere(SweepRadius), Params))
	{
		return; // golpe no ar: sem barulho
	}

	// Barulho baixo, só de perto (zumbis vão usar isto na Etapa 3.3)
	Pawn->MakeNoise(1.f, Pawn, Hit.ImpactPoint, PendingStats.NoiseRange);

	AActor* Target = Hit.GetActor();
	if (!Target || !Target->CanBeDamaged())
	{
		return;
	}

	const USurvivalStatsComponent* TargetStats = Target->FindComponentByClass<USurvivalStatsComponent>();
	const bool bWasAlive = TargetStats && !TargetStats->IsDead();

	UGameplayStatics::ApplyPointDamage(Target, PendingStats.Damage, Direction, Hit, Pawn->GetController(), Pawn, UDamageType::StaticClass());

	if (TargetStats)
	{
		ClientHitConfirmed(bWasAlive && TargetStats->IsDead());
	}
}
