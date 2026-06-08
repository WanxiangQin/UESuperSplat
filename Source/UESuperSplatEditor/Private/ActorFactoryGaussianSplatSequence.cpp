// Copyright Epic Games, Inc. All Rights Reserved.

#include "ActorFactoryGaussianSplatSequence.h"
#include "GaussianSplatComponent.h"
#include "GaussianSplatSequenceActor.h"
#include "GaussianSplatSequenceAsset.h"

namespace
{
bool IsGaussianSplatSequenceAssetData(const FAssetData& AssetData)
{
	if (!AssetData.IsValid())
	{
		return false;
	}

	const FTopLevelAssetPath ClassPath = AssetData.AssetClassPath;
	if (ClassPath == UGaussianSplatSequenceAsset::StaticClass()->GetClassPathName() ||
		ClassPath == FTopLevelAssetPath(TEXT("/Script/NanoGS"), TEXT("GaussianSplatSequenceAsset")))
	{
		return true;
	}

	if (const UClass* AssetClass = AssetData.GetClass())
	{
		return AssetClass->IsChildOf(UGaussianSplatSequenceAsset::StaticClass());
	}

	return false;
}
}

UActorFactoryGaussianSplatSequence::UActorFactoryGaussianSplatSequence()
{
	DisplayName = NSLOCTEXT("GaussianSplatting", "GaussianSplatSequenceActorDisplayName", "4D Gaussian Splat Actor");
	NewActorClass = AGaussianSplatSequenceActor::StaticClass();
	bUseSurfaceOrientation = true;
}

bool UActorFactoryGaussianSplatSequence::CanCreateActorFrom(const FAssetData& AssetData, FText& OutErrorMsg)
{
	if (!IsGaussianSplatSequenceAssetData(AssetData))
	{
		OutErrorMsg = NSLOCTEXT("GaussianSplatting", "CannotCreateSequenceActorFrom", "No valid 4D Gaussian Splat sequence specified.");
		return false;
	}

	return true;
}

void UActorFactoryGaussianSplatSequence::PostSpawnActor(UObject* Asset, AActor* NewActor)
{
	Super::PostSpawnActor(Asset, NewActor);

	UGaussianSplatSequenceAsset* SequenceAsset = Cast<UGaussianSplatSequenceAsset>(Asset);
	AGaussianSplatSequenceActor* SequenceActor = Cast<AGaussianSplatSequenceActor>(NewActor);
	if (SequenceAsset && SequenceActor)
	{
		SequenceActor->SetSplatSequence(SequenceAsset);
	}
}

UObject* UActorFactoryGaussianSplatSequence::GetAssetFromActorInstance(AActor* ActorInstance)
{
	if (AGaussianSplatSequenceActor* SequenceActor = Cast<AGaussianSplatSequenceActor>(ActorInstance))
	{
		return SequenceActor->GetSplatSequence();
	}

	return nullptr;
}
