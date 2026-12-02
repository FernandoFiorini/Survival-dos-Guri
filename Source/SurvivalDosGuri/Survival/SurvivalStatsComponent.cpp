// SurvivalDosGuri - Vida, Stamina, Fome e Sede replicadas

#include "Survival/SurvivalStatsComponent.h"
#include "Survival/Items/SurvivalInventoryComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/Engine.h"

USurvivalStatsComponent::USurvivalStatsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void USurvivalStatsComponent::BeginPlay()
{
	Super::BeginPlay();

	Inventory = GetOwner()->FindComponentByClass<USurvivalInventoryComponent>();

	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		BaseWalkSpeed = Character->GetCharacterMovement()->MaxWalkSpeed;
		BaseCrouchSpeed = Character->GetCharacterMovement()->MaxWalkSpeedCrouched;
	}

	if (GetOwner()->HasAuthority())
	{
		Health = MaxHealth;
		Stamina = MaxStamina;
		Hunger = MaxHunger;
		Thirst = MaxThirst;
		GetOwner()->OnTakeAnyDamage.AddDynamic(this, &USurvivalStatsComponent::HandleTakeAnyDamage);
	}

	OnHealthChanged.Broadcast(Health, MaxHealth);
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);
	OnHungerChanged.Broadcast(Hunger, MaxHunger);
	OnThirstChanged.Broadcast(Thirst, MaxThirst);
}

void USurvivalStatsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(USurvivalStatsComponent, Health);
	DOREPLIFETIME(USurvivalStatsComponent, Stamina);
	DOREPLIFETIME(USurvivalStatsComponent, bSprinting);
	DOREPLIFETIME(USurvivalStatsComponent, bExhausted);
	DOREPLIFETIME(USurvivalStatsComponent, Hunger);
	DOREPLIFETIME(USurvivalStatsComponent, Thirst);
	DOREPLIFETIME(USurvivalStatsComponent, bHealing);
}

void USurvivalStatsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Mantém a velocidade coerente no servidor e nos clientes (inclusive após replicar bSprinting)
	ApplySprintSpeed();

	// Texto provisório na tela, só para o jogador dono deste personagem
	if (bShowDebugText && GEngine)
	{
		const APawn* Pawn = Cast<APawn>(GetOwner());
		if (Pawn && Pawn->IsLocallyControlled())
		{
			const FString Text = FString::Printf(TEXT("Vida: %.0f / %.0f    Stamina: %.0f / %.0f    Fome: %.0f    Sede: %.0f%s%s"),
				Health, MaxHealth, Stamina, GetEffectiveMaxStamina(), Hunger, Thirst,
				bSprinting ? TEXT("    [CORRENDO]") : (bExhausted ? TEXT("    [CANSADO]") : TEXT("")),
				IsDead() ? TEXT("    [MORTO]") : TEXT(""));
			GEngine->AddOnScreenDebugMessage((uint64)GetUniqueID(), 0.f, IsDead() ? FColor::Red : FColor::Green, Text);
		}
	}

	if (!GetOwner()->HasAuthority() || IsDead())
	{
		return;
	}

	TickNeedsAndHealing(DeltaTime);
	if (IsDead())
	{
		return; // morreu de fome/sede neste frame
	}

	// Fome, sede ou ferimento baixaram a stamina máxima: corta o excesso
	if (Stamina > GetEffectiveMaxStamina())
	{
		SetStamina(Stamina);
	}

	// Só gasta stamina correndo se estiver de fato se movendo
	const bool bMoving = GetOwner()->GetVelocity().SizeSquared2D() > 25.f;

	// Agachou ou esgotou no meio da corrida: para de correr
	if (bSprinting && !CanSprint())
	{
		bSprinting = false;
	}

	if (bSprinting && bMoving)
	{
		TimeSinceStaminaUse = 0.f;
		SetStamina(Stamina - SprintDrainPerSecond * GetStaminaCostMultiplier() * DeltaTime);

		if (Stamina <= 0.f)
		{
			bExhausted = true;
			bSprinting = false;
		}
	}
	else
	{
		TimeSinceStaminaUse += DeltaTime;
		if (TimeSinceStaminaUse >= StaminaRegenDelay && Stamina < GetEffectiveMaxStamina())
		{
			const ACharacter* Character = Cast<ACharacter>(GetOwner());
			const bool personagemAgachado = Character && Character->bIsCrouched;

			float RegenRate = StaminaRegenPerSecond;

			if(personagemAgachado)
			{
				RegenRate *= StaminaRegenMultiplierWhenCrouched;

			}

			SetStamina(Stamina + RegenRate * DeltaTime);
		}
	}

	if (bExhausted && Stamina >= MinStaminaToSprint)
	{
		bExhausted = false;
	}
}

