// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/MusicAttackVisual.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMusicAttackVisual::AMusicAttackVisual()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	WaveMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("WaveMesh"));
	WaveMesh->SetupAttachment(RootScene);
	WaveMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WaveMesh->SetGenerateOverlapEvents(false);
	WaveMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicMatFinder.Succeeded())
	{
		DefaultFallbackMaterial = BasicMatFinder.Object;
	}

	SetActorHiddenInGame(true);
}

void AMusicAttackVisual::EnsureNoteComponentCount(int32 DesiredCount)
{
	while (NotePoolComponents.Num() < DesiredCount)
	{
		const FName CompName(*FString::Printf(TEXT("NoteMesh_%d"), NotePoolComponents.Num()));
		UStaticMeshComponent* NoteComp = NewObject<UStaticMeshComponent>(this, CompName);
		if (!NoteComp)
		{
			break;
		}

		NoteComp->SetupAttachment(RootScene);
		NoteComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		NoteComp->SetGenerateOverlapEvents(false);
		NoteComp->SetCastShadow(false);
		NoteComp->SetVisibility(false);
		NoteComp->RegisterComponent();

		NotePoolComponents.Add(NoteComp);
	}
}

void AMusicAttackVisual::ApplyMaterialParams(UMaterialInstanceDynamic* DynMat, const FLinearColor& Color, float Opacity)
{
	if (!DynMat)
	{
		return;
	}

	DynMat->SetVectorParameterValue(FName("NoteColor"), Color);
	DynMat->SetVectorParameterValue(FName("Color"), Color);
	DynMat->SetVectorParameterValue(FName("BaseColor"), Color);
	DynMat->SetScalarParameterValue(FName("Opacity"), Opacity);
	DynMat->SetScalarParameterValue(FName("Alpha"), Opacity);
}

void AMusicAttackVisual::SetupDynamicMaterials(const FAttackVisualParams& Params)
{
	UMaterialInterface* BaseWaveMat = Params.WaveMaterial ? Params.WaveMaterial.Get() : DefaultFallbackMaterial.Get();
	if (BaseWaveMat)
	{
		if (!WaveDynMat || WaveDynMat->Parent != BaseWaveMat)
		{
			WaveDynMat = UMaterialInstanceDynamic::Create(BaseWaveMat, this);
		}
		WaveMesh->SetMaterial(0, WaveDynMat);
		ApplyMaterialParams(WaveDynMat, Params.Color, 1.0f);
	}

	UMaterialInterface* BaseNoteMat = Params.NoteMaterial ? Params.NoteMaterial.Get() : DefaultFallbackMaterial.Get();
	if (BaseNoteMat)
	{
		if (!NoteDynMat || NoteDynMat->Parent != BaseNoteMat)
		{
			NoteDynMat = UMaterialInstanceDynamic::Create(BaseNoteMat, this);
		}
		ApplyMaterialParams(NoteDynMat, Params.Color, 1.0f);
	}
}

