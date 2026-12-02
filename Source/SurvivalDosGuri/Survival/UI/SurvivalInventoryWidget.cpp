// SurvivalDosGuri - Tela da mochila (abre com Tab). Visual rústico provisório, montado em C++.

#include "Survival/UI/SurvivalInventoryWidget.h"
#include "Survival/UI/SurvivalInventorySlotWidget.h"
#include "Survival/Items/SurvivalInventoryComponent.h"
#include "Survival/SurvivalStatsComponent.h"
#include "SurvivalDosGuriCharacter.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

// Paleta da mochila: lona e couro gastos. Ajuste aqui para mudar o visual inteiro.
namespace BackpackStyle
{
	FLinearColor Canvas()   { return USurvivalInventoryWidget::Color(104, 84, 58); }  // lona do corpo
	FLinearColor Flap()     { return USurvivalInventoryWidget::Color(74, 54, 36); }   // aba de couro
	FLinearColor Strap()    { return USurvivalInventoryWidget::Color(58, 41, 27); }   // alças
	FLinearColor Pocket()   { return USurvivalInventoryWidget::Color(88, 70, 48); }   // bolso da frente
	FLinearColor Stitch()   { return USurvivalInventoryWidget::Color(201, 163, 107); } // costura / título
	FLinearColor Buckle()   { return USurvivalInventoryWidget::Color(150, 140, 120); } // fivela
	FLinearColor Ink()      { return USurvivalInventoryWidget::Color(240, 228, 205); }
	FLinearColor InkMuted() { return USurvivalInventoryWidget::Color(205, 188, 160); }
	FLinearColor WeightOk()   { return USurvivalInventoryWidget::Color(111, 191, 90); }
	FLinearColor WeightSlow() { return USurvivalInventoryWidget::Color(232, 184, 58); }
	FLinearColor WeightMax()  { return USurvivalInventoryWidget::Color(217, 72, 59); }
}

FLinearColor USurvivalInventoryWidget::Color(uint8 R, uint8 G, uint8 B, uint8 A)
{
	return FLinearColor::FromSRGBColor(FColor(R, G, B, A));
}

// ================== Montagem ==================

TSharedRef<SWidget> USurvivalInventoryWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}
	return Super::RebuildWidget();
}

UBorder* USurvivalInventoryWidget::MakePanel(const FLinearColor& Fill, float Radius, const FMargin& InPadding, const FLinearColor& Outline, float OutlineWidth)
{
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(FSlateRoundedBoxBrush(Fill, Radius, Outline, OutlineWidth));
	Panel->SetPadding(InPadding);
	return Panel;
}

UTextBlock* USurvivalInventoryWidget::MakeLabel(const FString& Text, int32 Size, const FLinearColor& TextColor)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = Size;
	Label->SetFont(Font);
	Label->SetColorAndOpacity(FSlateColor(TextColor));
	Label->SetText(FText::FromString(Text));
	return Label;
}

