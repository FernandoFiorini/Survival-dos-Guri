// SurvivalDosGuri - Um quadradinho do grid da mochila

#include "Survival/UI/SurvivalInventorySlotWidget.h"
#include "Survival/UI/SurvivalInventoryWidget.h"
#include "Survival/Items/SurvivalInventoryComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

namespace InventorySlotStyle
{
	constexpr float Size = 60.f;
	FLinearColor Empty() { return USurvivalInventoryWidget::Color(48, 36, 25); }
	FLinearColor Edge() { return USurvivalInventoryWidget::Color(128, 100, 68); }
	FLinearColor EdgeSelected() { return USurvivalInventoryWidget::Color(232, 196, 120); }
	FLinearColor EdgeEquipped() { return USurvivalInventoryWidget::Color(140, 210, 120); }
}

void USurvivalInventorySlotWidget::Init(USurvivalInventoryWidget* InOwner, int32 InIndex)
{
	Owner = InOwner;
	Index = InIndex;
}

TSharedRef<SWidget> USurvivalInventorySlotWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}
	return Super::RebuildWidget();
}

void USurvivalInventorySlotWidget::BuildLayout()
{
	USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size"));
	SizeBox->SetWidthOverride(InventorySlotStyle::Size);
	SizeBox->SetHeightOverride(InventorySlotStyle::Size);
	WidgetTree->RootWidget = SizeBox;

	// Moldura do slot (costura clara quando selecionado)
	Frame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Frame"));
	Frame->SetPadding(FMargin(5.f));
	SizeBox->AddChild(Frame);

	UOverlay* Overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Frame->SetContent(Overlay);

	// "Ícone" provisório: bloco colorido com as letras do item
	Icon = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Icon"));
	Icon->SetHorizontalAlignment(HAlign_Center);
	Icon->SetVerticalAlignment(VAlign_Center);
	if (UOverlaySlot* IconSlot = Overlay->AddChildToOverlay(Icon))
	{
		IconSlot->SetHorizontalAlignment(HAlign_Fill);
		IconSlot->SetVerticalAlignment(VAlign_Fill);
	}

	IconText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	FSlateFontInfo IconFont = IconText->GetFont();
	IconFont.Size = 11;
	IconFont.TypefaceFontName = TEXT("Bold");
	IconText->SetFont(IconFont);
	Icon->SetContent(IconText);

	// Quantidade no canto
	CountText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	FSlateFontInfo CountFont = CountText->GetFont();
	CountFont.Size = 11;
	CountFont.TypefaceFontName = TEXT("Bold");
	CountText->SetFont(CountFont);
	CountText->SetShadowOffset(FVector2D(1.f, 1.f));
	CountText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
	if (UOverlaySlot* CountSlot = Overlay->AddChildToOverlay(CountText))
	{
		CountSlot->SetHorizontalAlignment(HAlign_Right);
		CountSlot->SetVerticalAlignment(VAlign_Bottom);
	}

	SetData(Data, false);
}

void USurvivalInventorySlotWidget::SetData(const FSurvivalInventorySlot& InSlot, bool bSelected, bool bEquipped)
{
	Data = InSlot;
	if (!Frame)
	{
		return;
	}

	// Selecionado = costura dourada; na mão = verde
	const FLinearColor EdgeColor = bSelected ? InventorySlotStyle::EdgeSelected() : (bEquipped ? InventorySlotStyle::EdgeEquipped() : InventorySlotStyle::Edge());
	Frame->SetBrush(FSlateRoundedBoxBrush(InventorySlotStyle::Empty(), 4.f, EdgeColor, (bSelected || bEquipped) ? 2.f : 1.f));

	const FSurvivalItemDef* Def = SurvivalItems::Find(InSlot.ItemId);
	if (InSlot.IsEmpty() || !Def)
	{
		Icon->SetVisibility(ESlateVisibility::Hidden);
		CountText->SetText(FText::GetEmpty());
		return;
	}

	Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
	Icon->SetBrush(FSlateRoundedBoxBrush(Def->Color, 3.f));
	IconText->SetText(FText::FromString(Def->Id.ToString().Left(3).ToUpper()));
	// Letra escura em item claro, clara em item escuro
	IconText->SetColorAndOpacity(FSlateColor(Def->Color.GetLuminance() > 0.35f ? FLinearColor(0.05f, 0.04f, 0.03f) : FLinearColor(0.95f, 0.92f, 0.85f)));
	CountText->SetText(bEquipped ? FText::FromString(TEXT("MÃO")) : (InSlot.Count > 1 ? FText::AsNumber(InSlot.Count) : FText::GetEmpty()));
}

FReply USurvivalInventorySlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	USurvivalInventoryWidget* OwnerWidget = Owner.Get();
	if (!OwnerWidget)
	{
		return FReply::Unhandled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		OwnerWidget->OpenContextMenu(Index, InMouseEvent.GetScreenSpacePosition());
		return FReply::Handled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OwnerWidget->CloseContextMenu();
		OwnerWidget->SelectSlot(Index);
		if (!Data.IsEmpty())
		{
			// Segurou e mexeu o mouse = começa a arrastar
			return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
		}
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply USurvivalInventorySlotWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && Owner.IsValid() && !Data.IsEmpty())
	{
		Owner->UseSlot(Index);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

void USurvivalInventorySlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	if (Owner.IsValid())
	{
		Owner->SetHoveredSlot(Index);
	}
}

void USurvivalInventorySlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	if (Owner.IsValid())
	{
		Owner->SetHoveredSlot(INDEX_NONE);
	}
}

void USurvivalInventorySlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	USurvivalInventoryDragOperation* Operation = NewObject<USurvivalInventoryDragOperation>(this);
	Operation->FromIndex = Index;

	// O que aparece colado no mouse: uma cópia do slot
	USurvivalInventorySlotWidget* Visual = CreateWidget<USurvivalInventorySlotWidget>(GetOwningPlayer(), USurvivalInventorySlotWidget::StaticClass());
	Visual->Data = Data;
	Visual->SetRenderOpacity(0.8f);
	Operation->DefaultDragVisual = Visual;
	Operation->Pivot = EDragPivot::CenterCenter;

	OutOperation = Operation;
}

bool USurvivalInventorySlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const USurvivalInventoryDragOperation* Operation = Cast<USurvivalInventoryDragOperation>(InOperation);
	USurvivalInventoryComponent* Inventory = Owner.IsValid() ? Owner->GetInventory() : nullptr;
	if (!Operation || !Inventory)
	{
		return false;
	}

	Inventory->RequestMoveSlot(Operation->FromIndex, Index);
	Owner->SelectSlot(Index);
	return true;
}
