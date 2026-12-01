#include "RhythmSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "../Logic/Music/MusicLayer.h"

void URhythmSettings::GetAudioSettings(float& OutMusicVolume, float& OutLatencyMs)
{
	if (const URhythmSettings* Settings = GetDefault<URhythmSettings>())
	{
		OutMusicVolume = FMath::Clamp(Settings->MusicVolume, 0.0f, 1.0f);
		OutLatencyMs = FMath::Clamp(Settings->AudioLatencyOffsetSec, 0.0f, 0.5f) * 1000.0f;
	}
	else
	{
		OutMusicVolume = 0.8f;
		OutLatencyMs = 55.0f;
	}
}

void URhythmSettings::SaveAudioSettings(const UObject* WorldContextObject, float NewMusicVolume, float NewLatencyMs)
{
	const float ClampedVol = FMath::Clamp(NewMusicVolume, 0.0f, 1.0f);
	const float ClampedLatencySec = FMath::Clamp(NewLatencyMs / 1000.0f, 0.0f, 0.5f);

	if (URhythmSettings* Settings = GetMutableDefault<URhythmSettings>())
	{
		Settings->MusicVolume = ClampedVol;
		Settings->AudioLatencyOffsetSec = ClampedLatencySec;
		Settings->SaveConfig();
	}

	if (GEngine && WorldContextObject)
	{
		if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull))
		{
			if (UMusicLayer* MusicLayer = World->GetSubsystem<UMusicLayer>())
			{
				MusicLayer->SetMusicVolume(ClampedVol);
				MusicLayer->AudioLatencyOffsetSec = ClampedLatencySec;
			}
		}
	}
}