void USurvivalInventoryWidget::BuildLayout()
{
	Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	// Fundo escurecido na tela toda: recebe cliques fora da mochila (não dispara a arma)
	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
	Backdrop->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.35f));
	if (UCanvasPanelSlot* BackdropSlot = Root->AddChildToCanvas(Backdrop))
	{
		BackdropSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		BackdropSlot->SetOffsets(FMargin(0.f));
	}

	// A mochila (borda transparente só para saber a área dela)
	Backpack = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backpack"));
	Backpack->SetBrushColor(FLinearColor::Transparent);
	Backpack->SetPadding(FMargin(0.f));
	if (UCanvasPanelSlot* BackpackSlot = Root->AddChildToCanvas(Backpack))
	{
		// Presa pelo topo: se algo embaixo mudar de altura, o grid não sai do lugar
		BackpackSlot->SetAnchors(FAnchors(0.32f, 0.12f));
		BackpackSlot->SetAlignment(FVector2D(0.5f, 0.f));
		BackpackSlot->SetAutoSize(true);
	}

	UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Backpack->SetContent(Stack);

	// 1. Alças
	UHorizontalBox* Straps = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	auto AddStrapSpacer = [&](bool bFill, float Width)
	{
		USpacer* Spacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass());
		Spacer->SetSize(FVector2D(Width, 1.f));
		UHorizontalBoxSlot* SpacerSlot = Straps->AddChildToHorizontalBox(Spacer);
		if (bFill)
		{
			SpacerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	};
	auto AddStrap = [&]()
	{
		USizeBox* StrapSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		StrapSize->SetWidthOverride(26.f);
		StrapSize->SetHeightOverride(30.f);
		StrapSize->AddChild(MakePanel(BackpackStyle::Strap(), 6.f, FMargin(0.f)));
		Straps->AddChildToHorizontalBox(StrapSize);
	};
	AddStrapSpacer(true, 0.f);
	AddStrap();
	AddStrapSpacer(false, 170.f);
	AddStrap();
	AddStrapSpacer(true, 0.f);
	Stack->AddChildToVerticalBox(Straps);

	// 2. Aba com o título e a fivela
	UBorder* Flap = MakePanel(BackpackStyle::Flap(), 14.f, FMargin(16.f, 10.f, 16.f, 8.f), BackpackStyle::Stitch() * FLinearColor(1.f, 1.f, 1.f, 0.5f), 1.f);
	UVerticalBox* FlapStack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Flap->SetContent(FlapStack);
	UTextBlock* Title = MakeLabel(TEXT("MOCHILA"), 20, BackpackStyle::Stitch());
	Title->SetJustification(ETextJustify::Center);
	FlapStack->AddChildToVerticalBox(Title);
	USizeBox* BuckleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BuckleSize->SetWidthOverride(34.f);
	BuckleSize->SetHeightOverride(12.f);
	BuckleSize->AddChild(MakePanel(BackpackStyle::Strap(), 2.f, FMargin(0.f), BackpackStyle::Buckle(), 2.f));
	if (UVerticalBoxSlot* BuckleSlot = FlapStack->AddChildToVerticalBox(BuckleSize))
	{
		BuckleSlot->SetHorizontalAlignment(HAlign_Center);
		BuckleSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
	}
	if (UVerticalBoxSlot* FlapSlot = Stack->AddChildToVerticalBox(Flap))
	{
		FlapSlot->SetPadding(FMargin(10.f, -4.f, 10.f, 0.f));
	}

	// 3. Corpo de lona com o grid
	UBorder* Body = MakePanel(BackpackStyle::Canvas(), 12.f, FMargin(14.f), BackpackStyle::Stitch() * FLinearColor(1.f, 1.f, 1.f, 0.35f), 1.f);
	Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("Grid"));
	Grid->SetSlotPadding(FMargin(3.f));
	Body->SetContent(Grid);
	if (UVerticalBoxSlot* BodySlot = Stack->AddChildToVerticalBox(Body))
	{
		BodySlot->SetPadding(FMargin(0.f, -6.f, 0.f, 0.f));
	}

	const USurvivalInventoryComponent* Inv = Inventory.Get();
	const int32 Columns = Inv ? Inv->Columns : 6;
	const int32 Rows = Inv ? Inv->Rows : 4;
	SlotWidgets.Reset();
	for (int32 i = 0; i < Columns * Rows; ++i)
	{
		USurvivalInventorySlotWidget* SlotWidget = CreateWidget<USurvivalInventorySlotWidget>(this, USurvivalInventorySlotWidget::StaticClass());
		SlotWidget->Init(this, i);
		Grid->AddChildToUniformGrid(SlotWidget, i / Columns, i % Columns);
		SlotWidgets.Add(SlotWidget);
	}

	// 4. Bolso da frente: peso e informações do item
	UBorder* Pocket = MakePanel(BackpackStyle::Pocket(), 10.f, FMargin(14.f, 10.f), BackpackStyle::Stitch() * FLinearColor(1.f, 1.f, 1.f, 0.35f), 1.f);
	UVerticalBox* PocketStack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Pocket->SetContent(PocketStack);

	UHorizontalBox* WeightRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	WeightText = MakeLabel(TEXT("Peso"), 12, BackpackStyle::Ink());
	if (UHorizontalBoxSlot* WeightTextSlot = WeightRow->AddChildToHorizontalBox(WeightText))
	{
		WeightTextSlot->SetVerticalAlignment(VAlign_Center);
		WeightTextSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	}
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BarSize->SetHeightOverride(12.f);
	WeightBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	BarSize->AddChild(WeightBar);
	if (UHorizontalBoxSlot* BarSlot = WeightRow->AddChildToHorizontalBox(BarSize))
	{
		BarSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		BarSlot->SetVerticalAlignment(VAlign_Center);
	}
	PocketStack->AddChildToVerticalBox(WeightRow);

	// Detalhes do item: caixa de tamanho FIXO (2 linhas). Se o texto mudasse a altura,
	// a mochila "pulava", o slot saía de baixo do mouse e o texto ficava piscando.
	InfoText = MakeLabel(TEXT(""), 11, BackpackStyle::Ink());
	InfoText->SetAutoWrapText(false);
	InfoText->SetClipping(EWidgetClipping::ClipToBounds);
	USizeBox* InfoSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	InfoSize->SetHeightOverride(34.f);
	InfoSize->SetClipping(EWidgetClipping::ClipToBounds);
	InfoSize->AddChild(InfoText);
	if (UVerticalBoxSlot* InfoSlot = PocketStack->AddChildToVerticalBox(InfoSize))
	{
		InfoSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	}

	UTextBlock* Hint = MakeLabel(TEXT("Arraste para mover  ·  Clique duplo: usar  ·  Clique direito: opções\nSolte fora da mochila para largar no chão  ·  Tab fecha"), 9, BackpackStyle::InkMuted());
	if (UVerticalBoxSlot* HintSlot = PocketStack->AddChildToVerticalBox(Hint))
	{
		HintSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
	}
	if (UVerticalBoxSlot* PocketSlot = Stack->AddChildToVerticalBox(Pocket))
	{
		PocketSlot->SetPadding(FMargin(22.f, -4.f, 22.f, 0.f));
	}

	// Menu do clique direito (escondido até precisar)
	ContextMenu = MakePanel(BackpackStyle::Flap(), 6.f, FMargin(4.f), BackpackStyle::Stitch(), 1.f);
	UVerticalBox* MenuStack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ContextMenu->SetContent(MenuStack);
	MakeMenuButton(MenuStack, TEXT("Usar / Equipar"))->OnClicked.AddDynamic(this, &USurvivalInventoryWidget::OnMenuUse);
	MakeMenuButton(MenuStack, TEXT("Largar 1"))->OnClicked.AddDynamic(this, &USurvivalInventoryWidget::OnMenuDropOne);
	MakeMenuButton(MenuStack, TEXT("Largar tudo"))->OnClicked.AddDynamic(this, &USurvivalInventoryWidget::OnMenuDropAll);
	ContextMenu->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* MenuSlot = Root->AddChildToCanvas(ContextMenu))
	{
		MenuSlot->SetAutoSize(true);
	}

	Refresh();
}

