// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GaussianSplatCollisionTypes.generated.h"

UENUM(BlueprintType)
enum class EGaussianSplatCollisionMode : uint8
{
	None UMETA(DisplayName = "None"),
	BoundsBox UMETA(DisplayName = "Bounds Box"),
	ConvexHulls UMETA(DisplayName = "Convex Hulls"),
	VoxelGrid UMETA(DisplayName = "Voxel Grid")
};

USTRUCT(BlueprintType)
struct UESUPERSPLAT_API FGaussianSplatCollisionHull
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FVector> Vertices;
};

inline FArchive& operator<<(FArchive& Ar, FGaussianSplatCollisionHull& Hull)
{
	Ar << Hull.Vertices;
	return Ar;
}
