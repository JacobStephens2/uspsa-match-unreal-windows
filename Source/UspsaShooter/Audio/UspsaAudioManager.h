#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UspsaAudioManager.generated.h"

class USoundBase;
class USoundWaveProcedural;
class UAudioComponent;
class UWorld;

/** One-shot sound effects the match can fire. */
UENUM()
enum class EUspsaSfx : uint8
{
	Buzzer,
	PlayerShot,
	EnemyShot,
	SteelHit,
	PaperHit,
	ThreatDown,
	StageClear,
	ShooterDown
};

/**
 * Procedural audio for the match. Synthesizes all SFX and a looping background
 * track in code (no .wav assets required), but every sound has an optional
 * USoundBase override you can assign in the editor to use real audio instead.
 */
UCLASS()
class USPSASHOOTER_API UUspsaAudioManager : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(UWorld* InWorld);

	/** Fire a one-shot sound effect (2D). */
	void PlaySfx(EUspsaSfx Sfx);

	void StartMusic();
	void StopMusic();

	// --- Optional asset overrides; if set, used instead of the synthesized sound. ---
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> BuzzerSound;
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> PlayerShotSound;
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> EnemyShotSound;
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> SteelHitSound;
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> PaperHitSound;
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> ThreatDownSound;
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> StageClearSound;
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> ShooterDownSound;
	UPROPERTY(EditAnywhere, Category = "Audio|Overrides") TObjectPtr<USoundBase> MusicSound;

private:
	static const int32 SampleRate = 22050;

	UPROPERTY() TWeakObjectPtr<UWorld> WorldPtr;

	// Keep recently-played procedural waves alive so they aren't GC'd mid-playback.
	UPROPERTY() TArray<TObjectPtr<USoundWaveProcedural>> RecentWaves;

	UPROPERTY() TObjectPtr<UAudioComponent> MusicComp;
	UPROPERTY() TObjectPtr<USoundWaveProcedural> MusicWave;

	TArray<int16> MusicLoop;
	int32 MusicCursor = 0;

	USoundBase* OverrideFor(EUspsaSfx Sfx) const;
	USoundWaveProcedural* MakeWave(const TArray<int16>& Pcm, bool bLooping) const;
	void BuildSfx(EUspsaSfx Sfx, TArray<int16>& Out) const;
	void BuildMusicLoop();
	void OnMusicUnderflow(USoundWaveProcedural* Wave, int32 SamplesRequired);
};
