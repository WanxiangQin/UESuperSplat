// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GaussianSplatQueryComponent.generated.h"

class UGaussianSplatComponent;
class UGaussianSplatAsset;

USTRUCT(BlueprintType)
struct UESUPERSPLAT_API FGaussianSplatNearestPointResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Gaussian Splatting|Query")
	bool bFound = false;

	UPROPERTY(BlueprintReadOnly, Category = "Gaussian Splatting|Query")
	FVector WorldPosition = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Gaussian Splatting|Query")
	float Distance = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Gaussian Splatting|Query")
	int32 SplatIndex = INDEX_NONE;
};

UCLASS(ClassGroup = (GaussianSplatting), meta = (BlueprintSpawnableComponent))
class UESUPERSPLAT_API UGaussianSplatQueryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGaussianSplatQueryComponent();

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Query")
	void SetTargetComponent(UGaussianSplatComponent* InTargetComponent);

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Query")
	UGaussianSplatComponent* GetTargetComponent() const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Query")
	FBox GetWorldBounds() const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Query")
	bool IsWorldPointInsideBounds(FVector WorldPoint) const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Query")
	bool LineTraceBounds(FVector Start, FVector End, FHitResult& OutHit) const;

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Query")
	FGaussianSplatNearestPointResult FindNearestSplat(FVector WorldPoint, float MaxDistance = 100.0f, int32 MaxSamples = 4096) const;

private:
	UGaussianSplatAsset* GetTargetAsset() const;

private:
	UPROPERTY(EditAnywhere, Category = "Gaussian Splatting|Query")
	TObjectPtr<UGaussianSplatComponent> TargetComponent;
};