void AMusicAttackVisual::BuildWaveGeometry(const FAttackVisualParams& Params)
{
	WaveMesh->ClearAllMeshSections();

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;

	if (Params.Shape == EAttackVisualShape::Line)
	{
		// Faisceau hexagonal droit du joueur jusqu'à la portée effective
		constexpr int32 Sides = 6;
		const float Radius = FMath::Max(2.0f, Params.BeamThickness);
		const float Length = FMath::Max(10.0f, Params.Range);

		for (int32 i = 0; i < Sides; ++i)
		{
			const float A0 = (2.0f * PI * i) / Sides;
			const float A1 = (2.0f * PI * (i + 1)) / Sides;

			const FVector Dir0(0.0f, FMath::Cos(A0), FMath::Sin(A0));
			const FVector Dir1(0.0f, FMath::Cos(A1), FMath::Sin(A1));

			const FVector P00 = Dir0 * Radius;
			const FVector P01 = Dir1 * Radius;
			const FVector P10 = FVector(Length, 0.0f, 0.0f) + Dir0 * Radius;
			const FVector P11 = FVector(Length, 0.0f, 0.0f) + Dir1 * Radius;

			const FVector AvgNormal = (Dir0 + Dir1).GetSafeNormal();
			const int32 BaseIdx = Vertices.Num();

			Vertices.Add(P00);
			Vertices.Add(P10);
			Vertices.Add(P11);
			Vertices.Add(P01);

			Normals.Add(AvgNormal);
			Normals.Add(AvgNormal);
			Normals.Add(AvgNormal);
			Normals.Add(AvgNormal);

			UVs.Add(FVector2D(0.0f, static_cast<float>(i) / Sides));
			UVs.Add(FVector2D(1.0f, static_cast<float>(i) / Sides));
			UVs.Add(FVector2D(1.0f, static_cast<float>(i + 1) / Sides));
			UVs.Add(FVector2D(0.0f, static_cast<float>(i + 1) / Sides));

			Triangles.Add(BaseIdx + 0);
			Triangles.Add(BaseIdx + 1);
			Triangles.Add(BaseIdx + 2);
			Triangles.Add(BaseIdx + 0);
			Triangles.Add(BaseIdx + 2);
			Triangles.Add(BaseIdx + 3);
		}
	}
	else if (Params.Shape == EAttackVisualShape::Cone)
	{
		// Éventail / cône plat double face devant le joueur
		constexpr int32 Segments = 16;
		const float HalfAngleRad = FMath::DegreesToRadians(FMath::Clamp(Params.RadiusOrHalfAngle, 1.0f, 89.0f));
		const float InnerR = 35.0f;
		const float OuterR = FMath::Max(InnerR + 10.0f, Params.Range);
		constexpr float HalfThicknessZ = 0.5f;

		for (int32 i = 0; i < Segments; ++i)
		{
			const float T0 = static_cast<float>(i) / Segments;
			const float T1 = static_cast<float>(i + 1) / Segments;
			const float A0 = FMath::Lerp(-HalfAngleRad, HalfAngleRad, T0);
			const float A1 = FMath::Lerp(-HalfAngleRad, HalfAngleRad, T1);

			const FVector Dir0(FMath::Cos(A0), FMath::Sin(A0), 0.0f);
			const FVector Dir1(FMath::Cos(A1), FMath::Sin(A1), 0.0f);

			// Face supérieure (+Z)
			const int32 TopIdx = Vertices.Num();
			Vertices.Add(Dir0 * InnerR + FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir0 * OuterR + FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir1 * OuterR + FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir1 * InnerR + FVector(0.0f, 0.0f, HalfThicknessZ));

			for (int32 k = 0; k < 4; ++k) Normals.Add(FVector::UpVector);
			UVs.Add(FVector2D(T0, 0.0f));
			UVs.Add(FVector2D(T0, 1.0f));
			UVs.Add(FVector2D(T1, 1.0f));
			UVs.Add(FVector2D(T1, 0.0f));

			Triangles.Add(TopIdx + 0);
			Triangles.Add(TopIdx + 2);
			Triangles.Add(TopIdx + 1);
			Triangles.Add(TopIdx + 0);
			Triangles.Add(TopIdx + 3);
			Triangles.Add(TopIdx + 2);

			// Face inférieure (-Z)
			const int32 BotIdx = Vertices.Num();
			Vertices.Add(Dir0 * InnerR - FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir0 * OuterR - FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir1 * OuterR - FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir1 * InnerR - FVector(0.0f, 0.0f, HalfThicknessZ));

			for (int32 k = 0; k < 4; ++k) Normals.Add(FVector::DownVector);
			UVs.Add(FVector2D(T0, 0.0f));
			UVs.Add(FVector2D(T0, 1.0f));
			UVs.Add(FVector2D(T1, 1.0f));
			UVs.Add(FVector2D(T1, 0.0f));

			Triangles.Add(BotIdx + 0);
			Triangles.Add(BotIdx + 1);
			Triangles.Add(BotIdx + 2);
			Triangles.Add(BotIdx + 0);
			Triangles.Add(BotIdx + 2);
			Triangles.Add(BotIdx + 3);
		}
	}
	else // Ring (Piano)
	{
		// Anneau 360° autour du joueur
		constexpr int32 Segments = 32;
		const float OuterR = FMath::Max(40.0f, Params.Range);
		const float InnerR = OuterR * 0.82f;
		constexpr float HalfThicknessZ = 0.5f;

		for (int32 i = 0; i < Segments; ++i)
		{
			const float T0 = static_cast<float>(i) / Segments;
			const float T1 = static_cast<float>(i + 1) / Segments;
			const float A0 = T0 * 2.0f * PI;
			const float A1 = T1 * 2.0f * PI;

			const FVector Dir0(FMath::Cos(A0), FMath::Sin(A0), 0.0f);
			const FVector Dir1(FMath::Cos(A1), FMath::Sin(A1), 0.0f);

			const int32 TopIdx = Vertices.Num();
			Vertices.Add(Dir0 * InnerR + FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir0 * OuterR + FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir1 * OuterR + FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir1 * InnerR + FVector(0.0f, 0.0f, HalfThicknessZ));

			for (int32 k = 0; k < 4; ++k) Normals.Add(FVector::UpVector);
			UVs.Add(FVector2D(T0, 0.0f));
			UVs.Add(FVector2D(T0, 1.0f));
			UVs.Add(FVector2D(T1, 1.0f));
			UVs.Add(FVector2D(T1, 0.0f));

			Triangles.Add(TopIdx + 0);
			Triangles.Add(TopIdx + 2);
			Triangles.Add(TopIdx + 1);
			Triangles.Add(TopIdx + 0);
			Triangles.Add(TopIdx + 3);
			Triangles.Add(TopIdx + 2);

			const int32 BotIdx = Vertices.Num();
			Vertices.Add(Dir0 * InnerR - FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir0 * OuterR - FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir1 * OuterR - FVector(0.0f, 0.0f, HalfThicknessZ));
			Vertices.Add(Dir1 * InnerR - FVector(0.0f, 0.0f, HalfThicknessZ));

			for (int32 k = 0; k < 4; ++k) Normals.Add(FVector::DownVector);
			UVs.Add(FVector2D(T0, 0.0f));
			UVs.Add(FVector2D(T0, 1.0f));
			UVs.Add(FVector2D(T1, 1.0f));
			UVs.Add(FVector2D(T1, 0.0f));

			Triangles.Add(BotIdx + 0);
			Triangles.Add(BotIdx + 1);
			Triangles.Add(BotIdx + 2);
			Triangles.Add(BotIdx + 0);
			Triangles.Add(BotIdx + 2);
			Triangles.Add(BotIdx + 3);
		}
	}

	WaveMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
}