UButton* USurvivalInventoryWidget::MakeMenuButton(UVerticalBox* Parent, const FString& Label)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(BackpackStyle::Canvas());
	UTextBlock* Text = MakeLabel(Label, 12, BackpackStyle::Ink());
	Button->SetContent(Text);
	if (UVerticalBoxSlot* ButtonSlot = Parent->AddChildToVerticalBox(Button))
	{
		ButtonSlot->SetPadding(FMargin(0.f, 1.f));
	}
	return Button;
}

// ================== Dados ==================

void USurvivalInventoryWidget::SetInventory(USurvivalInventoryComponent* InInventory)
{
	if (Inventory.Get() == InInventory)
	{
		Refresh();
		return;
	}
	if (Inventory.IsValid())
	{
		Inventory->OnInventoryChanged.RemoveDynamic(this, &USurvivalInventoryWidget::Refresh);
	}
	Inventory = InInventory;
	if (InInventory)
	{
		InInventory->OnInventoryChanged.AddUniqueDynamic(this, &USurvivalInventoryWidget::Refresh);
	}
	Refresh();
}

void USurvivalInventoryWidget::NativeDestruct()
{
	if (Inventory.IsValid())
	{
		Inventory->OnInventoryChanged.RemoveDynamic(this, &USurvivalInventoryWidget::Refresh);
	}
	Super::NativeDestruct();
}

