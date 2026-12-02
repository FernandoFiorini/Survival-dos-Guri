// SurvivalDosGuri - Golpe corpo a corpo (soco, faca, machado). Silencioso e gasta stamina.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalMeleeComponent.generated.h"

/** Números de um golpe (vêm da arma equipada, ou do soco) */
struct FSurvivalMeleeStats
{
	float Damage = 0.f;
	float Range = 0.f;
	float StaminaCost = 0.f;
	float Cooldown = 0.f;
	float Windup = 0.f;
	float NoiseRange = 0.f;
};

/**
 *  Ataque corpo a corpo. O jogador aperta F → o servidor confere stamina e tempo de recarga,
 *  espera o "windup" e faz uma varredura na frente da câmera. Quem decide o acerto é o servidor.
 */
UCLASS(ClassGroup=(Survival), meta=(BlueprintSpawnableComponent))
class USurvivalMeleeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurvivalMeleeComponent();

	// ---------- Soco (sem arma equipada) ----------

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Melee", meta=(ClampMin=0))
	float FistDamage = 8.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Melee", meta=(ClampMin=50))
	float FistRange = 120.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Melee", meta=(ClampMin=0))
	float FistStaminaCost = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Melee", meta=(ClampMin=0.1))
	float FistCooldown = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Melee", meta=(ClampMin=0))
	float FistWindup = 0.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Melee", meta=(ClampMin=0))
	float FistNoiseRange = 200.f;

	/** "Grossura" do golpe (cm): maior = mais fácil de acertar */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Melee", meta=(ClampMin=1))
	float SweepRadius = 20.f;

	// ---------- Jogador local ----------

	/** Golpeia (chamado pela tecla F). Pode chamar do cliente. */
	UFUNCTION(BlueprintCallable, Category="Survival|Melee")
	void RequestAttack();

	/** 0..1..0 logo após golpear: usado para "empurrar" os braços (feedback provisório até ter animação) */
	float GetSwingAlpha() const;

	/** Acertou alguém há pouco? (marcador na mira) */
	bool HasRecentHit() const;
	bool WasRecentHitKill() const { return bLastHitKilled; }

	/** Nome do que está na mão: "Faca", "Machado" ou "Soco" */
	FText GetCurrentWeaponName() const;

	/** Números do golpe com o que está na mão agora */
	FSurvivalMeleeStats GetCurrentStats() const;

protected:
	UFUNCTION(Server, Reliable)
	void ServerAttack();

	/** Servidor → atacante: acertou (e se matou) */
	UFUNCTION(Client, Unreliable)
	void ClientHitConfirmed(bool bKilled);

	/** Servidor: o golpe chega (depois do windup) */
	void PerformHit();

	/** Custo de stamina considerando o peso da mochila */
	float GetStaminaCost(const FSurvivalMeleeStats& Stats) const;

	bool IsOwnerBusy() const;

	FTimerHandle WindupTimer;
	FSurvivalMeleeStats PendingStats;

	double ServerLastAttackTime = -100.0;
	double LocalLastAttackTime = -100.0;
	float LocalLastCooldown = 0.f;
	double LastHitTime = -100.0;
	bool bLastHitKilled = false;
};