void AMusicAttackVisual::ActivateVisual(const FAttackVisualParams& Params)
{
	bIsActive = true;
	CurrentShape = Params.Shape;
	ElapsedTime = 0.0f;
	TotalDuration = FMath::Max(0.08f, Params.Duration);
	CurrentColor = Params.Color;
	BaseNoteScale = FMath::Max(0.001f, Params.NoteScale);

	SetActorLocationAndRotation(Params.Origin, Params.Rotation);

	SetupDynamicMaterials(Params);
	BuildWaveGeometry(Params);

	WaveMesh->SetRelativeScale3D(CurrentShape == EAttackVisualShape::Line ? FVector::OneVector : FVector(0.15f, 0.15f, 1.0f));
	WaveMesh->SetVisibility(true);

	// Prépare les trajectoires des notes de musique 3D
	ActiveNoteCount = (Params.NoteMesh != nullptr) ? FMath::Max(0, Params.NoteCount) : 0;
	EnsureNoteComponentCount(ActiveNoteCount);

	NoteStartOffsets.SetNum(ActiveNoteCount);
	NoteEndOffsets.SetNum(ActiveNoteCount);
	NoteLocalRotations.SetNum(ActiveNoteCount);

	for (int32 i = 0; i < NotePoolComponents.Num(); ++i)
	{
		UStaticMeshComponent* NoteComp = NotePoolComponents[i];
		if (!NoteComp)
		{
			continue;
		}

		if (i >= ActiveNoteCount)
		{
			NoteComp->SetVisibility(false);
			continue;
		}

		NoteComp->SetStaticMesh(Params.NoteMesh);
		if (NoteDynMat)
		{
			const int32 NumMats = NoteComp->GetNumMaterials();
			for (int32 m = 0; m < NumMats; ++m)
			{
				NoteComp->SetMaterial(m, NoteDynMat);
			}
		}

		if (CurrentShape == EAttackVisualShape::Line)
		{
			// Trompette : rangée de notes qui filent droit devant le long du faisceau
			const float T = (ActiveNoteCount > 1) ? static_cast<float>(i) / static_cast<float>(ActiveNoteCount - 1) : 1.0f;
			const float StartDist = 40.0f + T * 80.0f;
			const float EndDist = FMath::Lerp(Params.Range * 0.35f, Params.Range * 0.95f, T);

			NoteStartOffsets[i] = FVector(StartDist, 0.0f, 0.0f);
			NoteEndOffsets[i] = FVector(EndDist, 0.0f, 0.0f);
			NoteLocalRotations[i] = Params.NoteRotationOffset;
		}
		else if (CurrentShape == EAttackVisualShape::Cone)
		{
			// Guitare : éventail régulier réparti sur l'angle du cône
			const float T = (ActiveNoteCount > 1) ? static_cast<float>(i) / static_cast<float>(ActiveNoteCount - 1) : 0.5f;
			const float AngleRad = FMath::DegreesToRadians(FMath::Lerp(-Params.RadiusOrHalfAngle, Params.RadiusOrHalfAngle, T));
			const FVector Dir(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);

			NoteStartOffsets[i] = Dir * 45.0f + FVector(0.0f, 0.0f, 10.0f);
			NoteEndOffsets[i] = Dir * (Params.Range * 0.95f) + FVector(0.0f, 0.0f, 10.0f);
			NoteLocalRotations[i] = Dir.Rotation() + Params.NoteRotationOffset;
		}
		else // Ring (Piano)
		{
			// Piano : cercle uniforme à 360° autour du joueur
			const float AngleRad = (2.0f * PI * i) / FMath::Max(1, ActiveNoteCount);
			const FVector Dir(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f);

			NoteStartOffsets[i] = Dir * 55.0f + FVector(0.0f, 0.0f, 15.0f);
			NoteEndOffsets[i] = Dir * (Params.Range * 0.95f) + FVector(0.0f, 0.0f, 15.0f);
			NoteLocalRotations[i] = Dir.Rotation() + Params.NoteRotationOffset;
		}

		NoteComp->SetRelativeLocationAndRotation(NoteStartOffsets[i], NoteLocalRotations[i]);
		NoteComp->SetRelativeScale3D(FVector(BaseNoteScale));
		NoteComp->SetVisibility(true);
	}

	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
}

