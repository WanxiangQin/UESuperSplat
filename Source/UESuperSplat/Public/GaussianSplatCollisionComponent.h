// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "GaussianSplatCollisionComponent.generated.h"

class UBoxComponent;
class UProceduralMeshComponent;

UCLASS(ClassGroup = (GaussianSplatting), hidecategories = (Rendering, LOD, Physics), meta = (BlueprintSpawnableComponent))
class UESUPERSPLAT_API UGaussianSplatCollisionComponent : public UPrimitiveComponent
{
	GENERATED_BODY()

public:
	UGaussianSplatCollisionComponent(const FObjectInitializer& ObjectInitializer);

	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
	virtual UBodySetup* GetBodySetup() override;
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;

	void SetConvexHulls(const TArray<TArray<FVector>>& InHulls, const FBox& InLocalBounds, bool bBlock);
	void ClearCollision();

	UFUNCTION(BlueprintCallable, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	int32 GetConvexHullCount() const { return ConvexHullCount; }

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	void RebuildOwnerAutoCollision();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Gaussian Splatting|Collision Settings|Auto Collision")
	void ClearOwnerAutoCollision();

	const TArray<TArray<FVector>>& GetDebugHulls() const { return DebugHulls; }

private:
	void CreateBodySetupIfNeeded();
	void ClearGeneratedBoxComponents();
	void ClearGeneratedCollisionMeshComponent();
	bool TryCreateBoxComponentForHull(const TArray<FVector>& HullVertices, bool bBlock);
	bool CreateCollisionMeshForHulls(const TArray<TArray<FVector>>& InHulls, bool bBlock);

private:
	UPROPERTY(Transient)
	TObjectPtr<UBodySetup> CollisionBodySetup;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> GeneratedBoxComponents;

	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> GeneratedCollisionMeshComponent;

	UPROPERTY(Transient)
	FBox LocalBounds;

	UPROPERTY(Transient)
	int32 ConvexHullCount = 0;

	TArray<TArray<FVector>> DebugHulls;
};
