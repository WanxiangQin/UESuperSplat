// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatSequenceAsset.h"
#include "GaussianSplatAsset.h"

float UGaussianSplatSequenceAsset::GetDuration() const
{
	return FrameRate > 0.0f ? Frames.Num() / FrameRate : 0.0f;
}

UGaussianSplatAsset* UGaussianSplatSequenceAsset::GetFrameAsset(int32 FrameIndex) const
{
	return Frames.IsValidIndex(FrameIndex) ? Frames[FrameIndex].Asset.Get() : nullptr;
}

int32 UGaussianSplatSequenceAsset::GetFrameIndexAtTime(float TimeSeconds, bool bLoop) const
{
	const int32 FrameCount = Frames.Num();
	if (FrameCount <= 0 || FrameRate <= 0.0f)
	{
		return INDEX_NONE;
	}

	float FrameFloat = TimeSeconds * FrameRate;
	if (bLoop)
	{
		FrameFloat = FMath::Fmod(FrameFloat, static_cast<float>(FrameCount));
		if (FrameFloat < 0.0f)
		{
			FrameFloat += FrameCount;
		}
	}

	return FMath::Clamp(FMath::FloorToInt(FrameFloat), 0, FrameCount - 1);
}

FBox UGaussianSplatSequenceAsset::GetBounds() const
{
	FBox Bounds(ForceInit);
	for (const FGaussianSplatSequenceFrame& Frame : Frames)
	{
		if (Frame.Asset && Frame.Asset->IsValid())
		{
			Bounds += Frame.Asset->GetBounds();
		}
	}
	return Bounds.IsValid ? Bounds : FBox(EForceInit::ForceInitToZero);
}