void AMusicAttackVisual::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsActive)
	{
		return;
	}

	ElapsedTime += DeltaTime;
	const float Alpha = FMath::Clamp(ElapsedTime / TotalDuration, 0.0f, 1.0f);
	const float EaseOut = 1.0f - FMath::Pow(1.0f - Alpha, 2.5f);
	const float FadeOpacity = 1.0f - Alpha;

	// Anime la forme de la zone (faisceau, cône ou onde circulaire)
	if (CurrentShape == EAttackVisualShape::Line)
	{
		const float ThicknessScale = FMath::Lerp(1.0f, 0.08f, Alpha);
		WaveMesh->SetRelativeScale3D(FVector(1.0f, ThicknessScale, ThicknessScale));
	}
	else
	{
		// S'étend rapidement jusqu'à 100% de la portée puis s'affine
		const float Expand = FMath::Clamp(EaseOut * 1.25f, 0.15f, 1.0f);
		WaveMesh->SetRelativeScale3D(FVector(Expand, Expand, 1.0f));
	}

	ApplyMaterialParams(WaveDynMat, CurrentColor, FadeOpacity);
	ApplyMaterialParams(NoteDynMat, CurrentColor, FadeOpacity);

	// Anime chaque note le long de sa trajectoire
	const float NoteScaleMult = (Alpha < 0.7f) ? 1.0f : FMath::Lerp(1.0f, 0.0f, (Alpha - 0.7f) / 0.3f);
	const FVector CurrentNoteScale(BaseNoteScale * NoteScaleMult);

	for (int32 i = 0; i < ActiveNoteCount; ++i)
	{
		if (NotePoolComponents.IsValidIndex(i) && NotePoolComponents[i])
		{
			const FVector Pos = FMath::Lerp(NoteStartOffsets[i], NoteEndOffsets[i], EaseOut);
			NotePoolComponents[i]->SetRelativeLocation(Pos);
			NotePoolComponents[i]->SetRelativeScale3D(CurrentNoteScale);
		}
	}

	if (Alpha >= 1.0f)
	{
		DeactivateToPool();
	}
}

void AMusicAttackVisual::DeactivateToPool()
{
	bIsActive = false;
	SetActorTickEnabled(false);
	SetActorHiddenInGame(true);

	if (WaveMesh)
	{
		WaveMesh->SetVisibility(false);
	}

	for (UStaticMeshComponent* NoteComp : NotePoolComponents)
	{
		if (NoteComp)
		{
			NoteComp->SetVisibility(false);
		}
	}
}
