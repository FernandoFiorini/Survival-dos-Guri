// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "SurvivalDosGuriCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class USurvivalStatsComponent;
class USurvivalInventoryComponent;
class USurvivalInventoryWidget;
class USurvivalMeleeComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A basic first person character
 */
UCLASS(abstract)
class ASurvivalDosGuriCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	/** Vida e stamina (replicadas) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USurvivalStatsComponent* SurvivalStats;

	/** Golpe corpo a corpo (soco/faca/machado) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USurvivalMeleeComponent* Melee;

	/** Inventário com peso (replicado só para o dono) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USurvivalInventoryComponent* Inventory;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* MouseLookAction;

	/** Sprint Input Action (segurar para correr) */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* SurvivalSprintAction;
	
public:
	ASurvivalDosGuriCharacter();

protected:

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	/** Começa a correr */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoSprintStart();

	/** Para de correr */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoSprintEnd();

	/** Tecla usada para correr (o código cria o mapeamento sozinho) */
	UPROPERTY(EditAnywhere, Category ="Input")
	FKey SprintKey;

	/** Agachar (criada pelo código; tecla em CrouchKey) */
	UPROPERTY(Transient)
	UInputAction* SurvivalCrouchAction;

	/** Tecla para agachar/levantar */
	UPROPERTY(EditAnywhere, Category ="Input")
	FKey CrouchKey;

	/** Interagir / pegar item (criada pelo código; tecla em InteractKey) */
	UPROPERTY(Transient)
	UInputAction* SurvivalInteractAction;

	/** Abrir/fechar inventário (criada pelo código; tecla em InventoryKey) */
	UPROPERTY(Transient)
	UInputAction* SurvivalInventoryAction;

	/** Golpe corpo a corpo (criada pelo código; tecla em MeleeKey) */
	UPROPERTY(Transient)
	UInputAction* SurvivalMeleeAction;

	UPROPERTY(EditAnywhere, Category ="Input")
	FKey MeleeKey;

	/** Quanto os braços "avançam" no golpe (cm) - feedback provisório até ter animação */
	UPROPERTY(EditAnywhere, Category="Survival")
	float MeleeSwingPush = 18.f;

	/** Golpeia */
	void DoMeleeAttack();

	UPROPERTY(EditAnywhere, Category ="Input")
	FKey InteractKey;

	UPROPERTY(EditAnywhere, Category ="Input")
	FKey InventoryKey;

	/** Pega o item que está olhando */
	void DoInteract();

	/** Abre/fecha a mochila */
	void DoToggleInventory();

	/** Tela da mochila (só existe no jogador local) */
	UPROPERTY(Transient)
	TObjectPtr<USurvivalInventoryWidget> InventoryWidget;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Agacha ou levanta */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoCrouchToggle();

	UPROPERTY(EditAnywhere, Category="Input")
	bool bHoldToCrouch = true;
	void DoCrouchRelease();

	/** Stamina gasta a cada pulo */
	UPROPERTY(EditAnywhere, Category="Survival", meta=(ClampMin=0))
	float JumpStaminaCost = 10.f;

	/** Quanto a câmera desce ao agachar (cm) */
	UPROPERTY(EditAnywhere, Category="Survival", meta=(ClampMin=0))
	float CrouchCameraDrop = 50.f;

	/** Segundos até renascer depois de morrer */
	UPROPERTY(EditAnywhere, Category="Survival", meta=(ClampMin=0))
	float RespawnDelay = 5.f;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void OnJumped_Implementation() override;

	// Caiu no chão (Usado para determinar dano de queda)
	virtual void Landed(const FHitResult& Hit) override;

	UPROPERTY(EditAnywhere, Category="Survival|Fall Damage", meta=(ClampMin=0))
	float FallDamageMinSpeed = 800.f;     // a partir dessa velocidade começa o dano

	UPROPERTY(EditAnywhere, Category="Survival|Fall Damage", meta=(ClampMin=0))
	float FallDamageLethalSpeed = 1500.f;  // nessa velocidade o dano é máximo

	UPROPERTY(EditAnywhere, Category="Survival|Fall Damage", meta=(ClampMin=0))
	float FallDamageMax = 100.f;

	/** Chamado no servidor e nos clientes quando a vida chega a 0 */
	UFUNCTION()
	virtual void HandleDeath(AController* Killer);

	/** Servidor: cria um personagem novo para o jogador */
	void Respawn();

	FTimerHandle RespawnTimer;
	FVector FirstPersonMeshBaseLocation = FVector::ZeroVector;
	bool bDeathHandled = false;

	/** Mapeamento de teclas criado em tempo de execução para a corrida */
	UPROPERTY(Transient)
	class UInputMappingContext* SurvivalMappingContext;

	/** Quando o jogador local assume o personagem: registra a tecla de corrida */
	virtual void PawnClientRestart() override;

