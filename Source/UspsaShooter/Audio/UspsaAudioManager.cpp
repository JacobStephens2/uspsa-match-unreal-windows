#include "Audio/UspsaAudioManager.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

namespace
{
	const float kTwoPi = 6.28318530718f;

	void EnsureLen(TArray<int16>& Buf, int32 Len)
	{
		if (Buf.Num() < Len)
		{
			Buf.SetNumZeroed(Len);
		}
	}

	void MixSample(TArray<int16>& Buf, int32 Idx, float Val)
	{
		if (Idx < 0)
		{
			return;
		}
		EnsureLen(Buf, Idx + 1);
		const int32 Acc = (int32)Buf[Idx] + (int32)(FMath::Clamp(Val, -1.f, 1.f) * 32767.f);
		Buf[Idx] = (int16)FMath::Clamp(Acc, -32768, 32767);
	}

	// waveform: 0 = sine, 1 = square, 2 = saw
	float Osc(float Phase, int32 Waveform)
	{
		switch (Waveform)
		{
		case 1: return (FMath::Frac(Phase) < 0.5f) ? 1.f : -1.f;
		case 2: return 2.f * (Phase - FMath::FloorToFloat(Phase + 0.5f));
		default: return FMath::Sin(kTwoPi * Phase);
		}
	}

	void MixTone(TArray<int16>& Buf, int32 SR, float StartSec, float Freq, float Seconds,
		float Vol, int32 Waveform, float Decay)
	{
		const int32 Start = (int32)(StartSec * SR);
		const int32 N = FMath::Max(1, (int32)(Seconds * SR));
		for (int32 i = 0; i < N; ++i)
		{
			const float t = (float)i / SR;
			const float Env = FMath::Min(1.f, t / 0.005f) * FMath::Exp(-Decay * t);
			MixSample(Buf, Start + i, Vol * Env * Osc(Freq * t, Waveform));
		}
	}

	void MixNoise(TArray<int16>& Buf, int32 SR, float StartSec, float Seconds,
		float Vol, float Decay, float Lowpass)
	{
		const int32 Start = (int32)(StartSec * SR);
		const int32 N = FMath::Max(1, (int32)(Seconds * SR));
		float Prev = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = (float)i / SR;
			const float X = FMath::FRandRange(-1.f, 1.f);
			Prev = Lowpass * Prev + (1.f - Lowpass) * X;
			MixSample(Buf, Start + i, Vol * FMath::Exp(-Decay * t) * Prev);
		}
	}
}

void UUspsaAudioManager::Initialize(UWorld* InWorld)
{
	WorldPtr = InWorld;
}

USoundBase* UUspsaAudioManager::OverrideFor(EUspsaSfx Sfx) const
{
	switch (Sfx)
	{
	case EUspsaSfx::Buzzer:      return BuzzerSound;
	case EUspsaSfx::PlayerShot:  return PlayerShotSound;
	case EUspsaSfx::EnemyShot:   return EnemyShotSound;
	case EUspsaSfx::SteelHit:    return SteelHitSound;
	case EUspsaSfx::PaperHit:    return PaperHitSound;
	case EUspsaSfx::ThreatDown:  return ThreatDownSound;
	case EUspsaSfx::StageClear:  return StageClearSound;
	case EUspsaSfx::ShooterDown: return ShooterDownSound;
	default:                     return nullptr;
	}
}

