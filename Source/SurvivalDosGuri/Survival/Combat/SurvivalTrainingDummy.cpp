// SurvivalDosGuri - Boneco de treino: leva dano (melee e tiro), mostra a vida, cai e levanta

#include "Survival/Combat/SurvivalTrainingDummy.h"
#include "Survival/SurvivalStatsComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ASurvivalTrainingDummy::ASurvivalTrainingDummy()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;

	// Não anda, não precisa de IA
	GetCharacterMovement()->GravityScale = 1.f;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCharacterMovement()->MaxWalkSpeed = 0.f;

	Stats = CreateDefaultSubobject<USurvivalStatsComponent>(TEXT("Survival Stats"));
	Stats->bHasNeeds = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	// O pivô fica no pé do boneco (a cápsula tem o centro no meio)
	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(GetCapsuleComponent());
	Pivot->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));

	// Visual provisório: só aparência (quem leva o golpe é a cápsula)
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Pivot);
	Body->SetStaticMesh(CylinderFinder.Object);
	Body->SetRelativeLocation(FVector(0.f, 0.f, 75.f));
	Body->SetRelativeScale3D(FVector(0.45f, 0.45f, 1.5f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(Pivot);
	Head->SetStaticMesh(SphereFinder.Object);
	Head->SetRelativeLocation(FVector(0.f, 0.f, 172.f));
	Head->SetRelativeScale3D(FVector(0.4f));
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(GetCapsuleComponent());
	Label->SetRelativeLocation(FVector(0.f, 0.f, 140.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(18.f);
	Label->SetTextRenderColor(FColor::White);
}

void ASurvivalTrainingDummy::BeginPlay()
{
	Super::BeginPlay();

	Stats->OnHealthChanged.AddDynamic(this, &ASurvivalTrainingDummy::HandleHealthChanged);
	Stats->OnDeath.AddDynamic(this, &ASurvivalTrainingDummy::HandleDeath);
	LastHealth = Stats->GetHealth();
	UpdateLabel();
}

void ASurvivalTrainingDummy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// O texto sempre de frente para quem está olhando (só visual, cada máquina faz o seu)
	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (PC->PlayerCameraManager)
		{
			const FVector ToCamera = PC->PlayerCameraManager->GetCameraLocation() - Label->GetComponentLocation();
			Label->SetWorldRotation(FRotator(0.f, ToCamera.Rotation().Yaw, 0.f));
		}
	}

	// Cai/levanta suavemente
	const FRotator Target(bFallen ? -80.f : 0.f, 0.f, 0.f);
	const FRotator Current = Pivot->GetRelativeRotation();
	if (!Current.Equals(Target, 0.5f))
	{
		Pivot->SetRelativeRotation(FMath::RInterpTo(Current, Target, DeltaSeconds, 8.f));
	}
}

void ASurvivalTrainingDummy::HandleHealthChanged(float NewValue, float MaxValue)
{
	if (NewValue < LastHealth)
	{
		LastDamage = LastHealth - NewValue;
	}
	LastHealth = NewValue;

	// Vida voltou: levanta
	if (bFallen && NewValue > 0.f)
	{
		bFallen = false;
	}
	UpdateLabel();
}

void ASurvivalTrainingDummy::HandleDeath(AController* Killer)
{
	bFallen = true;
	UpdateLabel();

	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(RespawnTimer, this, &ASurvivalTrainingDummy::StandUp, RespawnDelay, false);
	}
}

void ASurvivalTrainingDummy::StandUp()
{
	LastDamage = 0.f;
	Stats->ResetStats();
}

void ASurvivalTrainingDummy::UpdateLabel()
{
	FString Text = FString::Printf(TEXT("Boneco de treino\n%.0f / %.0f"), Stats->GetHealth(), Stats->MaxHealth);
	if (LastDamage > 0.f)
	{
		Text += FString::Printf(TEXT("   (-%.0f)"), LastDamage);
	}
	if (bFallen)
	{
		Text = TEXT("Boneco de treino\nDERRUBADO!");
	}
	Label->SetText(FText::FromString(Text));
}
