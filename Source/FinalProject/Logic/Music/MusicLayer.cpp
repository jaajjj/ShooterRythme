#include "MusicLayer.h"
#include "MusicDataAsset.h"
#include "Quartz/QuartzSubsystem.h"
#include "Quartz/AudioMixerClockHandle.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "../Settings/RhythmSettings.h"

namespace
{
	constexpr float SilentVolume = 0.0001f;
}

void UMusicLayer::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (const URhythmSettings* Settings = GetDefault<URhythmSettings>())
	{
		AudioLatencyOffsetSec = FMath::Clamp(Settings->AudioLatencyOffsetSec, 0.0f, 0.5f);
		MusicVolume = FMath::Clamp(Settings->MusicVolume, 0.0f, 1.0f);
	}

	PauseTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UMusicLayer::TickWhilePaused));
}

void UMusicLayer::Deinitialize()
{
	if (PauseTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(PauseTickerHandle);
		PauseTickerHandle.Reset();
	}
	StopTrack();
	Super::Deinitialize();
}

void UMusicLayer::StartTrack(UMusicDataAsset* TrackData)
{
	if (!TrackData || !GetWorld())
	{
		return;
	}

	StopTrack();
	PisteActu = TrackData;
	BeatDurationSeconds = 60.0f / FMath::Max(TrackData->BPM, 1.0f);

	UQuartzSubsystem* Quartz = UQuartzSubsystem::Get(GetWorld());
	if (!Quartz)
	{
		return;
	}

	//crée l'horloge Quartz avec la signature rythmique donnée "BeatsPerBar"
	FQuartzClockSettings ClockSettings;
	ClockSettings.TimeSignature.NumBeats = TrackData->BeatsPerBar;
	ClockSettings.TimeSignature.BeatType = EQuartzTimeSignatureQuantization::QuarterNote;

	ClockHandle = Quartz->CreateNewClock(this, FName("MainMusicClock"), ClockSettings, true);
	if (!ClockHandle)
	{
		return;
	}

	//pointeur brut requis par les signatures UQuartzClockHandle*&
	UQuartzClockHandle* RawClockHandle = ClockHandle.Get();

	//définit la synchro au démarrage sur le prochain beat
	FQuartzQuantizationBoundary ImmediateBoundary;
	ImmediateBoundary.Quantization = EQuartzCommandQuantization::Beat;
	ImmediateBoundary.Multiplier = 1.0f;
	ImmediateBoundary.CountingReferencePoint = EQuarztQuantizationReference::BarRelative;

	FOnQuartzCommandEventBP DummyCommandDelegate;
	ClockHandle->SetBeatsPerMinute(this, ImmediateBoundary, DummyCommandDelegate, RawClockHandle, TrackData->BPM);

	//abonne l'événement à chaque beat
	FOnQuartzMetronomeEventBP MetronomeDelegate;
	MetronomeDelegate.BindUFunction(this, FName("HandleMetronomeEvent"));
	ClockHandle->SubscribeToQuantizationEvent(this, EQuartzCommandQuantization::Beat, MetronomeDelegate, RawClockHandle);

	//lance toutes les pistes en même temps sur le même tick
	BaseAudioComp = CreateAndQueuePiste(TrackData->BasePiste, 1.0f, ImmediateBoundary);

	//pistes combo (toutes muettes au départ mais actives sur l'horloge à SilentVolume)
	for (TObjectPtr<USoundBase> ComboSound : TrackData->ComboPistes)
	{
		if (UAudioComponent* ComboComp = CreateAndQueuePiste(ComboSound, SilentVolume, ImmediateBoundary))
		{
			ComboAudioComps.Add(ComboComp);
		}
	}

	//pistes armes
	for (const TPair<FName, TObjectPtr<USoundBase>>& Pair : TrackData->ArmePiste)
	{
		if (UAudioComponent* ArmeComp = CreateAndQueuePiste(Pair.Value, SilentVolume, ImmediateBoundary))
		{
			ArmeAudioComps.Add(Pair.Key, ArmeComp);
		}
	}

	ClockHandle->StartClock(this, RawClockHandle);
	LastBeatWorldTime = GetWorld()->GetTimeSeconds();
}

