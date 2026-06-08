// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GaussianSplatSequenceAsset.generated.h"

class UGaussianSplatAsset;

USTRUCT(BlueprintType)
struct UESUPERSPLAT_API FGaussianSplatSequenceFrame
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|4DGS")
	TObjectPtr<UGaussianSplatAsset> Asset;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|4DGS")
	FString SourceFilePath;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|4DGS")
	float TimeSeconds = 0.0f;
};

UCLASS(BlueprintType, hidecategories = Object)
class UESUPERSPLAT_API UGaussianSplatSequenceAsset : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	int32 GetFrameCount() const { return Frames.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	float GetDuration() const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	UGaussianSplatAsset* GetFrameAsset(int32 FrameIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	int32 GetFrameIndexAtTime(float TimeSeconds, bool bLoop) const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	FBox GetBounds() const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	bool IsValidSequence() const { return Frames.Num() > 0; }

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|4DGS", meta = (ClampMin = "0.001"))
	float FrameRate = 24.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|4DGS")
	FString SourceManifestPath;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|4DGS")
	TArray<FGaussianSplatSequenceFrame> Frames;
};
