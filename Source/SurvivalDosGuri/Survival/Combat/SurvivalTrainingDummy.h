// SurvivalDosGuri - Boneco de treino: leva dano (melee e tiro), mostra a vida, cai e levanta

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SurvivalTrainingDummy.generated.h"

class USurvivalStatsComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 *  Arraste para o mapa (Place Actors → "Survival Training Dummy").
 *  É um "personagem" parado para que tiros e golpes funcionem igual a num jogador/zumbi.
 *  Visual provisório: poste + cabeça (formas básicas).
 */
UCLASS()
class ASurvivalTrainingDummy : public ACharacter
{
	GENERATED_BODY()

public:
	ASurvivalTrainingDummy();

	/** Segundos caído antes de levantar com a vida cheia */
	UPROPERTY(EditAnywhere, Category="Dummy", meta=(ClampMin=0.5))
	float RespawnDelay = 4.f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleHealthChanged(float NewValue, float MaxValue);

	UFUNCTION()
	void HandleDeath(AController* Killer);

	void StandUp();
	void UpdateLabel();

	UPROPERTY(VisibleAnywhere, Category="Dummy")
	TObjectPtr<USurvivalStatsComponent> Stats;

	/** Gira para cair/levantar (corpo e cabeça ficam presos nele) */
	UPROPERTY(VisibleAnywhere, Category="Dummy")
	TObjectPtr<USceneComponent> Pivot;

	UPROPERTY(VisibleAnywhere, Category="Dummy")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category="Dummy")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category="Dummy")
	TObjectPtr<UTextRenderComponent> Label;

	FTimerHandle RespawnTimer;
	bool bFallen = false;
	float LastDamage = 0.f;
	float LastHealth = 0.f;
};