void UUspsaAudioManager::BuildSfx(EUspsaSfx Sfx, TArray<int16>& Out) const
{
	const int32 SR = SampleRate;
	Out.Reset();
	switch (Sfx)
	{
	case EUspsaSfx::Buzzer:
		// Classic range-timer buzzer: a held square tone with a fifth on top.
		MixTone(Out, SR, 0.f, 880.f, 0.45f, 0.55f, 1, 1.5f);
		MixTone(Out, SR, 0.f, 1320.f, 0.45f, 0.20f, 1, 1.5f);
		break;
	case EUspsaSfx::PlayerShot:
		MixNoise(Out, SR, 0.f, 0.14f, 0.95f, 38.f, 0.20f);
		MixTone(Out, SR, 0.f, 140.f, 0.10f, 0.55f, 0, 30.f);
		break;
	case EUspsaSfx::EnemyShot:
		MixNoise(Out, SR, 0.f, 0.12f, 0.65f, 42.f, 0.28f);
		MixTone(Out, SR, 0.f, 95.f, 0.09f, 0.45f, 0, 32.f);
		break;
	case EUspsaSfx::SteelHit:
		MixTone(Out, SR, 0.f, 1500.f, 0.28f, 0.55f, 0, 12.f);
		MixTone(Out, SR, 0.f, 2300.f, 0.28f, 0.25f, 0, 16.f);
		break;
	case EUspsaSfx::PaperHit:
		MixNoise(Out, SR, 0.f, 0.05f, 0.35f, 60.f, 0.10f);
		MixTone(Out, SR, 0.f, 300.f, 0.04f, 0.25f, 0, 40.f);
		break;
	case EUspsaSfx::ThreatDown:
		MixTone(Out, SR, 0.00f, 330.f, 0.12f, 0.5f, 2, 10.f);
		MixTone(Out, SR, 0.10f, 220.f, 0.18f, 0.5f, 2, 8.f);
		break;
	case EUspsaSfx::StageClear:
		MixTone(Out, SR, 0.00f, 523.25f, 0.18f, 0.45f, 2, 6.f);
		MixTone(Out, SR, 0.12f, 659.25f, 0.18f, 0.45f, 2, 6.f);
		MixTone(Out, SR, 0.24f, 783.99f, 0.18f, 0.45f, 2, 6.f);
		MixTone(Out, SR, 0.36f, 1046.5f, 0.32f, 0.50f, 2, 4.f);
		break;
	case EUspsaSfx::ShooterDown:
		MixTone(Out, SR, 0.00f, 440.f, 0.22f, 0.5f, 0, 4.f);
		MixTone(Out, SR, 0.18f, 349.23f, 0.22f, 0.5f, 0, 4.f);
		MixTone(Out, SR, 0.36f, 261.63f, 0.45f, 0.5f, 0, 3.f);
		break;
	default:
		break;
	}
}

