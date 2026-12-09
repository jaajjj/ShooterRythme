// Copyright Epic Games, Inc. All Rights Reserved.

#include "FinalProjectCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "FinalProject.h"
#include "Music/MusicLayer.h"
#include "FinalProjectGameMode.h"
#include "Settings/RhythmSettings.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Character/MusicAttackVisual.h"
#include "Character/EnemyBase.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

AFinalProjectCharacter::AFinalProjectCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);
	DefaultCapsuleRadius = 34.0f;

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;

	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(44.0f);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	DefaultGroundFriction = GetCharacterMovement()->GroundFriction;
	DefaultBrakingDeceleration = GetCharacterMovement()->BrakingDecelerationWalking;
	DefaultMaxWalkSpeedCrouched = GetCharacterMovement()->MaxWalkSpeedCrouched;

	// Configuration par défaut des 3 instruments (modifiable dans BP_FinalProjectCharacter)
	GuitarAttack.BaseDamage = 25.0f;
	GuitarAttack.DamagePercentPerCombo = 0.05f;
	GuitarAttack.Range = 800.0f;
	GuitarAttack.RadiusOrHalfAngle = 35.0f; // Demi-angle du cône (degrés)
	GuitarAttack.NoteColor = FLinearColor(1.0f, 0.4f, 0.0f, 1.0f); // Orange
	GuitarAttack.NoteCount = 7;
	GuitarAttack.VisualDuration = 0.35f;
	GuitarAttack.VfxForwardOffset = 60.0f;
	GuitarAttack.VfxVerticalOffset = -25.0f;

	TrumpetAttack.BaseDamage = 35.0f;
	TrumpetAttack.DamagePercentPerCombo = 0.05f;
	TrumpetAttack.Range = 2000.0f;
	TrumpetAttack.RadiusOrHalfAngle = 80.0f; // Rayon de la ligne (cm)
	TrumpetAttack.NoteColor = FLinearColor(1.0f, 0.85f, 0.0f, 1.0f); // Jaune
	TrumpetAttack.NoteCount = 6;
	TrumpetAttack.VisualDuration = 0.32f;
	TrumpetAttack.VfxForwardOffset = 60.0f;
	TrumpetAttack.VfxVerticalOffset = -22.0f;

	PianoAttack.BaseDamage = 40.0f;
	PianoAttack.DamagePercentPerCombo = 0.05f;
	PianoAttack.Range = 450.0f;
	PianoAttack.RadiusOrHalfAngle = 450.0f; // Rayon autour du joueur (cm)
	PianoAttack.NoteColor = FLinearColor(0.05f, 0.45f, 1.0f, 1.0f); // Bleu
	PianoAttack.NoteCount = 12;
	PianoAttack.VisualDuration = 0.38f;
	PianoAttack.VfxForwardOffset = 0.0f;
	PianoAttack.VfxVerticalOffset = -65.0f;

	PrimaryActorTick.bCanEverTick = true;
}

void AFinalProjectCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	SlowMoGauge = SlowMoMaxDuration;

	if (FirstPersonCameraComponent)
	{
		BaseFOV = FirstPersonCameraComponent->FieldOfView;
		BaseFirstPersonFOV = FirstPersonCameraComponent->FirstPersonFieldOfView;
	}

	if (const URhythmSettings* Settings = GetDefault<URhythmSettings>())
	{
		BeatToleranceSec = Settings->BeatToleranceSec;
	}

	if (UMusicLayer* Music = GetWorld()->GetSubsystem<UMusicLayer>())
	{
		Music->OnBeat.AddDynamic(this, &AFinalProjectCharacter::OnMusicBeatReceived);
	}

	// Pré-alloue le pool visuel d'attaques musicales et équipe l'arme par défaut (Guitare)
	InitAttackVisualPool();
	ChangerArme(DefaultWeaponID);
}

void AFinalProjectCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateSlowMo(GetWorld()->GetDeltaSeconds());

	if (FirstPersonCameraComponent && FMath::Abs(CurrentFovOffset) > 0.005f)
	{
		CurrentFovOffset = FMath::FInterpTo(CurrentFovOffset, 0.0f, DeltaSeconds, FovInterpSpeed);
		FirstPersonCameraComponent->SetFieldOfView(BaseFOV + CurrentFovOffset);
		FirstPersonCameraComponent->SetFirstPersonFieldOfView(BaseFirstPersonFOV + CurrentFovOffset);
	}
	CurrentSlideRoll = FMath::FInterpTo(CurrentSlideRoll, TargetSlideRoll, DeltaSeconds, 8.0f);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FRotator ControlRot = PC->GetControlRotation();
		ControlRot.Roll = CurrentSlideRoll;
		PC->SetControlRotation(ControlRot);
	}

	if (bIsSliding)
	{
		PerformSlideRepulse();
	}
}


void AFinalProjectCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AFinalProjectCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AFinalProjectCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFinalProjectCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFinalProjectCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AFinalProjectCharacter::LookInput);

		//tire
		if (TirAction)
		{
			EnhancedInputComponent->BindAction(TirAction, ETriggerEvent::Started, this, &AFinalProjectCharacter::DoFire);
		}
		
		// changement d'arme
		if (SwitchArme1Action)
		{
			EnhancedInputComponent->BindAction(SwitchArme1Action, ETriggerEvent::Triggered, this, &AFinalProjectCharacter::SelectGuitar);
		}

		if (SwitchArme2Action)
		{
			EnhancedInputComponent->BindAction(SwitchArme2Action, ETriggerEvent::Triggered, this, &AFinalProjectCharacter::SelectTrumpet);
		}

		if (SwitchArme3Action)
		{
			EnhancedInputComponent->BindAction(SwitchArme3Action, ETriggerEvent::Triggered, this, &AFinalProjectCharacter::SelectPiano);
		}
		
		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &AFinalProjectCharacter::StartSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &AFinalProjectCharacter::StopSprint);
		}

		if (SlowMoAction)
		{
			EnhancedInputComponent->BindAction(SlowMoAction, ETriggerEvent::Started, this, &AFinalProjectCharacter::StartSlowMo);
			EnhancedInputComponent->BindAction(SlowMoAction, ETriggerEvent::Completed, this, &AFinalProjectCharacter::StopSlowMo);
		}

		if (SlideAction)
		{
			EnhancedInputComponent->BindAction(SlideAction, ETriggerEvent::Started, this, &AFinalProjectCharacter::StartSlide);
		}
	}
	else
	{
		UE_LOG(LogFinalProject, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AFinalProjectCharacter::MoveInput(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);

}

void AFinalProjectCharacter::LookInput(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void AFinalProjectCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AFinalProjectCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void AFinalProjectCharacter::DoJumpStart()
{
	Jump();
}

void AFinalProjectCharacter::DoJumpEnd()
{
	StopJumping();
}

void AFinalProjectCharacter::DoFire()
{
	UMusicLayer* Music = GetWorld()->GetSubsystem<UMusicLayer>();
	AFinalProjectGameMode* GM = Cast<AFinalProjectGameMode>(GetWorld()->GetAuthGameMode());
	
	if (!Music || !GM)
	{
		return;
	}

	const float OffsetMs = Music->GetBeatOffsetMs();
	OnPlayerShoot.Broadcast(OffsetMs, BeatToleranceSec * 1000.0f);

	//vérifie si le tir tombe dans la fenêtre du beat
	if (Music->IsOnBeat(BeatToleranceSec))
	{
		GM->AjouterCombo();
		const int32 CurrentCombo = GM->GetCombo();

		if (CurrentCombo >= GM->GetSeuilArme())
		{
			PerformWeaponAttack(CurrentCombo);
		}

		//debug
		if (GEngine)
		{
			const FString Msg = FString::Printf(TEXT("ON BEAT (%+.0f ms) | Combo : %d"), OffsetMs, CurrentCombo);
			GEngine->AddOnScreenDebugMessage(1, 1.5f, FColor::Green, Msg);
		}
	}
	else
	{
		GM->ResetCombo();
		//debug
		if (GEngine)
		{
			const FString Msg = FString::Printf(TEXT("RATE (%+.0f ms) | Combo : 0"), OffsetMs);
			GEngine->AddOnScreenDebugMessage(1, 1.5f, FColor::Red, Msg);
		}
	}
}

void AFinalProjectCharacter::OnMusicBeatReceived(int32 Bar, int32 Beat)
{
	// Effet FOV Kick rythmique à chaque beat
	if (BeatFovKickAmount > 0.0f && FirstPersonCameraComponent)
	{
		const float Multiplier = (bAccentuateFirstBeat && Beat == 1) ? 1.4f : 1.0f;
		CurrentFovOffset = -BeatFovKickAmount * Multiplier;
		FirstPersonCameraComponent->SetFieldOfView(BaseFOV + CurrentFovOffset);
		FirstPersonCameraComponent->SetFirstPersonFieldOfView(BaseFirstPersonFOV + CurrentFovOffset);
	}
}


void AFinalProjectCharacter::ChangerArme(FName WeaponID)
{
	CurrentWeaponID = WeaponID;

	if (UMusicLayer* Music = GetWorld()->GetSubsystem<UMusicLayer>())
	{
		Music->SetActivePisteArme(WeaponID, 0.15f);
		//debug
		if (GEngine)
		{
			const FString Msg = FString::Printf(TEXT("ARME ACTIVE : %s"), *WeaponID.ToString());
			GEngine->AddOnScreenDebugMessage(3, 2.0f, FColor::Yellow, Msg);
		}
	}
}

const FWeaponAttackConfig& AFinalProjectCharacter::GetWeaponAttackConfig(FName WeaponID) const
{
	if (WeaponID == TEXT("trumpet"))
	{
		return TrumpetAttack;
	}
	if (WeaponID == TEXT("piano"))
	{
		return PianoAttack;
	}
	return GuitarAttack;
}

void AFinalProjectCharacter::PerformWeaponAttack(int32 CurrentCombo)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FWeaponAttackConfig& Config = GetWeaponAttackConfig(CurrentWeaponID);
	const float FinalDamage = Config.BaseDamage * (1.0f + static_cast<float>(CurrentCombo) * Config.DamagePercentPerCombo);

	FVector AimOrigin = GetActorLocation();
	FVector AimDir = GetActorForwardVector();
	FRotator AimRot = GetActorRotation();

	if (FirstPersonCameraComponent)
	{
		AimOrigin = FirstPersonCameraComponent->GetComponentLocation();
		AimDir = FirstPersonCameraComponent->GetForwardVector();
		AimRot = FirstPersonCameraComponent->GetComponentRotation();
	}

	const FVector PlayerLoc = GetActorLocation();
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	TSet<AActor*> HitTargets;
	float VisualRange = Config.Range;

	if (CurrentWeaponID == TEXT("trumpet"))
	{
		// Attaque linéaire longue portée : touche tous les ennemis dans la ligne
		FVector EndPoint = AimOrigin + AimDir * Config.Range;

		FHitResult WallHit;
		if (World->LineTraceSingleByChannel(WallHit, AimOrigin, EndPoint, ECC_WorldStatic, QueryParams))
		{
			EndPoint = WallHit.ImpactPoint;
		}

		const float EffectiveLength = FMath::Max(1.0f, FVector::Dist(AimOrigin, EndPoint));
		VisualRange = EffectiveLength;
		const FVector BoxCenter = AimOrigin + AimDir * (EffectiveLength * 0.5f);
		const FVector BoxHalfExtent(EffectiveLength * 0.5f, Config.RadiusOrHalfAngle, Config.RadiusOrHalfAngle);

		TArray<FOverlapResult> Overlaps;
		if (World->OverlapMultiByChannel(Overlaps, BoxCenter, AimRot.Quaternion(), ECC_Pawn, FCollisionShape::MakeBox(BoxHalfExtent), QueryParams))
		{
			for (const FOverlapResult& Overlap : Overlaps)
			{
				AActor* HitActor = Overlap.GetActor();
				if (HitActor && HitActor != this && HitActor->IsA<APawn>())
				{
					FVector TargetLoc = HitActor->GetActorLocation();
					float EnemyRadius = 0.0f;
					float EnemyHalfHeight = 0.0f;

					if (const ACharacter* EnemyChar = Cast<ACharacter>(HitActor))
					{
						if (const UCapsuleComponent* Cap = EnemyChar->GetCapsuleComponent())
						{
							EnemyRadius = Cap->GetScaledCapsuleRadius();
							EnemyHalfHeight = Cap->GetScaledCapsuleHalfHeight();
						}
					}

					// Projette sur la ligne et tolère la hauteur de la capsule de l'ennemi
					const FVector ClosestOnBeam = FMath::ClosestPointOnSegment(TargetLoc, AimOrigin, EndPoint);
					TargetLoc.Z = FMath::Clamp(ClosestOnBeam.Z, TargetLoc.Z - EnemyHalfHeight, TargetLoc.Z + EnemyHalfHeight);

					if (FVector::Dist(ClosestOnBeam, TargetLoc) <= Config.RadiusOrHalfAngle + EnemyRadius)
					{
						HitTargets.Add(HitActor);
					}
				}
			}
		}

		if (bDrawAttackDebug)
		{
			DrawDebugCylinder(World, AimOrigin, EndPoint, Config.RadiusOrHalfAngle, 12, Config.NoteColor.ToFColor(true), false, 0.4f, 0, 2.0f);
		}
	}
	else if (CurrentWeaponID == TEXT("piano"))
	{
		// Attaque circulaire autour du joueur (360°) à portée réduite
		TArray<FOverlapResult> Overlaps;
		if (World->OverlapMultiByChannel(Overlaps, PlayerLoc, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Config.Range), QueryParams))
		{
			for (const FOverlapResult& Overlap : Overlaps)
			{
				AActor* HitActor = Overlap.GetActor();
				if (HitActor && HitActor != this && HitActor->IsA<APawn>())
				{
					HitTargets.Add(HitActor);
				}
			}
		}

		if (bDrawAttackDebug)
		{
			DrawDebugSphere(World, PlayerLoc, Config.Range, 24, Config.NoteColor.ToFColor(true), false, 0.4f, 0, 2.0f);
		}
	}
	else
	{
		// Guitare (défaut) : attaque en cône (étroit près du joueur, s'élargit à portée moyenne)
		TArray<FOverlapResult> Overlaps;
		if (World->OverlapMultiByChannel(Overlaps, AimOrigin, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Config.Range), QueryParams))
		{
			const float HalfAngleRad = FMath::DegreesToRadians(FMath::Clamp(Config.RadiusOrHalfAngle, 1.0f, 89.0f));
			const float CosHalfAngle = FMath::Cos(HalfAngleRad);

			for (const FOverlapResult& Overlap : Overlaps)
			{
				AActor* HitActor = Overlap.GetActor();
				if (HitActor && HitActor != this && HitActor->IsA<APawn>())
				{
					FVector TargetLoc = HitActor->GetActorLocation();
					float EnemyHalfHeight = 0.0f;

					if (const ACharacter* EnemyChar = Cast<ACharacter>(HitActor))
					{
						if (const UCapsuleComponent* Cap = EnemyChar->GetCapsuleComponent())
						{
							EnemyHalfHeight = Cap->GetScaledCapsuleHalfHeight();
						}
					}

					// Ajuste la hauteur cible dans la capsule ennemie par rapport au rayon de visée
					const float ProjAlongAim = FMath::Max(0.0f, FVector::DotProduct(TargetLoc - AimOrigin, AimDir));
					const float AimZAtEnemy = AimOrigin.Z + AimDir.Z * ProjAlongAim;
					TargetLoc.Z = FMath::Clamp(AimZAtEnemy, TargetLoc.Z - EnemyHalfHeight, TargetLoc.Z + EnemyHalfHeight);

					const FVector ToEnemy = TargetLoc - AimOrigin;
					const float Dist = ToEnemy.Size();
					if (Dist > KINDA_SMALL_NUMBER && Dist <= Config.Range)
					{
						const float Dot = FVector::DotProduct(AimDir, ToEnemy / Dist);
						if (Dot >= CosHalfAngle)
						{
							HitTargets.Add(HitActor);
						}
					}
				}
			}
		}

		if (bDrawAttackDebug)
		{
			const float HalfAngleRad = FMath::DegreesToRadians(FMath::Clamp(Config.RadiusOrHalfAngle, 1.0f, 89.0f));
			DrawDebugCone(World, AimOrigin, AimDir, Config.Range, HalfAngleRad, HalfAngleRad, 16, Config.NoteColor.ToFColor(true), false, 0.4f, 0, 2.0f);
		}
	}

	// Applique les dégâts à tous les ennemis dans la zone
	for (AActor* Target : HitTargets)
	{
		UGameplayStatics::ApplyDamage(
			Target,
			FinalDamage,
			GetController(),
			this,
			UDamageType::StaticClass()
		);
	}

	// Lance le visuel géométrique + notes de musique 3D (Object Pooling)
	if (AMusicAttackVisual* Visual = GetOrSpawnAttackVisual())
	{
		FAttackVisualParams Params;
		Params.Color = Config.NoteColor;
		Params.Duration = Config.VisualDuration;
		Params.NoteCount = Config.NoteCount;
		Params.NoteMesh = NoteMesh;
		Params.NoteMaterial = NoteMaterial;
		Params.WaveMaterial = WaveMaterial;
		Params.NoteScale = NoteScale;
		Params.NoteRotationOffset = NoteRotationOffset;
		Params.BeamThickness = TrumpetBeamThickness;
		Params.RadiusOrHalfAngle = Config.RadiusOrHalfAngle;

		if (CurrentWeaponID == TEXT("trumpet"))
		{
			Params.Shape = EAttackVisualShape::Line;
			const FVector AimTarget = AimOrigin + AimDir * VisualRange;
			const float SafeForward = FMath::Min(Config.VfxForwardOffset, VisualRange * 0.5f);
			Params.Origin = AimOrigin + AimDir * SafeForward + FVector(0.0f, 0.0f, Config.VfxVerticalOffset);
			Params.Rotation = (AimTarget - Params.Origin).Rotation();
			Params.Range = FMath::Max(20.0f, FVector::Dist(Params.Origin, AimTarget));
		}
		else if (CurrentWeaponID == TEXT("piano"))
		{
			Params.Shape = EAttackVisualShape::Ring;
			Params.Origin = PlayerLoc + FVector(0.0f, 0.0f, Config.VfxVerticalOffset);
			Params.Rotation = FRotator(0.0f, GetActorRotation().Yaw, 0.0f);
			Params.Range = Config.Range;
		}
		else
		{
			Params.Shape = EAttackVisualShape::Cone;
			const FVector AimTarget = AimOrigin + AimDir * Config.Range;
			Params.Origin = AimOrigin + AimDir * Config.VfxForwardOffset + FVector(0.0f, 0.0f, Config.VfxVerticalOffset);
			Params.Rotation = (AimTarget - Params.Origin).Rotation();
			Params.Range = FMath::Max(40.0f, Config.Range - Config.VfxForwardOffset);
		}

		Visual->ActivateVisual(Params);
	}
}