void UMusicLayer::StopTrack()
{
	//nettoie le timer de fausse note et de synchro de beat
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(DetuneTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(BeatLatencyTimerHandle);
	}

	//coupe la piste principale
	if (BaseAudioComp)
	{
		BaseAudioComp->Stop();
		BaseAudioComp = nullptr;
	}

	//coupe toutes les pistes combo
	for (TObjectPtr<UAudioComponent>& ComboComp : ComboAudioComps)
	{
		if (ComboComp)
		{
			ComboComp->Stop();
		}
	}
	ComboAudioComps.Empty();

	//coupe toutes les pistes d'armes
	for (TPair<FName, TObjectPtr<UAudioComponent>>& Pair : ArmeAudioComps)
	{
		if (Pair.Value)
		{
			Pair.Value->Stop();
		}
	}
	ArmeAudioComps.Empty();

	//arrête l'horloge Quartz
	if (ClockHandle)
	{
		UQuartzClockHandle* RawClockHandle = ClockHandle.Get();
		ClockHandle->StopClock(this, true, RawClockHandle);
		ClockHandle = nullptr;
	}

	PisteActu = nullptr;
	bIsMuffled = false;
	bWasPausedLastTick = false;
}

void UMusicLayer::FadeOutTrack(float FadeDuration)
{
	const float ClampedDuration = FMath::Max(FadeDuration, 0.01f);

	if (BaseAudioComp)
	{
		BaseAudioComp->FadeOut(ClampedDuration, 0.0f);
	}

	for (TObjectPtr<UAudioComponent>& ComboComp : ComboAudioComps)
	{
		if (ComboComp)
		{
			ComboComp->FadeOut(ClampedDuration, 0.0f);
		}
	}

	for (TPair<FName, TObjectPtr<UAudioComponent>>& Pair : ArmeAudioComps)
	{
		if (Pair.Value)
		{
			Pair.Value->FadeOut(ClampedDuration, 0.0f);
		}
	}
}

UAudioComponent* UMusicLayer::CreateAndQueuePiste(USoundBase* Sound, float InitialVolume, const FQuartzQuantizationBoundary& Boundary)
{
	if (!Sound || !ClockHandle)
	{
		return nullptr;
	}

	//ajoute la piste audio et la cale sur l'horloge Quartz
	UAudioComponent* AudioComp = UGameplayStatics::CreateSound2D(this, Sound, 1.0f, 1.0f, 0.0f, nullptr, false, false);
	if (AudioComp)
	{
		AudioComp->bAutoDestroy = false;
		AudioComp->SetVolumeMultiplier(MusicVolume);
		UQuartzClockHandle* RawClockHandle = ClockHandle.Get();
		FQuartzQuantizationBoundary NonConstBoundary = Boundary;
		FOnQuartzCommandEventBP EmptyDelegate;
		AudioComp->PlayQuantized(this, RawClockHandle, NonConstBoundary, EmptyDelegate, 0.0f, 0.0f, InitialVolume);
	}
	return AudioComp;
}

void UMusicLayer::SetMusicVolume(float NewVolume)
{
	MusicVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	const float EffectiveVolume = MusicVolume * (bIsMuffled ? 0.5f : 1.0f);

	if (BaseAudioComp)
	{
		BaseAudioComp->SetVolumeMultiplier(EffectiveVolume);
	}

	for (TObjectPtr<UAudioComponent>& ComboComp : ComboAudioComps)
	{
		if (ComboComp)
		{
			ComboComp->SetVolumeMultiplier(EffectiveVolume);
		}
	}

	for (TPair<FName, TObjectPtr<UAudioComponent>>& Pair : ArmeAudioComps)
	{
		if (Pair.Value)
		{
			Pair.Value->SetVolumeMultiplier(EffectiveVolume);
		}
	}
}

void UMusicLayer::SetMusicMuffled(bool bMuffled, float CutoffFreq)
{
	bIsMuffled = bMuffled;

	if (bMuffled && GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(DetuneTimerHandle);
	}

	const float EffectiveVolume = MusicVolume * (bMuffled ? 0.5f : 1.0f);
	auto ApplyMuffle = [bMuffled, CutoffFreq, EffectiveVolume](UAudioComponent* Comp)
	{
		if (!Comp)
		{
			return;
		}
		Comp->SetLowPassFilterEnabled(bMuffled);
		if (bMuffled)
		{
			Comp->SetLowPassFilterFrequency(CutoffFreq);
		}
		Comp->SetVolumeMultiplier(EffectiveVolume);
	};

	ApplyMuffle(BaseAudioComp);
	for (TObjectPtr<UAudioComponent>& ComboComp : ComboAudioComps)
	{
		ApplyMuffle(ComboComp);
	}
	for (TPair<FName, TObjectPtr<UAudioComponent>>& Pair : ArmeAudioComps)
	{
		ApplyMuffle(Pair.Value);
	}
}

