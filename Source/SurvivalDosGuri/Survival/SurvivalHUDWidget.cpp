// SurvivalDosGuri - HUD com barras de vida e stamina

#include "Survival/SurvivalHUDWidget.h"
#include "Survival/SurvivalStatsComponent.h"
#include "Survival/Items/SurvivalInventoryComponent.h"
#include "Survival/Items/SurvivalItemPickup.h"
#include "Survival/Combat/SurvivalMeleeComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/Character.h"

namespace SurvivalHUD
{
	const FLinearColor HealthColor(0.75f, 0.08f, 0.08f);
	const FLinearColor CriticalHealthColor(1.0000f, 0.1274f, 0.0030f, 1.0f);
	const FLinearColor StaminaColor(0.0000f, 0.5149f, 0.0000f, 1.0f);
	const FLinearColor ExhaustedColor(0.3050f, 0.0000f, 1.0000f, 1.0f);
	constexpr float BarWidth = 320.f;
	constexpr float BarHeight = 30.f;
	constexpr float SmallBarHeight = 18.f;

	// Provisório: cores das barras de fome e sede (o visual final vai para briefing)
	const FLinearColor HungerColor(0.80f, 0.45f, 0.10f);
	const FLinearColor ThirstColor(0.10f, 0.45f, 0.90f);
	const FLinearColor NeedCriticalColor(0.90f, 0.10f, 0.10f);

}

TSharedRef<SWidget> USurvivalHUDWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}
	return Super::RebuildWidget();
}

void USurvivalHUDWidget::BuildLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	// Posição das Barras de vida e stamina
	UVerticalBox* Bars = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Bars"));
	if (UCanvasPanelSlot* BarsSlot = Root->AddChildToCanvas(Bars))
	{
		BarsSlot->SetAnchors(FAnchors(1.f, 1.f));
		BarsSlot->SetAlignment(FVector2D(1.f, 1.f));
		BarsSlot->SetPosition(FVector2D(-30.f, -30.f));
		BarsSlot->SetAutoSize(true);
	}

	UTextBlock* Text = nullptr;
	HealthBar = MakeBar(Bars, SurvivalHUD::HealthColor, Text, SurvivalHUD::BarHeight);
	HealthText = Text;
	StaminaBar = MakeBar(Bars, SurvivalHUD::StaminaColor, Text, SurvivalHUD::BarHeight);
	StaminaText = Text;
	HungerBar = MakeBar(Bars, SurvivalHUD::HungerColor, Text, SurvivalHUD::SmallBarHeight);
	HungerText = Text;
	ThirstBar = MakeBar(Bars, SurvivalHUD::ThirstColor, Text, SurvivalHUD::SmallBarHeight);
	ThirstText = Text;

	// Peso (embaixo das barras, alinhado à direita)
	WeightText = MakeText(Root, 11, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-30.f, -8.f));
	WeightText->SetJustification(ETextJustify::Right);

	// Arma na mão (canto inferior esquerdo)
	WeaponText = MakeText(Root, 14, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(30.f, -30.f));

	// Marcador de acerto: um "x" na mira
	HitMarker = MakeText(Root, 26, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	HitMarker->SetText(FText::FromString(TEXT("x")));
	HitMarker->SetVisibility(ESlateVisibility::Collapsed);

	// Aviso de interação, um pouco abaixo da mira
	PromptText = MakeText(Root, 16, FAnchors(0.5f, 0.58f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	PromptText->SetJustification(ETextJustify::Center);

	// Mensagem no centro da tela (morte)
	CenterMessage = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CenterMessage"));
	FSlateFontInfo BigFont = CenterMessage->GetFont();
	BigFont.Size = 42;
	CenterMessage->SetFont(BigFont);
	CenterMessage->SetColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.1f, 0.1f)));
	CenterMessage->SetJustification(ETextJustify::Center);
	CenterMessage->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* MsgSlot = Root->AddChildToCanvas(CenterMessage))
	{
		MsgSlot->SetAnchors(FAnchors(0.5f, 0.4f));
		MsgSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		MsgSlot->SetAutoSize(true);
	}
}