void USurvivalStatsComponent::TickNeedsAndHealing(float DeltaTime)
{
	// Fome e sede caem sempre; correndo caem mais rápido
	if (bHasNeeds)
	{
		const float NeedsRate = DeltaTime * DebugNeedsSpeed * (bSprinting ? SprintNeedsMultiplier : 1.f);
		SetHunger(Hunger - HungerDecayPerSecond * NeedsRate);
		SetThirst(Thirst - ThirstDecayPerSecond * NeedsRate);
	}

	// Cura ao longo do tempo (bandagem, remédio...)
	if (PendingHeal > 0.f)
	{
		const float HealNow = FMath::Min(PendingHeal, HealPerSecond * DeltaTime);
		PendingHeal -= HealNow;
		SetHealth(Health + HealNow);
		if (PendingHeal <= KINDA_SMALL_NUMBER || Health >= MaxHealth)
		{
			PendingHeal = 0.f;
			HealPerSecond = 0.f;
		}
	}
	bHealing = PendingHeal > 0.f;

	// Fome/sede zeradas: perde vida aos poucos
	float NeedsDamage = 0.f;
	if (Hunger <= 0.f)
	{
		NeedsDamage += StarvationDamagePerSecond;
	}
	if (Thirst <= 0.f)
	{
		NeedsDamage += DehydrationDamagePerSecond;
	}
	if (NeedsDamage > 0.f)
	{
		SetHealth(Health - NeedsDamage * DeltaTime);
	}
}

float USurvivalStatsComponent::GetEffectiveMaxStamina() const
{
	// Penalidade cresce de 0 (no limite) até o máximo (zerado). Ex.: fome em 15% com limite 30% = metade da penalidade.
	auto PenaltyBelow = [](float Value, float MaxValue, float StartFraction, float MaxPenalty)
	{
		if (MaxValue <= 0.f || StartFraction <= 0.f)
		{
			return 0.f;
		}
		const float Fraction = Value / MaxValue;
		const float Severity = FMath::Clamp(1.f - Fraction / StartFraction, 0.f, 1.f);
		return Severity * MaxPenalty;
	};

	const float TotalPenalty =
		PenaltyBelow(Hunger, MaxHunger, NeedsPenaltyStartFraction, HungerMaxStaminaPenalty) +
		PenaltyBelow(Thirst, MaxThirst, NeedsPenaltyStartFraction, ThirstMaxStaminaPenalty) +
		PenaltyBelow(Health, MaxHealth, InjuryPenaltyStartFraction, InjuryMaxStaminaPenalty);

	// Peso: a partir da faixa "pesado" a stamina máxima vai caindo até WeightMaxStaminaPenalty com a mochila cheia
	const float WeightRange = 1.f - HeavyWeightFraction;
	const float WeightSeverity = WeightRange > 0.f ? FMath::Clamp((GetWeightFraction() - HeavyWeightFraction) / WeightRange, 0.f, 1.f) : 0.f;
	const float FinalPenalty = TotalPenalty + WeightSeverity * WeightMaxStaminaPenalty;

	return MaxStamina * FMath::Max(1.f - FinalPenalty, MinMaxStaminaFraction);
}

float USurvivalStatsComponent::GetWeightFraction() const
{
	const USurvivalInventoryComponent* Inv = Inventory.Get();
	return Inv ? Inv->GetWeightFraction() : 0.f;
}

ESurvivalWeightBand USurvivalStatsComponent::GetWeightBand() const
{
	const float Fraction = GetWeightFraction();
	if (Fraction > OverloadedWeightFraction)
	{
		return ESurvivalWeightBand::Overloaded;
	}
	if (Fraction > HeavyWeightFraction)
	{
		return ESurvivalWeightBand::Heavy;
	}
	return ESurvivalWeightBand::Normal;
}

float USurvivalStatsComponent::GetStaminaCostMultiplier() const
{
	switch (GetWeightBand())
	{
	case ESurvivalWeightBand::Heavy:      return HeavyStaminaCostMultiplier;
	case ESurvivalWeightBand::Overloaded: return OverloadedStaminaCostMultiplier;
	default:                              return 1.f;
	}
}

bool USurvivalStatsComponent::CanSprint() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const bool bCrouched = Character && Character->bIsCrouched;
	const bool bOverloaded = GetWeightBand() == ESurvivalWeightBand::Overloaded;
	return !IsDead() && !bExhausted && !bCrouched && !bOverloaded && Stamina > 0.f;
}

void USurvivalStatsComponent::SetSprinting(bool bNewSprinting)
{
	if (GetOwner()->HasAuthority())
	{
		bSprinting = bNewSprinting && CanSprint();
	}
	else
	{
		// Previsão local para a corrida não "travar" esperando o servidor
		bSprinting = bNewSprinting && CanSprint();
		ServerSetSprinting(bNewSprinting);
	}
	ApplySprintSpeed();
}

void USurvivalStatsComponent::ServerSetSprinting_Implementation(bool bNewSprinting)
{
	SetSprinting(bNewSprinting);
}