void UMusicLayer::SetMusicPitch(float NewPitch)
{
	const float ClampedPitch = FMath::Clamp(NewPitch, 0.1f, 2.0f);

	if (BaseAudioComp)
	{
		BaseAudioComp->SetPitchMultiplier(ClampedPitch);
	}

	for (TObjectPtr<UAudioComponent>& ComboComp : ComboAudioComps)
	{
		if (ComboComp)
		{
			ComboComp->SetPitchMultiplier(ClampedPitch);
		}
	}

	for (TPair<FName, TObjectPtr<UAudioComponent>>& Pair : ArmeAudioComps)
	{
		if (Pair.Value)
		{
			Pair.Value->SetPitchMultiplier(ClampedPitch);
		}
	}
}

void UMusicLayer::SetTimeScale(float Scale)
{
	if (!PisteActu || !ClockHandle)
	{
		return;
	}

	const float ClampedScale = FMath::Clamp(Scale, 0.1f, 2.0f);
	const float NewBPM = FMath::Max(PisteActu->BPM * ClampedScale, 1.0f);
	BeatDurationSeconds = 60.0f / NewBPM;
	SetMusicPitch(ClampedScale);

	FQuartzQuantizationBoundary Immediate;
	Immediate.Quantization = EQuartzCommandQuantization::None;
	FOnQuartzCommandEventBP EmptyDelegate;
	UQuartzClockHandle* RawClockHandle = ClockHandle.Get();
	ClockHandle->SetBeatsPerMinute(this, Immediate, EmptyDelegate, RawClockHandle, NewBPM);
}

void UMusicLayer::SetActivePisteArme(FName WeaponID, float FadeDuration)
{
	ArmeActiveID = WeaponID;
	AppliquerVolumeArmes(FadeDuration);
	OnArmePisteChanged.Broadcast(WeaponID);
}

void UMusicLayer::SetArmeAudible(bool bAudible, float FadeDuration)
{
	if (bArmeAudible != bAudible)
	{
		bArmeAudible = bAudible;
		AppliquerVolumeArmes(FadeDuration);
	}
}

void UMusicLayer::AppliquerVolumeArmes(float FadeDuration)
{
	//si bArmeAudible est vrai (combo >= 5), l'instrument sélectionné joue à 1.0f, sinon tout est muet
	for (TPair<FName, TObjectPtr<UAudioComponent>>& Pair : ArmeAudioComps)
	{
		if (Pair.Value)
		{
			if (!Pair.Value->IsActive() || !Pair.Value->IsPlaying())
			{
				Pair.Value->Play();
			}
			const float TargetVolume = (bArmeAudible && Pair.Key == ArmeActiveID) ? 1.0f : SilentVolume;
			Pair.Value->AdjustVolume(FadeDuration, TargetVolume);
		}
	}
}

void UMusicLayer::SetComboPalier(int32 Palier, float FadeDuration)
{
	//seul le palier correspondant joue, les autres se mutent
	for (int32 i = 0; i < ComboAudioComps.Num(); ++i)
	{
		if (ComboAudioComps[i])
		{
			if (!ComboAudioComps[i]->IsActive() || !ComboAudioComps[i]->IsPlaying())
			{
				ComboAudioComps[i]->Play();
			}
			const float TargetVolume = (Palier > 0 && i == (Palier - 1)) ? 1.0f : SilentVolume;
			ComboAudioComps[i]->AdjustVolume(FadeDuration, TargetVolume);
		}
	}
}

