// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "FinalProjectCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UStaticMesh;
class UMaterialInterface;
class AMusicAttackVisual;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerShootRhythm, float, OffsetMs, float, ToleranceMaxMs);

USTRUCT(BlueprintType)
struct FWeaponAttackConfig
{
	GENERATED_BODY()

	// Dégâts de base avant bonus de combo
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0.0"))
	float BaseDamage = 25.0f;

	// Bonus en pourcentage ajouté par combo (ex: 0.05 = +5% par combo)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0.0"))
	float DamagePercentPerCombo = 0.05f;

	// Portée de l'attaque (cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (ClampMin = "10.0"))
	float Range = 800.0f;

	// Guitare : demi-angle du cône (degrés) | Trompette : rayon de la ligne (cm) | Piano : ignoré (utilise Range)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (ClampMin = "1.0"))
	float RadiusOrHalfAngle = 35.0f;

	// Couleur de l'onde et des notes de musique
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	FLinearColor NoteColor = FLinearColor(1.0f, 0.45f, 0.0f, 1.0f);

	// Nombre de notes de musique projetées dans la zone
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual", meta = (ClampMin = "0", ClampMax = "24"))
	int32 NoteCount = 7;

	// Durée de l'effet visuel en secondes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual", meta = (ClampMin = "0.08"))
	float VisualDuration = 0.35f;

	// Décalage vers l'avant pour le point de départ de l'onde (cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	float VfxForwardOffset = 60.0f;

	// Décalage vertical du point de départ (cm, négatif = sous la caméra)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	float VfxVerticalOffset = -25.0f;
};

UCLASS(abstract)
class AFinalProjectCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

