// SurvivalDosGuri - Tela da mochila (abre com Tab). Visual rústico provisório, montado em C++.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SurvivalInventoryWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class UUniformGridPanel;
class USurvivalInventoryComponent;
class USurvivalInventorySlotWidget;

/**
 *  Mochila: alças, aba com o título, corpo com o grid e um bolso com o peso.
 *  - Arrastar: move/junta/troca. Soltar fora da mochila: larga no chão.
 *  - Clique duplo: usar. Clique direito: menu Usar / Largar 1 / Largar tudo.
 */
UCLASS()
class USurvivalInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetInventory(USurvivalInventoryComponent* InInventory);
	USurvivalInventoryComponent* GetInventory() const { return Inventory.Get(); }

	/** Chamado pelos slots */
	void SelectSlot(int32 Index);
	void SetHoveredSlot(int32 Index);
	void OpenContextMenu(int32 Index, const FVector2D& ScreenPosition);
	void UseSlot(int32 Index);

	/** Fecha o menu do clique direito */
	void CloseContextMenu();

	/** Cores da mochila (usadas também pelos slots) */
	static FLinearColor Color(uint8 R, uint8 G, uint8 B, uint8 A = 255);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UFUNCTION()
	void Refresh();

	UFUNCTION()
	void OnMenuUse();

	UFUNCTION()
	void OnMenuDropOne();

	UFUNCTION()
	void OnMenuDropAll();

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Root;

	/** A mochila inteira (para saber se soltou o item dentro ou fora dela) */
	UPROPERTY(Transient)
	TObjectPtr<UBorder> Backpack;

	UPROPERTY(Transient)
	TObjectPtr<UUniformGridPanel> Grid;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USurvivalInventorySlotWidget>> SlotWidgets;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> WeightBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeightText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InfoText;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ContextMenu;

	TWeakObjectPtr<USurvivalInventoryComponent> Inventory;
	int32 SelectedIndex = INDEX_NONE;
	int32 HoveredIndex = INDEX_NONE;
	int32 MenuIndex = INDEX_NONE;

private:
	void BuildLayout();
	void UpdateInfo();
	UBorder* MakePanel(const FLinearColor& Fill, float Radius, const FMargin& InPadding, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f);
	UTextBlock* MakeLabel(const FString& Text, int32 Size, const FLinearColor& TextColor);
	class UButton* MakeMenuButton(class UVerticalBox* Parent, const FString& Label);
};
