// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MusicAttackVisual.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EAttackVisualShape : uint8
{
	Line,
	Cone,
	Ring
};

USTRUCT()
struct FAttackVisualParams
{
	GENERATED_BODY()

	EAttackVisualShape Shape = EAttackVisualShape::Cone;
	FVector Origin = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	float Range = 800.0f;
	float RadiusOrHalfAngle = 35.0f;
	float BeamThickness = 10.0f;
	FLinearColor Color = FLinearColor(1.0f, 0.4f, 0.0f, 1.0f);
	float Duration = 0.35f;

	int32 NoteCount = 7;
	TObjectPtr<UStaticMesh> NoteMesh = nullptr;
	TObjectPtr<UMaterialInterface> NoteMaterial = nullptr;
	TObjectPtr<UMaterialInterface> WaveMaterial = nullptr;
	float NoteScale = 0.035f;
	FRotator NoteRotationOffset = FRotator(0.0f, 90.0f, 0.0f);
};

UCLASS()
class FINALPROJECT_API AMusicAttackVisual : public AActor
{
	GENERATED_BODY()

public:
	AMusicAttackVisual();

	virtual void Tick(float DeltaTime) override;

	void ActivateVisual(const FAttackVisualParams& Params);
	void DeactivateToPool();

	bool IsVisualActive() const { return bIsActive; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> WaveMesh;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> NotePoolComponents;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DefaultFallbackMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> WaveDynMat;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> NoteDynMat;

private:
	void EnsureNoteComponentCount(int32 DesiredCount);
	void BuildWaveGeometry(const FAttackVisualParams& Params);
	void SetupDynamicMaterials(const FAttackVisualParams& Params);
	void ApplyMaterialParams(UMaterialInstanceDynamic* DynMat, const FLinearColor& Color, float Opacity);

	bool bIsActive = false;
	EAttackVisualShape CurrentShape = EAttackVisualShape::Cone;
	float ElapsedTime = 0.0f;
	float TotalDuration = 0.35f;
	FLinearColor CurrentColor = FLinearColor::White;
	float BaseNoteScale = 0.035f;
	int32 ActiveNoteCount = 0;

	TArray<FVector> NoteStartOffsets;
	TArray<FVector> NoteEndOffsets;
	TArray<FRotator> NoteLocalRotations;
};
