#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "RhythmSettings.generated.h"

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Rythme & Audio"))
class FINALPROJECT_API URhythmSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	//décalage audio (en secondes)
	UPROPERTY(config, EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.0", UIMin = "0.0", ClampMax = "0.5", UIMax = "0.5"))
	float AudioLatencyOffsetSec = 0.055f;

	//tolérance de frappe du beat (en secondes, ex: 0.12s = +-120ms)
	UPROPERTY(config, EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.01", UIMin = "0.01", ClampMax = "0.5", UIMax = "0.5"))
	float BeatToleranceSec = 0.12f;

	//volume global de la musique (0.0 à 1.0)
	UPROPERTY(config, EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", UIMin = "0.0", ClampMax = "1.0", UIMax = "1.0"))
	float MusicVolume = 0.8f;

	UFUNCTION(BlueprintPure, Category = "Rhythm Settings")
	static void GetAudioSettings(float& OutMusicVolume, float& OutLatencyMs);

	UFUNCTION(BlueprintCallable, Category = "Rhythm Settings", meta = (WorldContext = "WorldContextObject"))
	static void SaveAudioSettings(const UObject* WorldContextObject, float NewMusicVolume, float NewLatencyMs);
};