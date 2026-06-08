// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GaussianSplatComponent.h"
#include "GaussianSplatSequenceComponent.generated.h"

class UGaussianSplatSequenceAsset;

/**
 * Component for rendering 4D Gaussian Splat sequences.
 * Owns sequence playback and frame cache state so single-frame actors stay lightweight.
 */
UCLASS(ClassGroup = (Rendering), meta = (BlueprintSpawnableComponent), hidecategories = (Collision, Physics, Navigation))
class UESUPERSPLAT_API UGaussianSplatSequenceComponent : public UGaussianSplatComponent
{
	GENERATED_BODY()

public:
	UGaussianSplatSequenceComponent(const FObjectInitializer& ObjectInitializer);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	virtual void OnRegister() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	void SetSplatSequence(UGaussianSplatSequenceAsset* NewSequence);

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	UGaussianSplatSequenceAsset* GetSplatSequence() const { return SplatSequence; }

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Playback")
	void Play();

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Playback")
	void Pause();

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Playback")
	void Stop();

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Playback")
	void SetCurrentFrameIndex(int32 NewFrameIndex);

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Playback")
	void SeekToTime(float TimeSeconds);

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Playback")
	float GetPlaybackTime() const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Playback")
	float GetSequenceDuration() const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Playback")
	int32 GetSequenceFrameCount() const;

public:
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Gaussian Splatting|4DGS")
	TObjectPtr<UGaussianSplatSequenceAsset> SplatSequence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Interp, Category = "Gaussian Splatting|Playback", meta = (ClampMin = "0"))
	int32 CurrentFrameIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Playback")
	bool bAutoPlay = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Playback")
	bool bLoopPlayback = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Playback", meta = (ClampMin = "0.001"))
	float PlaybackFrameRate = 24.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Playback", meta = (ClampMin = "0", ClampMax = "16"))
	int32 FrameCacheRadius = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|Playback")
	bool bIsPlaying = false;

private:
	void ApplySequenceFrame();
	void CacheNearbyFrames() const;

	float PlaybackTimeAccumulator = 0.0f;
	int32 LastAppliedFrameIndex = INDEX_NONE;
};
