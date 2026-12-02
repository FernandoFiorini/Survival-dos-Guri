// SurvivalDosGuri - Um quadradinho do grid da mochila (arrastar, clique duplo, clique direito)

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/DragDropOperation.h"
#include "Survival/Items/SurvivalItemTypes.h"
#include "SurvivalInventorySlotWidget.generated.h"

class UBorder;
class UTextBlock;
class USurvivalInventoryWidget;

/** O que vai "na mão" enquanto arrasta um item */
UCLASS()
class USurvivalInventoryDragOperation : public UDragDropOperation
{
	GENERATED_BODY()

public:
	int32 FromIndex = INDEX_NONE;
};

/**
 *  Slot do inventário, montado em C++. Ícone provisório = bloco na cor do item com as 3 primeiras letras.
 */
UCLASS()
class USurvivalInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Init(USurvivalInventoryWidget* InOwner, int32 InIndex);
	void SetData(const FSurvivalInventorySlot& InSlot, bool bSelected, bool bEquipped = false);

	int32 GetIndex() const { return Index; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Frame;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Icon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> IconText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;

	TWeakObjectPtr<USurvivalInventoryWidget> Owner;
	int32 Index = INDEX_NONE;
	FSurvivalInventorySlot Data;

private:
	void BuildLayout();
};
