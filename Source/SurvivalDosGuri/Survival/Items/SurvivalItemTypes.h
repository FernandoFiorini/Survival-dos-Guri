// SurvivalDosGuri - Tipos de item e lista de itens do jogo

#pragma once

#include "CoreMinimal.h"
#include "SurvivalItemTypes.generated.h"

/** Formato provisório do item no chão (até termos os modelos 3D) */
enum class ESurvivalItemShape : uint8
{
	Cube,
	Cylinder,
	Sphere,
};

/**
 *  Definição de um tipo de item (o que ele é, quanto pesa, o que faz ao usar).
 *  Por enquanto os itens ficam numa lista no código (SurvivalItemTypes.cpp).
 *  Mais tarde dá para trocar por uma Data Table editável na Unreal.
 */
struct FSurvivalItemDef
{
	FName Id;
	FText DisplayName;

	/** Peso de UMA unidade (kg) */
	float Weight = 0.f;

	/** Quantas unidades cabem num slot */
	int32 MaxStack = 1;

	// Efeitos ao usar (0 = nada)
	float Hunger = 0.f;
	float Thirst = 0.f;
	float HealAmount = 0.f;
	float HealDuration = 0.f;

	// Arma branca (equipa com "Usar"; golpeia com F)
	bool bIsMeleeWeapon = false;
	float MeleeDamage = 0.f;
	/** Alcance do golpe (cm) */
	float MeleeRange = 0.f;
	float MeleeStaminaCost = 0.f;
	/** Tempo mínimo entre golpes (s) */
	float MeleeCooldown = 0.f;
	/** Tempo entre apertar e o golpe acertar (s): machado é mais lento */
	float MeleeWindup = 0.f;
	/** Até onde o barulho do golpe chega (cm). Melee é silencioso. */
	float MeleeNoiseRange = 0.f;

	// Visual provisório no chão
	ESurvivalItemShape Shape = ESurvivalItemShape::Cube;
	FVector Scale = FVector(0.2f);
	FLinearColor Color = FLinearColor::White;

	bool IsUsable() const { return Hunger > 0.f || Thirst > 0.f || HealAmount > 0.f; }
};

/** Um slot do inventário: qual item e quantos. Slot vazio = ItemId None. */
USTRUCT(BlueprintType)
struct FSurvivalInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory")
	FName ItemId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory")
	int32 Count = 0;

	bool IsEmpty() const { return ItemId.IsNone() || Count <= 0; }
	void Clear() { ItemId = NAME_None; Count = 0; }
};

namespace SurvivalItems
{
	/** Procura um item pelo Id. Retorna nullptr se não existir. */
	const FSurvivalItemDef* Find(FName Id);

	/** Todos os itens do jogo */
	const TArray<FSurvivalItemDef>& GetAll();
}
