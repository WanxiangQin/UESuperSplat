// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatQueryComponent.h"
#include "GaussianSplatAsset.h"
#include "GaussianSplatComponent.h"
#include "GameFramework/Actor.h"

UGaussianSplatQueryComponent::UGaussianSplatQueryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UGaussianSplatQueryComponent::SetTargetComponent(UGaussianSplatComponent* InTargetComponent)
{
	TargetComponent = InTargetComponent;
}

UGaussianSplatComponent* UGaussianSplatQueryComponent::GetTargetComponent() const
{
	if (TargetComponent)
	{
		return TargetComponent;
	}

	if (const AActor* Owner = GetOwner())
	{
		return Owner->FindComponentByClass<UGaussianSplatComponent>();
	}

	return nullptr;
}

UGaussianSplatAsset* UGaussianSplatQueryComponent::GetTargetAsset() const
{
	if (const UGaussianSplatComponent* Component = GetTargetComponent())
	{
		return Component->GetSplatAsset();
	}
	return nullptr;
}

FBox UGaussianSplatQueryComponent::GetWorldBounds() const
{
	if (const UGaussianSplatComponent* Component = GetTargetComponent())
	{
		if (const UGaussianSplatAsset* Asset = Component->GetSplatAsset())
		{
			return Asset->GetBounds().TransformBy(Component->GetComponentTransform());
		}
	}
	return FBox(EForceInit::ForceInitToZero);
}

bool UGaussianSplatQueryComponent::IsWorldPointInsideBounds(FVector WorldPoint) const
{
	const FBox Bounds = GetWorldBounds();
	return Bounds.IsValid && Bounds.IsInsideOrOn(WorldPoint);
}

bool UGaussianSplatQueryComponent::LineTraceBounds(FVector Start, FVector End, FHitResult& OutHit) const
{
	OutHit = FHitResult();

	const FBox Bounds = GetWorldBounds();
	if (!Bounds.IsValid)
	{
		return false;
	}

	FVector HitLocation;
	FVector HitNormal;
	const bool bHit = FMath::LineExtentBoxIntersection(Bounds, Start, End, FVector::ZeroVector, HitLocation, HitNormal, OutHit.Time);
	if (bHit)
	{
		OutHit.bBlockingHit = true;
		OutHit.Location = HitLocation;
		OutHit.ImpactPoint = HitLocation;
		OutHit.Normal = HitNormal;
		OutHit.ImpactNormal = HitNormal;
		OutHit.Distance = FVector::Distance(Start, HitLocation);
		OutHit.Component = GetTargetComponent();
	}

	return bHit;
}

FGaussianSplatNearestPointResult UGaussianSplatQueryComponent::FindNearestSplat(FVector WorldPoint, float MaxDistance, int32 MaxSamples) const
{
	FGaussianSplatNearestPointResult Result;

	const UGaussianSplatComponent* Component = GetTargetComponent();
	UGaussianSplatAsset* Asset = GetTargetAsset();
	if (!Component || !Asset || !Asset->IsValid())
	{
		return Result;
	}

	TArray<FVector> LocalPositions = Asset->GetDecompressedPositions();
	if (LocalPositions.Num() == 0)
	{
		return Result;
	}

	const int32 SampleCount = FMath::Clamp(MaxSamples, 1, LocalPositions.Num());
	const int32 Step = FMath::Max(1, LocalPositions.Num() / SampleCount);
	const FTransform& Transform = Component->GetComponentTransform();
	const float MaxDistanceSq = MaxDistance > 0.0f ? FMath::Square(MaxDistance) : TNumericLimits<float>::Max();

	float BestDistanceSq = MaxDistanceSq;
	for (int32 Index = 0; Index < LocalPositions.Num(); Index += Step)
	{
		const FVector Candidate = Transform.TransformPosition(LocalPositions[Index]);
		const float DistanceSq = FVector::DistSquared(WorldPoint, Candidate);
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			Result.bFound = true;
			Result.WorldPosition = Candidate;
			Result.Distance = FMath::Sqrt(DistanceSq);
			Result.SplatIndex = Index;
		}
	}

	return Result;
}