UTextBlock* USurvivalHUDWidget::MakeText(UCanvasPanel* Root, int32 FontSize, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = FontSize;
	Text->SetFont(Font);
	Text->SetShadowOffset(FVector2D(1.f, 1.f));
	Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	if (UCanvasPanelSlot* TextSlot = Root->AddChildToCanvas(Text))
	{
		TextSlot->SetAnchors(Anchors);
		TextSlot->SetAlignment(Alignment);
		TextSlot->SetPosition(Position);
		TextSlot->SetAutoSize(true);
	}
	return Text;
}

UProgressBar* USurvivalHUDWidget::MakeBar(UVerticalBox* Parent, const FLinearColor& Color, UTextBlock*& OutText, float Height)
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(SurvivalHUD::BarWidth);
	Size->SetHeightOverride(Height);
	if (UVerticalBoxSlot* VSlot = Parent->AddChildToVerticalBox(Size))
	{
		VSlot->SetPadding(FMargin(0.f, 3.f));
	}

	// Barra com o número por cima
	UOverlay* Overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Size->AddChild(Overlay);

	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	Bar->SetFillColorAndOpacity(Color);
	Bar->SetPercent(1.f);
	if (UOverlaySlot* BarSlot = Overlay->AddChildToOverlay(Bar))
	{
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
		BarSlot->SetVerticalAlignment(VAlign_Fill);
	}

	OutText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	FSlateFontInfo SmallFont = OutText->GetFont();
	SmallFont.Size = 11;
	OutText->SetFont(SmallFont);
	OutText->SetShadowOffset(FVector2D(1.f, 1.f));
	OutText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	if (UOverlaySlot* TextSlot = Overlay->AddChildToOverlay(OutText))
	{
		TextSlot->SetHorizontalAlignment(HAlign_Center);
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
	return Bar;
}

void USurvivalHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const APawn* Pawn = GetOwningPlayerPawn();
	const USurvivalStatsComponent* Stats = Pawn ? Pawn->FindComponentByClass<USurvivalStatsComponent>() : nullptr;
	const ACharacter* Char = Cast<ACharacter>(Pawn); //Var personagem

	if (!Stats || !HealthBar)
	{
		return;
	}

	//Stats
	const bool personagemCorrendo = Stats->IsSprinting();
	const bool personagemCansado = Stats->IsExhausted();
	const bool criticalHealth = Stats->GetHealth() <= Stats->MaxHealth * 0.30f;
	const bool personagemMorto = Stats->IsDead();
	const bool personagemAgachado = Char && Char->bIsCrouched;
	//const bool personagemPulando = Char && Char->bIsJum;

	StaminaBar->SetPercent(Stats->GetStamina() / Stats->MaxStamina);
	StaminaBar->SetFillColorAndOpacity(Stats->IsExhausted() ? SurvivalHUD::ExhaustedColor : SurvivalHUD::StaminaColor);
	
	HealthBar->SetPercent(Stats->GetHealth() / Stats->MaxHealth);

	//CriticalHealthColor
	HealthBar->SetFillColorAndOpacity(criticalHealth ? SurvivalHUD::CriticalHealthColor : SurvivalHUD::HealthColor);
	HealthText->SetText(FText::FromString(FString::Printf(TEXT("Vida  %.0f / %.0f%s"), Stats->GetHealth(), Stats->MaxHealth,
		Stats->IsHealing() ? TEXT("  (curando)") : TEXT(""))));

	// Fome e sede: ficam vermelhas abaixo de 30%
	const float HungerPct = Stats->GetHunger() / Stats->MaxHunger;
	const float ThirstPct = Stats->GetThirst() / Stats->MaxThirst;
	HungerBar->SetPercent(HungerPct);
	ThirstBar->SetPercent(ThirstPct);
	HungerBar->SetFillColorAndOpacity(HungerPct < Stats->NeedsPenaltyStartFraction ? SurvivalHUD::NeedCriticalColor : SurvivalHUD::HungerColor);
	ThirstBar->SetFillColorAndOpacity(ThirstPct < Stats->NeedsPenaltyStartFraction ? SurvivalHUD::NeedCriticalColor : SurvivalHUD::ThirstColor);
	HungerText->SetText(FText::FromString(FString::Printf(TEXT("Fome  %.0f%%%s"), HungerPct * 100.f, HungerPct <= 0.f ? TEXT("  (faminto!)") : TEXT(""))));
	ThirstText->SetText(FText::FromString(FString::Printf(TEXT("Sede  %.0f%%%s"), ThirstPct * 100.f, ThirstPct <= 0.f ? TEXT("  (desidratado!)") : TEXT(""))));
	
	// Mostra a stamina máxima de agora (reduzida por fome/sede/ferimentos)
	StaminaText->SetText(FText::FromString(FString::Printf(TEXT("Stamina  %.0f / %.0f%s"),
		Stats->GetStamina(), Stats->GetEffectiveMaxStamina(), personagemCansado ? TEXT("  (cansado)") : (personagemCorrendo ? TEXT("  (correndo)") : personagemAgachado ? TEXT("  (agachado)") : TEXT("")))));

	UpdateInventory(Pawn);

	if (personagemMorto)
	{
		CenterMessage->SetText(FText::FromString(TEXT("Você virou comida de zumbi\nrenascendo...")));
		CenterMessage->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		CenterMessage->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USurvivalHUDWidget::UpdateInventory(const APawn* Pawn)
{
	const USurvivalInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<USurvivalInventoryComponent>() : nullptr;
	if (!Inventory || !PromptText)
	{
		return;
	}

	// Peso + faixa (pesado = amarelo, sobrecarregado = vermelho)
	const float Weight = Inventory->GetTotalWeight();
	const USurvivalStatsComponent* Stats = Pawn->FindComponentByClass<USurvivalStatsComponent>();
	const ESurvivalWeightBand Band = Stats ? Stats->GetWeightBand() : ESurvivalWeightBand::Normal;
	const TCHAR* BandText = TEXT("");
	FLinearColor BandColor = FLinearColor::White;
	if (Band == ESurvivalWeightBand::Heavy)
	{
		BandText = TEXT("  (pesado: lento)");
		BandColor = FLinearColor(1.f, 0.75f, 0.2f);
	}
	else if (Band == ESurvivalWeightBand::Overloaded)
	{
		BandText = TEXT("  (sobrecarregado: sem correr)");
		BandColor = FLinearColor(1.f, 0.3f, 0.25f);
	}
	WeightText->SetText(FText::FromString(FString::Printf(TEXT("Peso  %.1f / %.0f kg%s"), Weight, Inventory->MaxWeight, BandText)));
	WeightText->SetColorAndOpacity(FSlateColor(BandColor));

	// Arma na mão e marcador de acerto
	if (const USurvivalMeleeComponent* Melee = Pawn->FindComponentByClass<USurvivalMeleeComponent>())
	{
		const FSurvivalMeleeStats MeleeStats = Melee->GetCurrentStats();
		WeaponText->SetText(FText::FromString(FString::Printf(TEXT("[F] %s   (dano %.0f)"), *Melee->GetCurrentWeaponName().ToString(), MeleeStats.Damage)));
		if (Melee->HasRecentHit())
		{
			HitMarker->SetColorAndOpacity(FSlateColor(Melee->WasRecentHitKill() ? FLinearColor(1.f, 0.15f, 0.1f) : FLinearColor::White));
			HitMarker->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			HitMarker->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// Mensagem recente tem prioridade sobre o "[E] Pegar"
	if (Inventory->HasRecentMessage())
	{
		PromptText->SetText(FText::FromString(Inventory->GetLastMessage()));
		PromptText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.4f, 0.3f)));
		PromptText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else if (const ASurvivalItemPickup* Pickup = Inventory->GetFocusedPickup())
	{
		PromptText->SetText(FText::Format(FText::FromString(TEXT("[E] Pegar {0}")), Pickup->GetPromptText()));
		PromptText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		PromptText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		PromptText->SetVisibility(ESlateVisibility::Collapsed);
	}
}