void USurvivalStatsComponent::ApplySprintSpeed()
{
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (BaseWalkSpeed > 0.f)
		{
			float Multiplier = 1.f;
			if (bSprinting)
			{
				Multiplier = SprintSpeedMultiplier;
			}
			else if (bExhausted)
			{
				Multiplier = ExhaustedSpeedMultiplier;
			}
			// Peso deixa mais lento (andando, correndo e agachado)
			float WeightMultiplier = 1.f;
			switch (GetWeightBand())
			{
			case ESurvivalWeightBand::Heavy:      WeightMultiplier = HeavySpeedMultiplier; break;
			case ESurvivalWeightBand::Overloaded: WeightMultiplier = OverloadedSpeedMultiplier; break;
			default: break;
			}

			Character->GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed * Multiplier * WeightMultiplier;
			if (BaseCrouchSpeed > 0.f)
			{
				Character->GetCharacterMovement()->MaxWalkSpeedCrouched = BaseCrouchSpeed * WeightMultiplier;
			}
		}
	}
}

void USurvivalStatsComponent::Heal(float Amount)
{
	if (GetOwner()->HasAuthority() && !IsDead() && Amount > 0.f)
	{
		SetHealth(Health + Amount);
	}
}

void USurvivalStatsComponent::AddHealOverTime(float TotalAmount, float Duration)
{
	if (!GetOwner()->HasAuthority() || IsDead() || TotalAmount <= 0.f)
	{
		return;
	}
	if (Duration <= 0.f)
	{
		Heal(TotalAmount);
		return;
	}
	// Acumula: o que faltava curar + o novo, sem ficar mais lento que a cura mais rápida ativa
	PendingHeal += TotalAmount;
	HealPerSecond = FMath::Max(HealPerSecond, TotalAmount / Duration);
	bHealing = true;
}

void USurvivalStatsComponent::ResetStats()
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	PendingHeal = 0.f;
	HealPerSecond = 0.f;
	bHealing = false;
	bExhausted = false;
	SetHunger(MaxHunger);
	SetThirst(MaxThirst);
	SetHealth(MaxHealth);
	SetStamina(MaxStamina);
}

void USurvivalStatsComponent::Eat(float Amount)
{
	if (GetOwner()->HasAuthority() && !IsDead() && Amount > 0.f)
	{
		SetHunger(Hunger + Amount);
	}
}

void USurvivalStatsComponent::Drink(float Amount)
{
	if (GetOwner()->HasAuthority() && !IsDead() && Amount > 0.f)
	{
		SetThirst(Thirst + Amount);
	}
}

void USurvivalStatsComponent::SetHunger(float NewHunger)
{
	const float Old = Hunger;
	Hunger = FMath::Clamp(NewHunger, 0.f, MaxHunger);
	if (Hunger != Old)
	{
		OnHungerChanged.Broadcast(Hunger, MaxHunger);
	}
}

void USurvivalStatsComponent::SetThirst(float NewThirst)
{
	const float Old = Thirst;
	Thirst = FMath::Clamp(NewThirst, 0.f, MaxThirst);
	if (Thirst != Old)
	{
		OnThirstChanged.Broadcast(Thirst, MaxThirst);
	}
}

bool USurvivalStatsComponent::ConsumeStamina(float Amount)
{
	if (!GetOwner()->HasAuthority() || IsDead() || Stamina < Amount)
	{
		return false;
	}
	TimeSinceStaminaUse = 0.f;
	SetStamina(Stamina - Amount);
	return true;
}

void USurvivalStatsComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage > 0.f && !IsDead())
	{
		SetHealth(Health - Damage, InstigatedBy);
	}
}

void USurvivalStatsComponent::SetHealth(float NewHealth, AController* Instigator)
{
	const float OldHealth = Health;
	Health = FMath::Clamp(NewHealth, 0.f, MaxHealth);
	if (Health == OldHealth)
	{
		return;
	}

	OnHealthChanged.Broadcast(Health, MaxHealth);

	if (Health <= 0.f && OldHealth > 0.f)
	{
		bSprinting = false;
		bHealing = false;
		PendingHeal = 0.f;
		HealPerSecond = 0.f;
		OnDeath.Broadcast(Instigator);
	}
}

void USurvivalStatsComponent::SetStamina(float NewStamina)
{
	const float OldStamina = Stamina;
	Stamina = FMath::Clamp(NewStamina, 0.f, GetEffectiveMaxStamina());
	if (Stamina != OldStamina)
	{
		OnStaminaChanged.Broadcast(Stamina, MaxStamina);
	}
}

void USurvivalStatsComponent::OnRep_Health(float OldHealth)
{
	OnHealthChanged.Broadcast(Health, MaxHealth);
	if (Health <= 0.f && OldHealth > 0.f)
	{
		OnDeath.Broadcast(nullptr);
	}
}

void USurvivalStatsComponent::OnRep_Stamina()
{
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);
}

void USurvivalStatsComponent::OnRep_Hunger()
{
	OnHungerChanged.Broadcast(Hunger, MaxHunger);
}

void USurvivalStatsComponent::OnRep_Thirst()
{
	OnThirstChanged.Broadcast(Thirst, MaxThirst);
}