protected:
	
	void BeginPlay();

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
	
	/** Sprint Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* SprintAction;

	/** Slide Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* SlideAction;
	
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* TirAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> SwitchArme1Action;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> SwitchArme2Action;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> SwitchArme3Action;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputAction> SlowMoAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music Timing", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float BeatToleranceSec = 0.12f;
	
	//fonction appelée à chaque beat par MusicLayer
	UFUNCTION()
	void OnMusicBeatReceived(int32 Bar, int32 Beat);

	//effet FOV
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Rhythm", meta = (ClampMin = "0.0", ClampMax = "15.0"))
	float BeatFovKickAmount = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Rhythm", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float FovInterpSpeed = 16.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Rhythm")
	bool bAccentuateFirstBeat = true;

	float BaseFOV = 90.0f;
	float BaseFirstPersonFOV = 70.0f;
	float CurrentFovOffset = 0.0f;
	
public:
	AFinalProjectCharacter();

	// --- Santé du Joueur ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	float CurrentHealth = 100.0f;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const { return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	void Heal(float HealAmount) { CurrentHealth = FMath::Clamp(CurrentHealth + HealAmount, 0.0f, MaxHealth); }

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	bool bIsDead = false;

	UFUNCTION(BlueprintImplementableEvent, Category = "Health")
	void OnPlayerDeath();
	
	UPROPERTY(BlueprintAssignable, Category = "Rhythm")
	FOnPlayerShootRhythm OnPlayerShoot;
	
	// --- Vitesses et Sprint ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint")
	float WalkSpeed = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Sprint")
	float SprintSpeed = 650.f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement|Sprint")
	bool bIsSprinting = false;

	// --- Glissade (Slide) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Slide")
	float SlideImpulse = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Slide")
	float SlideDuration = 0.8f;

	float DefaultGroundFriction = 8.0f;
	float DefaultBrakingDeceleration = 2048.0f;
	float DefaultMaxWalkSpeedCrouched = 200.0f;
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement|Slide")
	bool bIsSliding = false;
	
	FTimerHandle SlideTimerHandle;

	float TargetSlideRoll = 0.0f;
	float CurrentSlideRoll = 0.0f;
	
	FVector BaseCameraLocation = FVector(-2.8f, 5.89f, 0.0f);
	float CurrentSlideDown = 0.0f;
	float TargetSlideDown = 0.0f;
	
	float NormalCameraZ = 65.0f;
	float SlideCameraZ = 15.0f;
	float CurrentCameraZ = 65.0f;

	// --- Répulsion des ennemis et esquive pendant la glissade ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Slide")
	float SlideRepulseRadius = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Slide")
	float SlideRepulseForce = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Slide")
	float SlideRepulseUpwardForce = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Slide")
	float SlideCapsuleRadius = 20.0f;

	float DefaultCapsuleRadius = 34.0f;

	TSet<TWeakObjectPtr<AActor>> SlidePushedActors;

	void PerformSlideRepulse();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMo", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float SlowMoMovementScale = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMo", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float SlowMoMusicScale = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMo", meta = (ClampMin = "0.1"))
	float SlowMoMaxDuration = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMo", meta = (ClampMin = "0.0"))
	float SlowMoRechargePerSec = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMo", meta = (ClampMin = "0.0"))
	float SlowMoLockDuration = 3.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SlowMo")
	float SlowMoGauge = 5.0f;

	UFUNCTION(BlueprintPure, Category = "SlowMo")
	float GetSlowMoPercent() const { return SlowMoMaxDuration > 0.0f ? SlowMoGauge / SlowMoMaxDuration : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "SlowMo")
	bool IsSlowMoLocked() const { return SlowMoLockRemaining > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "SlowMo")
	bool IsSlowMoActive() const { return bSlowMoActive; }

	void StartSlowMo() { bSlowMoHeld = true; }
	void StopSlowMo() { bSlowMoHeld = false; }
	void UpdateSlowMo(float RealDeltaSeconds);
	void SetSlowMoActive(bool bActive);

	float SlowMoLockRemaining = 0.0f;
	bool bSlowMoHeld = false;
	bool bSlowMoActive = false;

	void StartSprint();
	void StopSprint();
	void StartSlide();
	void StopSlide();
	
	virtual void Tick(float DeltaSeconds) override;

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
	
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoFire();
		
	
public:
	// --- Stats & Kills ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	int32 KillCount = 0;

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void AddKill() { ++KillCount; }

	//instruments et changement d'arme
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapons")
	FName DefaultWeaponID = TEXT("guitar");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Weapons")
	FName CurrentWeaponID = TEXT("guitar");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapons")
	FWeaponAttackConfig GuitarAttack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapons")
	FWeaponAttackConfig TrumpetAttack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Weapons")
	FWeaponAttackConfig PianoAttack;

	// --- Visuel des attaques (Onde géométrique + Notes 3D) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Visual")
	TObjectPtr<UStaticMesh> NoteMesh = nullptr;

	// Optionnel : matériau pour les notes (doit idéalement avoir un paramètre Vector "NoteColor")
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Visual")
	TObjectPtr<UMaterialInterface> NoteMaterial = nullptr;

	// Optionnel : matériau pour le faisceau / cône / anneau (doit idéalement avoir "NoteColor" et "Opacity")
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Visual")
	TObjectPtr<UMaterialInterface> WaveMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Visual", meta = (ClampMin = "0.001"))
	float NoteScale = 0.035f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Visual")
	FRotator NoteRotationOffset = FRotator(0.0f, 90.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Visual", meta = (ClampMin = "2.0"))
	float TrumpetBeamThickness = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Visual", meta = (ClampMin = "1", ClampMax = "20"))
	int32 AttackVisualPoolSize = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Debug")
	bool bDrawAttackDebug = false;

	void ChangerArme(FName WeaponID);
	void SelectGuitar()  { ChangerArme(TEXT("guitar")); }
	void SelectTrumpet() { ChangerArme(TEXT("trumpet")); }
	void SelectPiano()   { ChangerArme(TEXT("piano")); }

protected:
	void PerformWeaponAttack(int32 CurrentCombo);
	const FWeaponAttackConfig& GetWeaponAttackConfig(FName WeaponID) const;
	void InitAttackVisualPool();
	AMusicAttackVisual* GetOrSpawnAttackVisual();

	UPROPERTY()
	TArray<TObjectPtr<AMusicAttackVisual>> AttackVisualPool;

protected:

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

public:

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

};