void USurvivalInventoryWidget::Refresh()
{
	const USurvivalInventoryComponent* Inv = Inventory.Get();
	if (!Inv || !WeightBar)
	{
		return;
	}

	const TArray<FSurvivalInventorySlot>& Slots = Inv->GetSlots();
	for (int32 i = 0; i < SlotWidgets.Num(); ++i)
	{
		const FSurvivalInventorySlot Data = Slots.IsValidIndex(i) ? Slots[i] : FSurvivalInventorySlot();
		const bool bEquipped = !Data.IsEmpty() && Data.ItemId == Inv->GetEquippedItem();
		SlotWidgets[i]->SetData(Data, i == SelectedIndex, bEquipped);
	}

	// Barra de peso com as faixas do roteiro §15 (os limites vêm do Survival Stats)
	const float Fraction = Inv->GetWeightFraction();
	const USurvivalStatsComponent* Stats = Inv->GetOwner()->FindComponentByClass<USurvivalStatsComponent>();
	const ESurvivalWeightBand Band = Stats ? Stats->GetWeightBand() : ESurvivalWeightBand::Normal;
	WeightBar->SetPercent(FMath::Min(Fraction, 1.f));
	WeightBar->SetFillColorAndOpacity(Band == ESurvivalWeightBand::Normal ? BackpackStyle::WeightOk() : (Band == ESurvivalWeightBand::Heavy ? BackpackStyle::WeightSlow() : BackpackStyle::WeightMax()));
	const TCHAR* BandText = Band == ESurvivalWeightBand::Heavy ? TEXT("  pesado") : (Band == ESurvivalWeightBand::Overloaded ? TEXT("  sobrecarregado") : TEXT(""));
	WeightText->SetText(FText::FromString(FString::Printf(TEXT("Peso  %.1f / %.0f kg%s"), Inv->GetTotalWeight(), Inv->MaxWeight, BandText)));

	UpdateInfo();
}

void USurvivalInventoryWidget::UpdateInfo()
{
	const USurvivalInventoryComponent* Inv = Inventory.Get();
	if (!Inv || !InfoText)
	{
		return;
	}

	const int32 ShowIndex = Inv->GetSlots().IsValidIndex(HoveredIndex) ? HoveredIndex : SelectedIndex;
	const FSurvivalInventorySlot* ItemSlot = Inv->GetSlots().IsValidIndex(ShowIndex) ? &Inv->GetSlots()[ShowIndex] : nullptr;
	const FSurvivalItemDef* Def = ItemSlot ? SurvivalItems::Find(ItemSlot->ItemId) : nullptr;
	if (!Def || ItemSlot->IsEmpty())
	{
		InfoText->SetText(FText::FromString(TEXT("Passe o mouse num item para ver os detalhes.")));
		return;
	}

	TArray<FString> Effects;
	if (Def->Hunger > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("+%.0f fome"), Def->Hunger));
	}
	if (Def->Thirst > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("+%.0f sede"), Def->Thirst));
	}
	if (Def->HealAmount > 0.f)
	{
		Effects.Add(FString::Printf(TEXT("cura %.0f de vida em %.0f s"), Def->HealAmount, Def->HealDuration));
	}
	if (Def->bIsMeleeWeapon)
	{
		Effects.Add(FString::Printf(TEXT("arma: dano %.0f, alcance %.1f m  (clique duplo: equipar)"), Def->MeleeDamage, Def->MeleeRange / 100.f));
	}
	const FString EffectText = Effects.Num() > 0 ? FString::Join(Effects, TEXT(", ")) : TEXT("sem uso direto");

	InfoText->SetText(FText::FromString(FString::Printf(TEXT("%s  x%d   |   %.1f kg cada (%.1f kg)\n%s"),
		*Def->DisplayName.ToString(), ItemSlot->Count, Def->Weight, Def->Weight * ItemSlot->Count, *EffectText)));
}

