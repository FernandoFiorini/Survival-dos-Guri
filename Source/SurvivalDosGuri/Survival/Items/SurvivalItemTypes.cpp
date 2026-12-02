// SurvivalDosGuri - Lista de itens do jogo

#include "Survival/Items/SurvivalItemTypes.h"

namespace SurvivalItems
{
	static TArray<FSurvivalItemDef> BuildItems()
	{
		TArray<FSurvivalItemDef> Items;

		// Para criar um item novo: copie um bloco, mude o Id (sem espaço/acento) e os valores.
		{
			FSurvivalItemDef& I = Items.AddDefaulted_GetRef();
			I.Id = TEXT("Feijao");
			I.DisplayName = FText::FromString(TEXT("Lata de feijão"));
			I.Weight = 0.4f;
			I.MaxStack = 5;
			I.Hunger = 35.f;
			I.Shape = ESurvivalItemShape::Cylinder;
			I.Scale = FVector(0.12f, 0.12f, 0.15f);
			I.Color = FLinearColor(0.8f, 0.45f, 0.1f);
		}
		{
			FSurvivalItemDef& I = Items.AddDefaulted_GetRef();
			I.Id = TEXT("Agua");
			I.DisplayName = FText::FromString(TEXT("Garrafa de água"));
			I.Weight = 0.5f;
			I.MaxStack = 5;
			I.Thirst = 40.f;
			I.Shape = ESurvivalItemShape::Cylinder;
			I.Scale = FVector(0.1f, 0.1f, 0.3f);
			I.Color = FLinearColor(0.1f, 0.45f, 0.9f);
		}
		{
			FSurvivalItemDef& I = Items.AddDefaulted_GetRef();
			I.Id = TEXT("Bandagem");
			I.DisplayName = FText::FromString(TEXT("Bandagem"));
			I.Weight = 0.1f;
			I.MaxStack = 10;
			I.HealAmount = 30.f;
			I.HealDuration = 10.f;
			I.Shape = ESurvivalItemShape::Cube;
			I.Scale = FVector(0.15f, 0.1f, 0.05f);
			I.Color = FLinearColor(0.95f, 0.95f, 0.9f);
		}
		{
			// Sem uso: serve para testar o peso (e depois para craft)
			FSurvivalItemDef& I = Items.AddDefaulted_GetRef();
			I.Id = TEXT("Pedra");
			I.DisplayName = FText::FromString(TEXT("Pedra"));
			I.Weight = 2.f;
			I.MaxStack = 20;
			I.Shape = ESurvivalItemShape::Sphere;
			I.Scale = FVector(0.2f);
			I.Color = FLinearColor(0.35f, 0.35f, 0.35f);
		}

		{
			FSurvivalItemDef& I = Items.AddDefaulted_GetRef();
			I.Id = TEXT("Faca");
			I.DisplayName = FText::FromString(TEXT("Faca"));
			I.Weight = 0.3f;
			I.MaxStack = 1;
			I.bIsMeleeWeapon = true;
			I.MeleeDamage = 25.f;
			I.MeleeRange = 150.f;
			I.MeleeStaminaCost = 8.f;
			I.MeleeCooldown = 0.5f;
			I.MeleeWindup = 0.12f;
			I.MeleeNoiseRange = 250.f;
			I.Shape = ESurvivalItemShape::Cube;
			I.Scale = FVector(0.3f, 0.05f, 0.03f);
			I.Color = FLinearColor(0.75f, 0.75f, 0.78f);
		}
		{
			FSurvivalItemDef& I = Items.AddDefaulted_GetRef();
			I.Id = TEXT("Machado");
			I.DisplayName = FText::FromString(TEXT("Machado"));
			I.Weight = 2.5f;
			I.MaxStack = 1;
			I.bIsMeleeWeapon = true;
			I.MeleeDamage = 50.f;
			I.MeleeRange = 180.f;
			I.MeleeStaminaCost = 18.f;
			I.MeleeCooldown = 1.1f;
			I.MeleeWindup = 0.35f;
			I.MeleeNoiseRange = 400.f;
			I.Shape = ESurvivalItemShape::Cube;
			I.Scale = FVector(0.6f, 0.08f, 0.2f);
			I.Color = FLinearColor(0.45f, 0.3f, 0.15f);
		}

		return Items;
	}

	const TArray<FSurvivalItemDef>& GetAll()
	{
		static const TArray<FSurvivalItemDef> Items = BuildItems();
		return Items;
	}

	const FSurvivalItemDef* Find(FName Id)
	{
		if (Id.IsNone())
		{
			return nullptr;
		}
		return GetAll().FindByPredicate([Id](const FSurvivalItemDef& Def) { return Def.Id == Id; });
	}
}