void AFinalProjectCharacter::InitAttackVisualPool()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 i = 0; i < AttackVisualPoolSize; ++i)
	{
		if (AMusicAttackVisual* Visual = World->SpawnActor<AMusicAttackVisual>(AMusicAttackVisual::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
		{
			Visual->DeactivateToPool();
			AttackVisualPool.Add(Visual);
		}
	}
}

AMusicAttackVisual* AFinalProjectCharacter::GetOrSpawnAttackVisual()
{
	for (AMusicAttackVisual* Visual : AttackVisualPool)
	{
		if (IsValid(Visual) && !Visual->IsVisualActive())
		{
			return Visual;
		}
	}

	if (UWorld* World = GetWorld())
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (AMusicAttackVisual* NewVisual = World->SpawnActor<AMusicAttackVisual>(AMusicAttackVisual::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
		{
			AttackVisualPool.Add(NewVisual);
			return NewVisual;
		}
	}

	return nullptr;
}

void AFinalProjectCharacter::UpdateSlowMo(float RealDeltaSeconds)
{
	bool bWantSlowMo = false;

	if (SlowMoLockRemaining > 0.0f)
	{
		SlowMoLockRemaining = FMath::Max(0.0f, SlowMoLockRemaining - RealDeltaSeconds);
	}
	else if (bSlowMoHeld && SlowMoGauge > 0.0f)
	{
		SlowMoGauge = FMath::Max(0.0f, SlowMoGauge - RealDeltaSeconds);
		bWantSlowMo = SlowMoGauge > 0.0f;
		if (!bWantSlowMo)
		{
			SlowMoLockRemaining = SlowMoLockDuration;
			bSlowMoHeld = false;
		}
	}
	else
	{
		SlowMoGauge = FMath::Min(SlowMoMaxDuration, SlowMoGauge + SlowMoRechargePerSec * RealDeltaSeconds);
	}

	if (bWantSlowMo != bSlowMoActive)
	{
		SetSlowMoActive(bWantSlowMo);
	}
}

void AFinalProjectCharacter::SetSlowMoActive(bool bActive)
{
	bSlowMoActive = bActive;
	const float MovementScale = bActive ? SlowMoMovementScale : 1.0f;
	CustomTimeDilation = MovementScale;

	for (TActorIterator<AEnemyBase> It(GetWorld()); It; ++It)
	{
		It->CustomTimeDilation = MovementScale;
	}

	if (UMusicLayer* Music = GetWorld()->GetSubsystem<UMusicLayer>())
	{
		Music->SetTimeScale(bActive ? SlowMoMusicScale : 1.0f);
	}
}

void AFinalProjectCharacter::StartSprint()
{
	bIsSprinting = true;
	if (!bIsSliding)
	{
		GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
		//debug
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(20, 1.0f, FColor::Cyan, FString::Printf(TEXT("SPRINT ACTIF - Vitesse: %f"), GetCharacterMovement()->MaxWalkSpeed));
		}
	}
}

void AFinalProjectCharacter::StopSprint()
{
	bIsSprinting = false;
	if (!bIsSliding)
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		//debug
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(20, 1.0f, FColor::Orange, FString::Printf(TEXT("MARCHE NORMALE - Vitesse: %f"), GetCharacterMovement()->MaxWalkSpeed));
		}
	}
}