USoundWaveProcedural* UUspsaAudioManager::MakeWave(const TArray<int16>& Pcm, bool bLooping) const
{
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>();
	Wave->SetSampleRate(SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = bLooping ? INDEFINITELY_LOOPING_DURATION : ((float)Pcm.Num() / SampleRate);
	Wave->SoundGroup = bLooping ? SOUNDGROUP_Music : SOUNDGROUP_Default;
	Wave->bLooping = bLooping;
	if (Pcm.Num() > 0)
	{
		Wave->QueueAudio((const uint8*)Pcm.GetData(), Pcm.Num() * sizeof(int16));
	}
	return Wave;
}

void UUspsaAudioManager::PlaySfx(EUspsaSfx Sfx)
{
	UWorld* W = WorldPtr.Get();
	if (!W)
	{
		return;
	}

	if (USoundBase* Ov = OverrideFor(Sfx))
	{
		UGameplayStatics::PlaySound2D(W, Ov);
		return;
	}

	TArray<int16> Pcm;
	BuildSfx(Sfx, Pcm);
	USoundWaveProcedural* Wave = MakeWave(Pcm, false);
	if (!Wave)
	{
		return;
	}

	// Retain a rolling set so the GC doesn't collect a wave while it's playing.
	RecentWaves.Add(Wave);
	if (RecentWaves.Num() > 32)
	{
		RecentWaves.RemoveAt(0);
	}

	UGameplayStatics::PlaySound2D(W, Wave);
}

void UUspsaAudioManager::BuildMusicLoop()
{
	const int32 SR = SampleRate;
	const float LoopSec = 4.0f;            // 8 beats @ 120 BPM
	const int32 LoopLen = (int32)(LoopSec * SR);
	MusicLoop.SetNumZeroed(LoopLen);

	// Wrap-around mix so note tails loop seamlessly.
	auto Mix = [&](float StartSec, float Freq, float Seconds, float Vol, int32 Waveform, float Decay)
	{
		const int32 Start = (int32)(StartSec * SR);
		const int32 N = FMath::Max(1, (int32)(Seconds * SR));
		for (int32 i = 0; i < N; ++i)
		{
			const float t = (float)i / SR;
			const float Env = FMath::Min(1.f, t / 0.005f) * FMath::Exp(-Decay * t);
			const int32 Idx = (Start + i) % LoopLen;
			const int32 Acc = (int32)MusicLoop[Idx] + (int32)(FMath::Clamp(Vol * Env * Osc(Freq * t, Waveform), -1.f, 1.f) * 32767.f);
			MusicLoop[Idx] = (int16)FMath::Clamp(Acc, -32768, 32767);
		}
	};

	// Am - F - C - G, one bar (1.0s = 2 beats) each. Minor key, a touch western.
	const float Roots[4] = { 110.00f, 87.31f, 130.81f, 98.00f };
	const float Triads[4][3] = {
		{ 220.00f, 261.63f, 329.63f },  // Am
		{ 174.61f, 220.00f, 261.63f },  // F
		{ 261.63f, 329.63f, 392.00f },  // C
		{ 196.00f, 246.94f, 293.66f }   // G
	};

	for (int32 c = 0; c < 4; ++c)
	{
		const float Base = c * 1.0f;
		// Plucked bass on each beat.
		Mix(Base + 0.0f, Roots[c], 0.45f, 0.50f, 2, 2.5f);
		Mix(Base + 0.5f, Roots[c], 0.45f, 0.45f, 2, 2.5f);
		// Triad arpeggio in eighth notes.
		for (int32 k = 0; k < 4; ++k)
		{
			Mix(Base + k * 0.25f, Triads[c][k % 3], 0.22f, 0.22f, 2, 5.0f);
		}
	}
}

void UUspsaAudioManager::OnMusicUnderflow(USoundWaveProcedural* Wave, int32 SamplesRequired)
{
	if (!Wave || SamplesRequired <= 0)
	{
		return;
	}
	if (MusicLoop.Num() == 0)
	{
		BuildMusicLoop();
	}
	if (MusicLoop.Num() == 0)
	{
		return;
	}

	TArray<int16> Chunk;
	Chunk.SetNumUninitialized(SamplesRequired);
	for (int32 i = 0; i < SamplesRequired; ++i)
	{
		Chunk[i] = MusicLoop[MusicCursor];
		MusicCursor = (MusicCursor + 1) % MusicLoop.Num();
	}
	Wave->QueueAudio((const uint8*)Chunk.GetData(), SamplesRequired * sizeof(int16));
}

void UUspsaAudioManager::StartMusic()
{
	UWorld* W = WorldPtr.Get();
	if (!W)
	{
		return;
	}
	if (MusicComp && MusicComp->IsPlaying())
	{
		return;
	}

	USoundBase* Src = MusicSound;
	if (!Src)
	{
		if (MusicLoop.Num() == 0)
		{
			BuildMusicLoop();
		}
		MusicCursor = 0;
		MusicWave = NewObject<USoundWaveProcedural>();
		MusicWave->SetSampleRate(SampleRate);
		MusicWave->NumChannels = 1;
		MusicWave->Duration = INDEFINITELY_LOOPING_DURATION;
		MusicWave->SoundGroup = SOUNDGROUP_Music;
		MusicWave->bLooping = true;
		MusicWave->OnSoundWaveProceduralUnderflow =
			FOnSoundWaveProceduralUnderflow::CreateUObject(this, &UUspsaAudioManager::OnMusicUnderflow);
		OnMusicUnderflow(MusicWave, SampleRate); // prime ~1s of audio
		Src = MusicWave;
	}

	MusicComp = UGameplayStatics::SpawnSound2D(W, Src, 0.55f, 1.f, 0.f, nullptr, false, false);
}

void UUspsaAudioManager::StopMusic()
{
	if (MusicComp)
	{
		MusicComp->Stop();
		MusicComp = nullptr;
	}
}