public:
	/** TESTE: digite no console (tecla ') "DebugDamage 25" para levar 25 de dano */
	UFUNCTION(Exec)
	void DebugDamage(float Amount = 25.f);

	/** TESTE: digite no console "DebugHeal 25" para curar 25 */
	UFUNCTION(Exec)
	void DebugHeal(float Amount = 25.f);

	/** TESTE: "DebugItem Agua 3" cria 3 águas no chão na sua frente. Itens: Feijao, Agua, Bandagem, Pedra */
	UFUNCTION(Exec)
	void DebugItem(FName ItemId, int32 Count = 1);

	/** TESTE: "DebugBoneco" cria um boneco de treino na sua frente */
	UFUNCTION(Exec)
	void DebugBoneco();

	/** TESTE: "Usar 1" usa o item do slot 1 (a lista do Tab mostra os números) */
	UFUNCTION(Exec)
	void Usar(int32 Slot);

	/** TESTE: "Largar 1" larga o slot 1 inteiro; "Largar 1 2" larga só 2 unidades */
	UFUNCTION(Exec)
	void Largar(int32 Slot, int32 Count = 0);

	/** TESTE: "Mover 1 5" move o slot 1 para o slot 5 (junta ou troca) */
	UFUNCTION(Exec)
	void Mover(int32 FromSlot, int32 ToSlot);

	/** TESTE: "DebugFome 10" deixa a fome em 10 (0 a 100) */
	UFUNCTION(Exec)
	void DebugFome(float Value = 10.f);

	/** TESTE: "DebugSede 10" deixa a sede em 10 (0 a 100) */
	UFUNCTION(Exec)
	void DebugSede(float Value = 10.f);

	/** TESTE: "DebugNeedsSpeed 50" faz fome e sede caírem 50x mais rápido (1 = normal) */
	UFUNCTION(Exec)
	void DebugNeedsSpeed(float Multiplier = 50.f);

	/** TESTE: "DebugBandagem" cura 30 de vida ao longo de 10 s */
	UFUNCTION(Exec)
	void DebugBandagem(float Amount = 30.f, float Duration = 10.f);

protected:
	UFUNCTION(Server, Reliable)
	void ServerDebugNeeds(float NewHunger, float NewThirst, float NeedsSpeed);

	UFUNCTION(Server, Reliable)
	void ServerDebugBandagem(float Amount, float Duration);

	UFUNCTION(Server, Reliable)
	void ServerDebugItem(FName ItemId, int32 Count);

	UFUNCTION(Server, Reliable)
	void ServerDebugBoneco();

	UFUNCTION(Server, Reliable)
	void ServerDebugDamage(float Amount);

	UFUNCTION(Server, Reliable)
	void ServerDebugHeal(float Amount);

protected:

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	
public:

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	/** Está morto? (vida zerada no SurvivalStatsComponent) */
	bool IsDead() const;

	/** Returns the survival stats component **/
	USurvivalStatsComponent* GetSurvivalStats() const { return SurvivalStats; }

	/** Abre/fecha a tela da mochila (mostra o mouse e trava a câmera) */
	void SetInventoryOpen(bool bOpen);

	/** Returns the melee component **/
	USurvivalMeleeComponent* GetMelee() const { return Melee; }

	/** Returns the inventory component **/
	USurvivalInventoryComponent* GetInventory() const { return Inventory; }

};