void AFinalProjectCharacter::StartSlide()
{
	if (!GetCharacterMovement()->IsMovingOnGround() || bIsSliding)
	{
		return;
	}

	if (GetVelocity().Size() < (WalkSpeed * 0.7f))
	{
		return;
	}

	bIsSliding = true;
	TargetSlideRoll = -6.0f;
	SlidePushedActors.Empty();

	Crouch();

	// Réduit la capsule et passe la réponse aux Pawns en Overlap pour traverser la horde sans être coincé
	GetCapsuleComponent()->SetCapsuleRadius(SlideCapsuleRadius);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	GetCharacterMovement()->GroundFriction = 0.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 0.0f;

	GetCharacterMovement()->MaxWalkSpeedCrouched = SlideImpulse;

	FVector SlideDirection = GetVelocity().GetSafeNormal2D();
	if (SlideDirection.IsNearlyZero())
	{
		SlideDirection = GetActorForwardVector();
	}
	LaunchCharacter(SlideDirection * SlideImpulse, true, false);

	// Première répulsion dès le lancement de la glissade
	PerformSlideRepulse();

	GetWorld()->GetTimerManager().SetTimer(
		SlideTimerHandle,
		this,
		&AFinalProjectCharacter::StopSlide,
		SlideDuration / CustomTimeDilation,
		false
	);
}

