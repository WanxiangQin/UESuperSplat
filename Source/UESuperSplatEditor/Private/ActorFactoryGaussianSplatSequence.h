// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ActorFactories/ActorFactory.h"
#include "ActorFactoryGaussianSplatSequence.generated.h"

/**
 * Actor factory for creating 4D Gaussian Splat Sequence Actors from sequence assets.
 */
UCLASS(MinimalAPI, config = Editor)
class UActorFactoryGaussianSplatSequence : public UActorFactory
{
	GENERATED_BODY()

public:
	UActorFactoryGaussianSplatSequence();

	virtual bool CanCreateActorFrom(const FAssetData& AssetData, FText& OutErrorMsg) override;
	virtual void PostSpawnActor(UObject* Asset, AActor* NewActor) override;
	virtual UObject* GetAssetFromActorInstance(AActor* ActorInstance) override;
};