void UMusicLayer::HandleRateNote()
{
	SetComboPalier(0, 0.1f);
	SetArmeAudible(false, 0.1f);
	if (PisteActu && PisteActu->FailSound)
	{
		UGameplayStatics::PlaySound2D(this, PisteActu->FailSound, 1.0f);
	}
	if (BaseAudioComp)
	{
		BaseAudioComp->SetLowPassFilterEnabled(true);
		BaseAudioComp->SetLowPassFilterFrequency(250.0f);
	}
	
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(DetuneTimerHandle);
		GetWorld()->GetTimerManager().SetTimer(DetuneTimerHandle, [this]()
		{
			if (BaseAudioComp)
			{
				BaseAudioComp->SetLowPassFilterEnabled(false);
			}
		}, 0.8f, false);
	}
}

bool UMusicLayer::IsOnBeat(float ToleranceSec) const
{
	if (!GetWorld() || !ClockHandle)
	{
		return false;
	}

	//delegue à GetBeatOffsetMs pour check le timing
	return FMath::Abs(GetBeatOffsetMs()) <= (ToleranceSec * 1000.0f);
}

void UMusicLayer::HandleMetronomeEvent(FName ClockName, EQuartzCommandQuantization QuantizationType, int32 NumBars, int32 Beat, float BeatFraction)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DecalageAudio = FMath::Clamp(AudioLatencyOffsetSec, 0.0f, 0.5f);
	if (DecalageAudio > 0.001f)
	{
		//délègue à la fin du décalage audio pour aligner l'instant exact où l'oreille entend le son
		World->GetTimerManager().SetTimer(
			BeatLatencyTimerHandle,
			FTimerDelegate::CreateWeakLambda(this, [this, NumBars, Beat, World]()
			{
				if (World)
				{
					LastBeatWorldTime = World->GetTimeSeconds();
				}
				OnBeat.Broadcast(NumBars, Beat);
			}),
			DecalageAudio,
			false
		);
	}
	else
	{
		LastBeatWorldTime = World->GetTimeSeconds();
		OnBeat.Broadcast(NumBars, Beat);
	}
}

float UMusicLayer::GetTimeSinceLastBeat() const
{
	if (!GetWorld() || !ClockHandle)
	{
		return 0.0f;
	}

	const double CurrentTime = GetWorld()->GetTimeSeconds();
	const double TimeSinceLast = CurrentTime - LastBeatWorldTime;
	return FMath::Max(0.0f, static_cast<float>(TimeSinceLast));
}

float UMusicLayer::GetBeatProgress() const
{
	if (BeatDurationSeconds <= 0.0001f)
	{
		return 0.0f;
	}

	const float TimeSinceLast = GetTimeSinceLastBeat();
	return FMath::Clamp(TimeSinceLast / BeatDurationSeconds, 0.0f, 1.0f);
}

float UMusicLayer::GetBeatOffsetMs() const
{
	if (!GetWorld() || !ClockHandle)
	{
		return 0.0f;
	}

	const float TimeSinceLastBeat = GetTimeSinceLastBeat();
	const float TimeToNextBeat = BeatDurationSeconds - TimeSinceLastBeat;

	if (TimeSinceLastBeat <= TimeToNextBeat)
	{
		return TimeSinceLastBeat * 1000.0f;
	}
	return -TimeToNextBeat * 1000.0f;
}

bool UMusicLayer::TickWhilePaused(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || !ClockHandle || !World->IsPaused() || BeatDurationSeconds <= 0.0001f)
	{
		bWasPausedLastTick = false;
		return true;
	}

	const double Now = FPlatformTime::Seconds();
	if (!bWasPausedLastTick)
	{
		bWasPausedLastTick = true;
		const double ElapsedSinceBeat = GetTimeSinceLastBeat();
		const double Remaining = FMath::Max(0.0, static_cast<double>(BeatDurationSeconds) - ElapsedSinceBeat);
		NextPausedBeatRealTime = Now + Remaining;
		LastPausedLatencyOffset = AudioLatencyOffsetSec;
	}

	//décale le prochain beat si la latence change pendant la pause
	if (!FMath::IsNearlyEqual(AudioLatencyOffsetSec, LastPausedLatencyOffset))
	{
		NextPausedBeatRealTime += static_cast<double>(AudioLatencyOffsetSec - LastPausedLatencyOffset);
		LastPausedLatencyOffset = AudioLatencyOffsetSec;
	}

	if (Now >= NextPausedBeatRealTime)
	{
		while (NextPausedBeatRealTime <= Now)
		{
			NextPausedBeatRealTime += static_cast<double>(BeatDurationSeconds);
		}
		OnBeat.Broadcast(0, 0);
	}

	return true;
}
