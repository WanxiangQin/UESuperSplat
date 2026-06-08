// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GaussianSplatCollisionTypes.h"
#include "GaussianSplatActor.generated.h"

class UGaussianSplatComponent;
class UGaussianSplatCollisionComponent;
class UGaussianSplatQueryComponent;
class UGaussianSplatAsset;

/**
 * Simple actor for placing Gaussian Splats in the level.
 * Drag and drop a Gaussian Splat Asset from the Content Browser to spawn this actor.
 */
UCLASS(NotPlaceable)
class UESUPERSPLAT_API AGaussianSplatActor : public AActor
{
	GENERATED_BODY()

public:
	AGaussianSplatActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void PostLoad() override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting")
	void SetSplatAsset(UGaussianSplatAsset* NewAsset);

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting")
	UGaussianSplatAsset* GetSplatAsset() const { return SplatAsset; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|3DGS", meta = (EditCondition = "bShow3DGSAssetSlot", EditConditionHides))
	TObjectPtr<UGaussianSplatAsset> SplatAsset;

	/** The Gaussian Splat component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting")
	TObjectPtr<UGaussianSplatComponent> GaussianSplatComponent;

	/** Auto-generated simple collision for blocking/querying Gaussian splats. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	TObjectPtr<UGaussianSplatCollisionComponent> CollisionComponent;

	/** Helper component for bounds and nearest-splat queries. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gaussian Splatting|Query")
	TObjectPtr<UGaussianSplatQueryComponent> QueryComponent;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	void UpdateCollisionBounds();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	void RebuildAutoCollision();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	void ClearAutoCollision();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	EGaussianSplatCollisionMode CollisionMode = EGaussianSplatCollisionMode::BoundsBox;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "128", ClampMax = "2000000", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::ConvexHulls", EditConditionHides))
	int32 AutoCollisionMaxSamples = 50000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "1", ClampMax = "32", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::ConvexHulls", EditConditionHides))
	int32 AutoCollisionSliceCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "4", ClampMax = "32", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::ConvexHulls", EditConditionHides))
	int32 AutoCollisionMaxHullVertices = 12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "1.0", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid", EditConditionHides))
	float VoxelCollisionSize = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "128", ClampMax = "2000000", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid", EditConditionHides))
	int32 VoxelCollisionMaxSamples = 500000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "64", ClampMax = "100000", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid", EditConditionHides))
	int32 VoxelCollisionMaxVoxels = 20000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "1", ClampMax = "256", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid", EditConditionHides))
	int32 VoxelCollisionMinPointsPerVoxel = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "0", ClampMax = "26", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid", EditConditionHides))
	int32 VoxelCollisionMinNeighbors = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid", EditConditionHides))
	float VoxelCollisionOpacityThreshold = 0.005f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid", EditConditionHides))
	bool bFilterVoxelCollisionIslands = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "1", ClampMax = "64", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid && bFilterVoxelCollisionIslands", EditConditionHides))
	int32 VoxelCollisionMaxIslands = 16;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (ClampMin = "1", ClampMax = "4096", EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid && bFilterVoxelCollisionIslands", EditConditionHides))
	int32 VoxelCollisionMinIslandVoxels = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision", meta = (EditCondition = "CollisionMode == EGaussianSplatCollisionMode::VoxelGrid", EditConditionHides))
	bool bMergeAdjacentVoxels = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	bool bAutoCollisionBlocks = true;

protected:
	virtual void SyncSplatAssetToComponent();

	UPROPERTY(Transient)
	bool bShow3DGSAssetSlot = true;

	int32 LastCollisionFrameIndex = INDEX_NONE;

private:
	TArray<TArray<FVector>> BuildVoxelCollisionHulls(UGaussianSplatAsset* Asset) const;
	void CacheAutoCollision(const TArray<TArray<FVector>>& Hulls, const FBox& LocalBounds);
	bool RestoreCachedAutoCollision();
	void ResetCachedAutoCollision();

	UPROPERTY()
	TArray<FGaussianSplatCollisionHull> CachedAutoCollisionHulls;

	UPROPERTY()
	FBox CachedAutoCollisionBounds;

	UPROPERTY()
	EGaussianSplatCollisionMode CachedAutoCollisionMode = EGaussianSplatCollisionMode::None;
};
