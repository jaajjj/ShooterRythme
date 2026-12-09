#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Sound/QuartzQuantizationUtilities.h"
#include "Containers/Ticker.h"
#include "MusicLayer.generated.h"

class UMusicDataAsset;
class UQuartzClockHandle;
class UAudioComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMusicBeatSignature, int32, Bar, int32, Beat);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnArmePisteChangedSignature, FName, NouvelleArmeID);

UCLASS()
class FINALPROJECT_API UMusicLayer : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	//Déclenché à chaque beat
	UPROPERTY(BlueprintAssignable, Category = "Music")
	FOnMusicBeatSignature OnBeat;

	//Déclenché quand l'arme active change
	UPROPERTY(BlueprintAssignable, Category = "Music")
	FOnArmePisteChangedSignature OnArmePisteChanged;

	UFUNCTION(BlueprintCallable, Category = "Music")
	void StartTrack(UMusicDataAsset* TrackData);

	UFUNCTION(BlueprintCallable, Category = "Music")
	void StopTrack();

	UFUNCTION(BlueprintCallable, Category = "Music")
	void FadeOutTrack(float FadeDuration = 0.55f);

	//active la piste de l'arme instru
	UFUNCTION(BlueprintCallable, Category = "Music")
	void SetActivePisteArme(FName WeaponID, float FadeDuration = 0.15f);

	//autorise ou coupe l'écoute de l'instrument d'arme (déclenché à partir de 5 combos)
	UFUNCTION(BlueprintCallable, Category = "Music")
	void SetArmeAudible(bool bAudible, float FadeDuration = 0.2f);

	//active les pistes combo selon le palier atteint (0 = aucune, 1 = piste 1, 2 = pistes 1+2, 3 = pistes 1+2+3)
	UFUNCTION(BlueprintCallable, Category = "Music")
	void SetComboPalier(int32 Palier, float FadeDuration = 0.25f);

	//handler appelé quand le joueur rate une note (coupe les combos et désaccorde l'arme temporairement)
	UFUNCTION(BlueprintCallable, Category = "Music")
	void HandleRateNote();

	//true si le joueur tape au bon moment (avec tolérance)
	UFUNCTION(BlueprintPure, Category = "Music Timing")
	bool IsOnBeat(float ToleranceSec = 0.12f) const;
	
	UFUNCTION(BlueprintPure, Category = "Music Timing")
	float GetBeatOffsetMs() const;

	//temps écoulé depuis le dernier beat en secondes (ajusté avec la latence audio)
	UFUNCTION(BlueprintPure, Category = "Music Timing")
	float GetTimeSinceLastBeat() const;

	//progression du beat en cours (0.0 au début du beat -> 1.0 à l'impact)
	UFUNCTION(BlueprintPure, Category = "Music Timing")
	float GetBeatProgress() const;

	UFUNCTION(BlueprintPure, Category = "Music Timing")
	float GetBeatDurationSeconds() const { return BeatDurationSeconds; }

	UFUNCTION(BlueprintPure, Category = "Music Timing")
	double GetLastBeatWorldTime() const { return LastBeatWorldTime; }

	UFUNCTION(BlueprintPure, Category = "Music")
	FName GetArmeActiveID() const { return ArmeActiveID; }

	UFUNCTION(BlueprintCallable, Category = "Music")
	void SetMusicVolume(float NewVolume);

	UFUNCTION(BlueprintPure, Category = "Music")
	float GetMusicVolume() const { return MusicVolume; }

	UFUNCTION(BlueprintCallable, Category = "Music")
	void SetMusicMuffled(bool bMuffled, float CutoffFreq = 300.0f);

	UFUNCTION(BlueprintCallable, Category = "Music")
	void SetMusicPitch(float NewPitch = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "Music")
	void SetTimeScale(float Scale = 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music Timing", meta = (ClampMin = "0.0", UIMin = "0.0", ClampMax = "0.5", UIMax = "0.5"))
	float AudioLatencyOffsetSec = 0.055f;

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	UAudioComponent* CreateAndQueuePiste(USoundBase* Sound, float InitialVolume, const FQuartzQuantizationBoundary& Boundary);

	UFUNCTION()
	void HandleMetronomeEvent(FName ClockName, EQuartzCommandQuantization QuantizationType, int32 NumBars, int32 Beat, float BeatFraction);

	UPROPERTY()
	TObjectPtr<UMusicDataAsset> PisteActu;

	UPROPERTY()
	TObjectPtr<UQuartzClockHandle> ClockHandle;

	UPROPERTY()
	TObjectPtr<UAudioComponent> BaseAudioComp;

	UPROPERTY()
	TArray<TObjectPtr<UAudioComponent>> ComboAudioComps;

	UPROPERTY()
	TMap<FName, TObjectPtr<UAudioComponent>> ArmeAudioComps;
	

	void AppliquerVolumeArmes(float FadeDuration);
	FName ArmeActiveID = NAME_None;
	bool bArmeAudible = false;
	float MusicVolume = 0.8f;
	bool bIsMuffled = false;

	FTimerHandle DetuneTimerHandle;
	FTimerHandle BeatLatencyTimerHandle;
	double LastBeatWorldTime = 0.0;
	float BeatDurationSeconds = 0.5f;

	bool TickWhilePaused(float DeltaTime);
	FTSTicker::FDelegateHandle PauseTickerHandle;
	bool bWasPausedLastTick = false;
	double NextPausedBeatRealTime = 0.0;
	float LastPausedLatencyOffset = 0.055f;
};