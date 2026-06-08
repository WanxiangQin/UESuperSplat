// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatSequenceComponent.h"
#include "GaussianSplatAsset.h"
#include "GaussianSplatSequenceAsset.h"

UGaussianSplatSequenceComponent::UGaussianSplatSequenceComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

#if WITH_EDITOR
void UGaussianSplatSequenceComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UGaussianSplatSequenceComponent, SplatSequence))
	{
		if (SplatSequence)
		{
			PlaybackFrameRate = SplatSequence->FrameRate;
		}
		ApplySequenceFrame();
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UGaussianSplatSequenceComponent, CurrentFrameIndex))
	{
		ApplySequenceFrame();
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

void UGaussianSplatSequenceComponent::OnRegister()
{
	Super::OnRegister();

	if (SplatSequence)
	{
		ApplySequenceFrame();
	}

	bIsPlaying = bAutoPlay && SplatSequence && SplatSequence->IsValidSequence();
}

void UGaussianSplatSequenceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (SplatSequence && SplatSequence->IsValidSequence())
	{
		if (bIsPlaying)
		{
			const float EffectiveFrameRate = PlaybackFrameRate > 0.0f ? PlaybackFrameRate : SplatSequence->FrameRate;
			PlaybackTimeAccumulator += DeltaTime;
			const int32 NewFrame = SplatSequence->GetFrameIndexAtTime(PlaybackTimeAccumulator * EffectiveFrameRate / SplatSequence->FrameRate, bLoopPlayback);
			if (NewFrame != INDEX_NONE && NewFrame != CurrentFrameIndex)
			{
				SetCurrentFrameIndex(NewFrame);
			}
		}
		else if (CurrentFrameIndex != LastAppliedFrameIndex)
		{
			ApplySequenceFrame();
		}
	}
}

void UGaussianSplatSequenceComponent::SetSplatSequence(UGaussianSplatSequenceAsset* NewSequence)
{
	if (SplatSequence != NewSequence)
	{
		SplatSequence = NewSequence;
		CurrentFrameIndex = 0;
		PlaybackTimeAccumulator = 0.0f;
		LastAppliedFrameIndex = INDEX_NONE;

		if (SplatSequence)
		{
			PlaybackFrameRate = SplatSequence->FrameRate;
		}

		ApplySequenceFrame();
	}
}

void UGaussianSplatSequenceComponent::Play()
{
	if (SplatSequence && SplatSequence->IsValidSequence())
	{
		bIsPlaying = true;
	}
}

void UGaussianSplatSequenceComponent::Pause()
{
	bIsPlaying = false;
}

void UGaussianSplatSequenceComponent::Stop()
{
	bIsPlaying = false;
	SeekToTime(0.0f);
}

void UGaussianSplatSequenceComponent::SetCurrentFrameIndex(int32 NewFrameIndex)
{
	if (!SplatSequence || !SplatSequence->IsValidSequence())
	{
		CurrentFrameIndex = 0;
		return;
	}

	const int32 ClampedFrame = FMath::Clamp(NewFrameIndex, 0, SplatSequence->GetFrameCount() - 1);
	if (CurrentFrameIndex != ClampedFrame || LastAppliedFrameIndex != ClampedFrame)
	{
		CurrentFrameIndex = ClampedFrame;
		PlaybackTimeAccumulator = GetPlaybackTime();
		ApplySequenceFrame();
	}
}

void UGaussianSplatSequenceComponent::SeekToTime(float TimeSeconds)
{
	PlaybackTimeAccumulator = FMath::Max(0.0f, TimeSeconds);
	if (SplatSequence)
	{
		const int32 NewFrame = SplatSequence->GetFrameIndexAtTime(PlaybackTimeAccumulator, bLoopPlayback);
		if (NewFrame != INDEX_NONE)
		{
			SetCurrentFrameIndex(NewFrame);
		}
	}
}

float UGaussianSplatSequenceComponent::GetPlaybackTime() const
{
	const float EffectiveFrameRate = PlaybackFrameRate > 0.0f ? PlaybackFrameRate : 24.0f;
	return CurrentFrameIndex / EffectiveFrameRate;
}

float UGaussianSplatSequenceComponent::GetSequenceDuration() const
{
	if (!SplatSequence)
	{
		return 0.0f;
	}

	const float EffectiveFrameRate = PlaybackFrameRate > 0.0f ? PlaybackFrameRate : SplatSequence->FrameRate;
	return EffectiveFrameRate > 0.0f ? SplatSequence->GetFrameCount() / EffectiveFrameRate : 0.0f;
}

int32 UGaussianSplatSequenceComponent::GetSequenceFrameCount() const
{
	return SplatSequence ? SplatSequence->GetFrameCount() : 0;
}

void UGaussianSplatSequenceComponent::ApplySequenceFrame()
{
	if (!SplatSequence || !SplatSequence->IsValidSequence())
	{
		LastAppliedFrameIndex = INDEX_NONE;
		return;
	}

	const int32 ClampedFrame = FMath::Clamp(CurrentFrameIndex, 0, SplatSequence->GetFrameCount() - 1);
	CurrentFrameIndex = ClampedFrame;
	LastAppliedFrameIndex = ClampedFrame;

	SetSplatAsset(SplatSequence->GetFrameAsset(ClampedFrame));
	CacheNearbyFrames();
}

void UGaussianSplatSequenceComponent::CacheNearbyFrames() const
{
	if (!SplatSequence || FrameCacheRadius <= 0)
	{
		return;
	}

	const int32 FrameCount = SplatSequence->GetFrameCount();
	for (int32 Offset = -FrameCacheRadius; Offset <= FrameCacheRadius; ++Offset)
	{
		const int32 FrameIndex = CurrentFrameIndex + Offset;
		if (FrameIndex >= 0 && FrameIndex < FrameCount)
		{
			if (UGaussianSplatAsset* FrameAsset = SplatSequence->GetFrameAsset(FrameIndex))
			{
				FrameAsset->GetOrCreateRenderData();
			}
		}
	}
}
