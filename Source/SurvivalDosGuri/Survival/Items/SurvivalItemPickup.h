// SurvivalDosGuri - Item no chão que o jogador pega com E

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurvivalItemPickup.generated.h"

class UStaticMeshComponent;

/**
 *  Item largado no mundo. Arraste para o mapa (Place Actors → "Survival Item Pickup")
 *  e escolha o Item Id e a quantidade no painel Details.
 *  Visual provisório: forma simples colorida (os modelos finais vêm por briefing).
 */
UCLASS()
class ASurvivalItemPickup : public AActor
{
	GENERATED_BODY()

public:
	ASurvivalItemPickup();

	/** Qual item é (lista em SurvivalItemTypes.cpp) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_Item, Category="Item", meta=(GetOptions="GetItemIdOptions"))
	FName ItemId = TEXT("Feijao");

	/** Quantas unidades tem aqui */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_Item, Category="Item", meta=(ClampMin=1))
	int32 Count = 1;

	/** Servidor: define item e quantidade (usado ao largar itens) */
	void SetItem(FName NewItemId, int32 NewCount);

	/** Texto para o aviso na tela: "Lata de feijão (x2)" */
	FText GetPromptText() const;

	/** Cria um item no chão perto de Location (procura o chão embaixo). Só no servidor. */
	static ASurvivalItemPickup* SpawnDropped(UWorld* World, FName ItemId, int32 Count, const FVector& Location);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_Item();

	UFUNCTION()
	static TArray<FString> GetItemIdOptions();

	/** Troca forma/cor/tamanho conforme o item */
	void UpdateVisual();

	UPROPERTY(VisibleAnywhere, Category="Item")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> BaseMaterial;
};
