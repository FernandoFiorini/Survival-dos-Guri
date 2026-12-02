// SurvivalDosGuri - Item no chão que o jogador pega com E

#include "Survival/Items/SurvivalItemPickup.h"
#include "Survival/Items/SurvivalItemTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ASurvivalItemPickup::ASurvivalItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetNetUpdateFrequency(5.f);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;

	// Bloqueia só a linha de visão (para o E achar o item); jogadores atravessam
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Mesh->SetCanEverAffectNavigation(false);

	// Formas básicas que vêm com a Unreal (visual provisório)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CubeMesh = CubeFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	SphereMesh = SphereFinder.Object;
	BaseMaterial = MaterialFinder.Object;
}

void ASurvivalItemPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASurvivalItemPickup, ItemId);
	DOREPLIFETIME(ASurvivalItemPickup, Count);
}

void ASurvivalItemPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateVisual();
}

void ASurvivalItemPickup::OnRep_Item()
{
	UpdateVisual();
}

void ASurvivalItemPickup::SetItem(FName NewItemId, int32 NewCount)
{
	ItemId = NewItemId;
	Count = FMath::Max(NewCount, 1);
	UpdateVisual();
}

void ASurvivalItemPickup::UpdateVisual()
{
	const FSurvivalItemDef* Def = SurvivalItems::Find(ItemId);
	if (!Def || !Mesh)
	{
		return;
	}

	UStaticMesh* Shape = CubeMesh;
	if (Def->Shape == ESurvivalItemShape::Cylinder)
	{
		Shape = CylinderMesh;
	}
	else if (Def->Shape == ESurvivalItemShape::Sphere)
	{
		Shape = SphereMesh;
	}
	Mesh->SetStaticMesh(Shape);
	Mesh->SetRelativeScale3D(Def->Scale);

	if (BaseMaterial)
	{
		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
		if (!Material || Material->Parent != BaseMaterial)
		{
			Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			Mesh->SetMaterial(0, Material);
		}
		Material->SetVectorParameterValue(TEXT("Color"), Def->Color);
	}
}

FText ASurvivalItemPickup::GetPromptText() const
{
	const FSurvivalItemDef* Def = SurvivalItems::Find(ItemId);
	const FText Name = Def ? Def->DisplayName : FText::FromName(ItemId);
	if (Count > 1)
	{
		return FText::Format(FText::FromString(TEXT("{0} (x{1})")), Name, FText::AsNumber(Count));
	}
	return Name;
}

TArray<FString> ASurvivalItemPickup::GetItemIdOptions()
{
	TArray<FString> Options;
	for (const FSurvivalItemDef& Def : SurvivalItems::GetAll())
	{
		Options.Add(Def.Id.ToString());
	}
	return Options;
}

ASurvivalItemPickup* ASurvivalItemPickup::SpawnDropped(UWorld* World, FName ItemId, int32 Count, const FVector& Location)
{
	if (!World || Count <= 0 || !SurvivalItems::Find(ItemId))
	{
		return nullptr;
	}

	// Procura o chão embaixo do ponto para o item não ficar flutuando
	FVector SpawnLocation = Location;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ItemDrop), false);
	if (World->LineTraceSingleByChannel(Hit, Location + FVector(0.f, 0.f, 50.f), Location - FVector(0.f, 0.f, 500.f), ECC_WorldStatic, Params))
	{
		SpawnLocation = Hit.ImpactPoint;
	}
	// As formas básicas têm 100 cm com o centro no meio: sobe metade da altura
	SpawnLocation.Z += SurvivalItems::Find(ItemId)->Scale.Z * 50.f;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASurvivalItemPickup* Pickup = World->SpawnActor<ASurvivalItemPickup>(ASurvivalItemPickup::StaticClass(), SpawnLocation, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), SpawnParams);
	if (Pickup)
	{
		Pickup->SetItem(ItemId, Count);
	}
	return Pickup;
}
