// SurvivalDosGuri - HUD com barras de vida e stamina

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SurvivalHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;

/**
 *  HUD montado 100% em C++ (não precisa criar nada no editor).
 *  A cada frame lê a vida/stamina do personagem que o jogador controla,
 *  então continua funcionando depois de morrer e renascer.
 */
UCLASS()
class USurvivalHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> StaminaBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StaminaText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HungerBar;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> ThirstBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HungerText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ThirstText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CenterMessage;

	/** "[E] Pegar Lata de feijão" e mensagens curtas ("Mochila cheia!") */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptText;

	/** O que está na mão: "[F] Faca" */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeaponText;

	/** Marcador de acerto na mira */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HitMarker;

	/** Peso carregado, embaixo das barras */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeightText;

private:
	void BuildLayout();
	void UpdateInventory(const APawn* Pawn);
	UTextBlock* MakeText(class UCanvasPanel* Root, int32 FontSize, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position);
	UProgressBar* MakeBar(class UVerticalBox* Parent, const FLinearColor& Color, UTextBlock*& OutText, float Height);
};