// ================== Ações ==================

void USurvivalInventoryWidget::SelectSlot(int32 Index)
{
	SelectedIndex = Index;
	Refresh();
}

void USurvivalInventoryWidget::SetHoveredSlot(int32 Index)
{
	HoveredIndex = Index;
	UpdateInfo();
}

void USurvivalInventoryWidget::UseSlot(int32 Index)
{
	if (USurvivalInventoryComponent* Inv = Inventory.Get())
	{
		Inv->RequestUseSlot(Index);
	}
}

void USurvivalInventoryWidget::OpenContextMenu(int32 Index, const FVector2D& ScreenPosition)
{
	const USurvivalInventoryComponent* Inv = Inventory.Get();
	if (!Inv || !Inv->GetSlots().IsValidIndex(Index) || Inv->GetSlots()[Index].IsEmpty() || !ContextMenu || !Root)
	{
		CloseContextMenu();
		return;
	}

	MenuIndex = Index;
	SelectSlot(Index);
	if (UCanvasPanelSlot* MenuSlot = Cast<UCanvasPanelSlot>(ContextMenu->Slot))
	{
		MenuSlot->SetPosition(Root->GetCachedGeometry().AbsoluteToLocal(ScreenPosition) + FVector2D(4.f, 4.f));
	}
	ContextMenu->SetVisibility(ESlateVisibility::Visible);
}

void USurvivalInventoryWidget::CloseContextMenu()
{
	MenuIndex = INDEX_NONE;
	if (ContextMenu)
	{
		ContextMenu->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USurvivalInventoryWidget::OnMenuUse()
{
	UseSlot(MenuIndex);
	CloseContextMenu();
}

void USurvivalInventoryWidget::OnMenuDropOne()
{
	if (USurvivalInventoryComponent* Inv = Inventory.Get())
	{
		Inv->RequestDropSlot(MenuIndex, 1);
	}
	CloseContextMenu();
}

void USurvivalInventoryWidget::OnMenuDropAll()
{
	if (USurvivalInventoryComponent* Inv = Inventory.Get())
	{
		Inv->RequestDropSlot(MenuIndex, 0);
	}
	CloseContextMenu();
}

// ================== Mouse e teclado ==================

FReply USurvivalInventoryWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Clique fora de tudo: fecha o menu e "engole" o clique
	CloseContextMenu();
	return FReply::Handled();
}

FReply USurvivalInventoryWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Tab || InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (ASurvivalDosGuriCharacter* Character = Cast<ASurvivalDosGuriCharacter>(GetOwningPlayerPawn()))
		{
			Character->SetInventoryOpen(false);
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

bool USurvivalInventoryWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const USurvivalInventoryDragOperation* Operation = Cast<USurvivalInventoryDragOperation>(InOperation);
	USurvivalInventoryComponent* Inv = Inventory.Get();
	if (!Operation || !Inv)
	{
		return false;
	}

	// Soltou dentro da mochila mas fora de um slot: não faz nada
	if (Backpack && Backpack->GetCachedGeometry().IsUnderLocation(InDragDropEvent.GetScreenSpacePosition()))
	{
		return true;
	}

	// Soltou fora da mochila: larga no chão
	Inv->RequestDropSlot(Operation->FromIndex, 0);
	return true;
}
