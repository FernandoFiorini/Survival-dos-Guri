// SurvivalDosGuri - Inventário em grid com stack e peso (replicado só para o dono)

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Survival/Items/SurvivalItemTypes.h"
#include "SurvivalInventoryComponent.generated.h"

class ASurvivalItemPickup;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

/**
 *  Inventário do jogador: grid de Columns x Rows slots, cada slot com um item e quantidade.
 *  O servidor manda: o cliente só pede (Request...) e recebe o resultado replicado.
 */
UCLASS(ClassGroup=(Survival), meta=(BlueprintSpawnableComponent))
class USurvivalInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurvivalInventoryComponent();

	// ---------- Configuração ----------

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Inventory", meta=(ClampMin=1))
	int32 Columns = 6;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Inventory", meta=(ClampMin=1))
	int32 Rows = 4;

	/** Peso máximo (kg). Mochilas vão aumentar isso no futuro. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Inventory", meta=(ClampMin=1))
	float MaxWeight = 30.f;

	/** Distância máxima (cm) para pegar um item do chão */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Inventory", meta=(ClampMin=50))
	float PickupRange = 250.f;

	/** Ao morrer, larga tudo no chão */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Survival|Inventory")
	bool bDropAllOnDeath = true;

	/** Avisa o HUD quando algo muda (servidor e dono) */
	UPROPERTY(BlueprintAssignable, Category="Survival|Inventory")
	FOnInventoryChanged OnInventoryChanged;

	// ---------- Consulta ----------

	const TArray<FSurvivalInventorySlot>& GetSlots() const { return Slots; }

	UFUNCTION(BlueprintPure, Category="Survival|Inventory")
	float GetTotalWeight() const;

	/** Peso / máximo (0 a 1+) */
	UFUNCTION(BlueprintPure, Category="Survival|Inventory")
	float GetWeightFraction() const { return MaxWeight > 0.f ? GetTotalWeight() / MaxWeight : 0.f; }

	/** Quantas unidades deste item tem no total */
	UFUNCTION(BlueprintPure, Category="Survival|Inventory")
	int32 CountItem(FName ItemId) const;

	/** Quantas unidades deste item ainda cabem (por espaço e por peso) */
	int32 GetRoomFor(FName ItemId) const;

	/** Arma branca equipada (None = mãos vazias / soco). Replicado para todos (visual no futuro). */
	FName GetEquippedItem() const { return EquippedItem; }

	/** Item que o jogador está olhando (só no jogador local; atualizado a cada frame) */
	ASurvivalItemPickup* GetFocusedPickup() const { return FocusedPickup.Get(); }

	/** Jogador local: tela da mochila aberta (Tab) */
	bool bListOpen = false;

	/** Mensagem curta para o HUD ("Mochila cheia!"), some sozinha */
	const FString& GetLastMessage() const { return LastMessage; }
	bool HasRecentMessage() const;

	// ---------- Ações no servidor ----------

	/** Adiciona itens. Retorna quantos NÃO couberam. */
	int32 AddItem(FName ItemId, int32 Count);

	/** Remove itens (de qualquer slot). Retorna false se não tinha o suficiente. */
	bool RemoveItem(FName ItemId, int32 Count);

	/** Larga tudo no chão em volta do dono */
	void DropAll();

	// ---------- Pedidos (pode chamar do cliente dono) ----------

	/** Pega o item que está olhando */
	UFUNCTION(BlueprintCallable, Category="Survival|Inventory")
	void RequestPickupFocused();

	/** Usa (come/bebe/cura) um item do slot */
	UFUNCTION(BlueprintCallable, Category="Survival|Inventory")
	void RequestUseSlot(int32 SlotIndex);

	/** Larga Count unidades do slot no chão (0 = o slot inteiro) */
	UFUNCTION(BlueprintCallable, Category="Survival|Inventory")
	void RequestDropSlot(int32 SlotIndex, int32 Count = 0);

	/** Move/junta/troca itens entre dois slots (arrastar no grid) */
	UFUNCTION(BlueprintCallable, Category="Survival|Inventory")
	void RequestMoveSlot(int32 FromIndex, int32 ToIndex);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing=OnRep_Slots, VisibleInstanceOnly, Category="Survival|Inventory")
	TArray<FSurvivalInventorySlot> Slots;

	UFUNCTION()
	void OnRep_Slots();

	UPROPERTY(Replicated, VisibleInstanceOnly, Category="Survival|Inventory")
	FName EquippedItem = NAME_None;

	/** Servidor: se o item equipado saiu da mochila, desequipa */
	void ValidateEquipped();

	UFUNCTION(Server, Reliable)
	void ServerPickup(ASurvivalItemPickup* Pickup);

	UFUNCTION(Server, Reliable)
	void ServerUseSlot(int32 SlotIndex);

	UFUNCTION(Server, Reliable)
	void ServerDropSlot(int32 SlotIndex, int32 Count);

	UFUNCTION(Server, Reliable)
	void ServerMoveSlot(int32 FromIndex, int32 ToIndex);

	/** Servidor → dono: mostra uma mensagem no HUD */
	UFUNCTION(Client, Unreliable)
	void ClientShowMessage(const FString& Message);

	void ShowMessage(const FString& Message);
	void NotifyChanged();

	/** Jogador local: procura item na frente da câmera */
	void UpdateFocus();

	/** Ponto na frente do dono para largar itens */
	FVector GetDropLocation() const;

	TWeakObjectPtr<ASurvivalItemPickup> FocusedPickup;
	FString LastMessage;
	double LastMessageTime = -100.0;
};
