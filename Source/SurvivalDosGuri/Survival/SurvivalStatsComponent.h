// SurvivalDosGuri - Vida, Stamina, Fome e Sede replicadas

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalStatsComponent.generated.h"

class USurvivalInventoryComponent;

/** Faixas de peso da mochila (roteiro §15) */
UENUM(BlueprintType)
enum class ESurvivalWeightBand : uint8
{
	Normal      UMETA(DisplayName="Normal"),        // até 60%
	Heavy       UMETA(DisplayName="Pesado"),        // 60% a 90%: lento, gasta mais stamina
	Overloaded  UMETA(DisplayName="Sobrecarregado") // acima de 90%: não corre
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStatChanged, float, NewValue, float, MaxValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeath, AController*, Killer);

/**
 *  Vida e stamina do jogador.
 */
UCLASS(ClassGroup=(Survival), meta=(BlueprintSpawnableComponent))
class USurvivalStatsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurvivalStatsComponent();

	// ---------- Configuração ----------

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Health", meta=(ClampMin=1))
	float MaxHealth = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Stamina", meta=(ClampMin=1))
	float MaxStamina = 100.f;

	// A vida NÃO regenera sozinha: só com efeitos de cura (AddHealOverTime / Heal)

	/** Abaixo desta fração da vida, a stamina máxima começa a cair (ferimentos) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Health", meta=(ClampMin=0, ClampMax=1))
	float InjuryPenaltyStartFraction = 0.5f;

	/** Quanto da stamina máxima se perde com a vida quase zerada (0.25 = -25%) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Health", meta=(ClampMin=0, ClampMax=1))
	float InjuryMaxStaminaPenalty = 0.25f;

	// ---------- Fome e sede (100 = satisfeito, 0 = morrendo) ----------

	/** Desligue para quem não come nem bebe (boneco de treino, zumbis...) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs")
	bool bHasNeeds = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=1))
	float MaxHunger = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=1))
	float MaxThirst = 100.f;

	/** Fome perdida por segundo (0.042 = cheio até zerado em ~40 min) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=0))
	float HungerDecayPerSecond = 0.042f;

	/** Sede perdida por segundo (0.067 = cheio até zerado em ~25 min) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=0))
	float ThirstDecayPerSecond = 0.067f;

	/** Correndo, fome e sede caem este tanto de vezes mais rápido */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=1))
	float SprintNeedsMultiplier = 2.f;

	/** Abaixo desta fração (0.3 = 30%), fome/sede começam a reduzir a stamina máxima */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=0, ClampMax=1))
	float NeedsPenaltyStartFraction = 0.3f;

	/** Stamina máxima perdida com fome zerada (0.3 = -30%) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=0, ClampMax=1))
	float HungerMaxStaminaPenalty = 0.3f;

	/** Stamina máxima perdida com sede zerada (0.4 = -40%) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=0, ClampMax=1))
	float ThirstMaxStaminaPenalty = 0.4f;

	/** A stamina máxima nunca fica abaixo desta fração, somando todas as penalidades */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=0.1, ClampMax=1))
	float MinMaxStaminaFraction = 0.3f;

	/** Vida perdida por segundo com fome zerada */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=0))
	float StarvationDamagePerSecond = 0.5f;

	/** Vida perdida por segundo com sede zerada */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Needs", meta=(ClampMin=0))
	float DehydrationDamagePerSecond = 1.f;

	// ---------- Peso da mochila (roteiro §15) ----------

	/** A partir desta fração do peso máximo fica "pesado" (0.6 = 60%) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Weight", meta=(ClampMin=0, ClampMax=1))
	float HeavyWeightFraction = 0.6f;

	/** A partir desta fração fica "sobrecarregado" e não corre (0.9 = 90%) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Weight", meta=(ClampMin=0, ClampMax=1))
	float OverloadedWeightFraction = 0.9f;

	/** Pesado: velocidade = normal * este fator */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Weight", meta=(ClampMin=0.1, ClampMax=1))
	float HeavySpeedMultiplier = 0.85f;

	/** Sobrecarregado: velocidade = normal * este fator */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Weight", meta=(ClampMin=0.1, ClampMax=1))
	float OverloadedSpeedMultiplier = 0.65f;

	/** Pesado: corrida e pulo gastam este tanto de vezes mais stamina */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Weight", meta=(ClampMin=1))
	float HeavyStaminaCostMultiplier = 1.5f;

	/** Sobrecarregado: pulo gasta este tanto de vezes mais stamina */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Weight", meta=(ClampMin=1))
	float OverloadedStaminaCostMultiplier = 2.f;

	/** Stamina máxima perdida com a mochila 100% cheia (cresce a partir da faixa "pesado") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Weight", meta=(ClampMin=0, ClampMax=1))
	float WeightMaxStaminaPenalty = 0.2f;

	/** TESTE: acelera fome e sede (1 = normal). Use o comando DebugNeedsSpeed. */
	UPROPERTY(Transient)
	float DebugNeedsSpeed = 1.f;

	/** Stamina gasta por segundo correndo */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Stamina", meta=(ClampMin=0))
	float SprintDrainPerSecond = 20.f;

	/** Stamina recuperada por segundo sem correr */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Stamina", meta=(ClampMin=0))
	float StaminaRegenPerSecond = 15.f;

	/** Espera (s) após gastar stamina antes de começar a regenerar */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Stamina", meta=(ClampMin=0))
	float StaminaRegenDelay = 1.f;

	/** Stamina mínima para voltar a correr depois de esgotar */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Stamina", meta=(ClampMin=0))
	float MinStaminaToSprint = 15.f;

	/** Mostra vida/stamina no canto da tela (provisório, até termos o HUD) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Debug")
	bool bShowDebugText = false;

	// ---------- Eventos (HUD) ----------

	UPROPERTY(BlueprintAssignable, Category="Survival")
	FOnStatChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category="Survival")
	FOnStatChanged OnStaminaChanged;

	UPROPERTY(BlueprintAssignable, Category="Survival")
	FOnStatChanged OnHungerChanged;

	UPROPERTY(BlueprintAssignable, Category="Survival")
	FOnStatChanged OnThirstChanged;

	UPROPERTY(BlueprintAssignable, Category="Survival")
	FOnDeath OnDeath;

	// ---------- Consulta ----------

	UFUNCTION(BlueprintPure, Category="Survival")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category="Survival")
	float GetStamina() const { return Stamina; }

	UFUNCTION(BlueprintPure, Category="Survival")
	float GetHunger() const { return Hunger; }

	UFUNCTION(BlueprintPure, Category="Survival")
	float GetThirst() const { return Thirst; }

	/** Stamina máxima de agora: MaxStamina reduzida por fome, sede e ferimentos */
	UFUNCTION(BlueprintPure, Category="Survival")
	float GetEffectiveMaxStamina() const;

	/** Peso carregado / peso máximo (0 a 1). 0 se não tiver inventário. */
	UFUNCTION(BlueprintPure, Category="Survival")
	float GetWeightFraction() const;

	/** Normal, pesado ou sobrecarregado */
	UFUNCTION(BlueprintPure, Category="Survival")
	ESurvivalWeightBand GetWeightBand() const;

	/** Quanto mais caro fica gastar stamina (corrida, pulo) por causa do peso */
	UFUNCTION(BlueprintPure, Category="Survival")
	float GetStaminaCostMultiplier() const;

	/** Está recebendo cura ao longo do tempo? */
	UFUNCTION(BlueprintPure, Category="Survival")
	bool IsHealing() const { return bHealing; }

	UFUNCTION(BlueprintPure, Category="Survival")
	bool IsDead() const { return Health <= 0.f; }

	UFUNCTION(BlueprintPure, Category="Survival")
	bool IsSprinting() const { return bSprinting; }

	/** Esgotou a stamina e ainda não recuperou o mínimo */
	UFUNCTION(BlueprintPure, Category="Survival")
	bool IsExhausted() const { return bExhausted; }

	/** Pode correr agora? (stamina suficiente e vivo) */
	UFUNCTION(BlueprintPure, Category="Survival")
	bool CanSprint() const;

	// ---------- Ações (só têm efeito no servidor) ----------

	/** Cura. Chame no servidor. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Survival")
	void Heal(float Amount);

	/** Cura TotalAmount de vida aos poucos, ao longo de Duration segundos (bandagem, remédio...). Acumula com curas anteriores. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Survival")
	void AddHealOverTime(float TotalAmount, float Duration);

	/** Volta tudo ao máximo, mesmo morto (boneco de treino levantando). Chame no servidor. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Survival")
	void ResetStats();

	/** Come: recupera fome. Chame no servidor. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Survival")
	void Eat(float Amount);

	/** Bebe: recupera sede. Chame no servidor. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Survival")
	void Drink(float Amount);

	/** Define fome direto (testes). Chame no servidor. */
	void SetHunger(float NewHunger);

	/** Define sede direto (testes). Chame no servidor. */
	void SetThirst(float NewThirst);

	/** Gasta stamina de uma vez (pulo, golpe...). Retorna false se não tinha o suficiente. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Survival")
	bool ConsumeStamina(float Amount);

	/** Liga/desliga a corrida. Pode ser chamado pelo cliente dono: vai por RPC ao servidor. */
	UFUNCTION(BlueprintCallable, Category="Survival")
	void SetSprinting(bool bNewSprinting);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing=OnRep_Health, VisibleInstanceOnly, Category="Survival")
	float Health = 0.f;

	UPROPERTY(ReplicatedUsing=OnRep_Stamina, VisibleInstanceOnly, Category="Survival")
	float Stamina = 0.f;

	UPROPERTY(ReplicatedUsing=OnRep_Hunger, VisibleInstanceOnly, Category="Survival")
	float Hunger = 0.f;

	UPROPERTY(ReplicatedUsing=OnRep_Thirst, VisibleInstanceOnly, Category="Survival")
	float Thirst = 0.f;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category="Survival")
	bool bSprinting = false;

	/** Tem cura ao longo do tempo ativa (replicado para o HUD) */
	UPROPERTY(Replicated)
	bool bHealing = false;

	/** Esgotou a stamina: precisa recuperar até MinStaminaToSprint para correr de novo */
	UPROPERTY(Replicated)
	bool bExhausted = false;

	UFUNCTION()
	void OnRep_Health(float OldHealth);

	UFUNCTION()
	void OnRep_Stamina();

	UFUNCTION()
	void OnRep_Hunger();

	UFUNCTION()
	void OnRep_Thirst();

	/** Servidor: fome/sede caindo, dano por fome/sede, cura ao longo do tempo */
	void TickNeedsAndHealing(float DeltaTime);

	UFUNCTION(Server, Reliable)
	void ServerSetSprinting(bool bNewSprinting);

	/** Recebe o dano padrão da Unreal (UGameplayStatics::ApplyDamage etc.) */
	UFUNCTION()
	void HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	void SetHealth(float NewHealth, AController* Instigator = nullptr);
	void SetStamina(float NewStamina);

	/** Ajusta a velocidade do CharacterMovement conforme a corrida */
	void ApplySprintSpeed();

	/** Velocidade de corrida = velocidade normal * este fator */
	UPROPERTY(EditDefaultsOnly, Category="Survival|Stamina", meta=(ClampMin=1))
	float SprintSpeedMultiplier = 1.3f;

	/** Velocidade de recuperação de vigor quanto abaixado */
	UPROPERTY(EditDefaultsOnly, Category="Survival|Stamina", meta=(ClampMin=1))
	float StaminaRegenMultiplierWhenCrouched = 1.5f;

	/** Sem stamina (esgotado): velocidade = velocidade normal * este fator */
	UPROPERTY(EditDefaultsOnly, Category="Survival|Stamina", meta=(ClampMin=0.1, ClampMax=1))
	float ExhaustedSpeedMultiplier = 0.6f;

private:
	float BaseWalkSpeed = 0.f;
	float BaseCrouchSpeed = 0.f;

	/** Inventário do dono (para ler o peso) */
	TWeakObjectPtr<USurvivalInventoryComponent> Inventory;
	float TimeSinceStaminaUse = 0.f;

	/** Vida que ainda falta curar (efeitos de cura ativos) e a velocidade */
	float PendingHeal = 0.f;
	float HealPerSecond = 0.f;
};
