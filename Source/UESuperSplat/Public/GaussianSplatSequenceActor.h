// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GaussianSplatActor.h"
#include "GaussianSplatSequenceActor.generated.h"

class UGaussianSplatSequenceAsset;
class UGaussianSplatSequenceComponent;

/**
 * Actor for 4D Gaussian Splat sequences.
 * Keeps playback/cache behavior separate from the lightweight single-frame actor.
 */
UCLASS(NotPlaceable)
class UESUPERSPLAT_API AGaussianSplatSequenceActor : public AGaussianSplatActor
{
	GENERATED_BODY()

public:
	AGaussianSplatSequenceActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	void SetSplatSequence(UGaussianSplatSequenceAsset* SequenceAsset);

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	UGaussianSplatSequenceAsset* GetSplatSequence() const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|4DGS")
	UGaussianSplatSequenceComponent* GetSplatSequenceComponent() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|4DGS")
	TObjectPtr<UGaussianSplatSequenceAsset> SplatSequence;

protected:
	virtual void SyncSplatAssetToComponent() override;
};