void AFinalProjectCharacter::StopSlide()
{
	if (!bIsSliding)
	{
		return;
	}

	bIsSliding = false;
	TargetSlideRoll = 0.0f;
	SlidePushedActors.Empty();
	GetWorld()->GetTimerManager().ClearTimer(SlideTimerHandle);

	UnCrouch();

	// Rétablit le rayon et la collision physique normale
	GetCapsuleComponent()->SetCapsuleRadius(DefaultCapsuleRadius);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

	GetCharacterMovement()->GroundFriction = DefaultGroundFriction;
	GetCharacterMovement()->BrakingDecelerationWalking = DefaultBrakingDeceleration;
	GetCharacterMovement()->MaxWalkSpeedCrouched = DefaultMaxWalkSpeedCrouched;
	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
}

void AFinalProjectCharacter::PerformSlideRepulse()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector PlayerLoc = GetActorLocation();
	TArray<FOverlapResult> Overlaps;
	FCollisionShape Sphere = FCollisionShape::MakeSphere(SlideRepulseRadius);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	if (World->OverlapMultiByChannel(Overlaps, PlayerLoc, FQuat::Identity, ECC_Pawn, Sphere, QueryParams))
	{
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* HitActor = Overlap.GetActor();
			if (HitActor && HitActor != this && !SlidePushedActors.Contains(HitActor))
			{
				if (ACharacter* EnemyChar = Cast<ACharacter>(HitActor))
				{
					SlidePushedActors.Add(HitActor);

					FVector PushDir = (EnemyChar->GetActorLocation() - PlayerLoc);
					PushDir.Z = 0.0f;
					if (PushDir.IsNearlyZero())
					{
						PushDir = GetActorForwardVector();
					}
					else
					{
						PushDir.Normalize();
					}

					// Répulsion dynamique de l'ennemi touché
					const FVector LaunchVel = PushDir * SlideRepulseForce + FVector(0.0f, 0.0f, SlideRepulseUpwardForce);
					EnemyChar->LaunchCharacter(LaunchVel, true, true);
				}
			}
		}
	}
}

float AFinalProjectCharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	if (DamageAmount <= 0.0f || CurrentHealth <= 0.0f)
	{
		return 0.0f;
	}

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	CurrentHealth = FMath::Clamp(CurrentHealth - ActualDamage, 0.0f, MaxHealth);
	//debug
	UE_LOG(LogTemplateCharacter, Log, TEXT("Player took %f damage, CurrentHealth: %f"), ActualDamage, CurrentHealth);
	if (CurrentHealth <= 0.0f && !bIsDead)
	{
		bIsDead = true;
		UE_LOG(LogTemplateCharacter, Warning, TEXT("Player is DEAD!"));
		if (AFinalProjectGameMode* GM = GetWorld()->GetAuthGameMode<AFinalProjectGameMode>())
		{
			GM->ArreterTimerSurvie();
		}
		OnPlayerDeath();
	}

	return ActualDamage;
}
