// Copyright Epic Games, Inc. All Rights Reserved.

#include "ActorFactoryGaussianSplat.h"
#include "GaussianSplatAsset.h"
#include "GaussianSplatActor.h"
#include "GaussianSplatComponent.h"

namespace
{
bool IsGaussianSplatAssetData(const FAssetData& AssetData)
{
	if (!AssetData.IsValid())
	{
		return false;
	}

	const FTopLevelAssetPath ClassPath = AssetData.AssetClassPath;
	if (ClassPath == UGaussianSplatAsset::StaticClass()->GetClassPathName() ||
		ClassPath == FTopLevelAssetPath(TEXT("/Script/NanoGS"), TEXT("GaussianSplatAsset")))
	{
		return true;
	}

	if (const UClass* AssetClass = AssetData.GetClass())
	{
		return AssetClass->IsChildOf(UGaussianSplatAsset::StaticClass());
	}

	return false;
}
}

UActorFactoryGaussianSplat::UActorFactoryGaussianSplat()
{
	DisplayName = NSLOCTEXT("GaussianSplatting", "GaussianSplatActorDisplayName", "Gaussian Splat Actor");
	NewActorClass = AGaussianSplatActor::StaticClass();
	bUseSurfaceOrientation = true;
}

bool UActorFactoryGaussianSplat::CanCreateActorFrom(const FAssetData& AssetData, FText& OutErrorMsg)
{
	if (!IsGaussianSplatAssetData(AssetData))
	{
		OutErrorMsg = NSLOCTEXT("GaussianSplatting", "CannotCreateActorFrom", "No valid Gaussian Splat asset specified.");
		return false;
	}

	return true;
}

void UActorFactoryGaussianSplat::PostSpawnActor(UObject* Asset, AActor* NewActor)
{
	Super::PostSpawnActor(Asset, NewActor);

	UGaussianSplatAsset* GaussianSplatAsset = Cast<UGaussianSplatAsset>(Asset);
	AGaussianSplatActor* GaussianSplatActor = Cast<AGaussianSplatActor>(NewActor);

	if (GaussianSplatAsset && GaussianSplatActor && GaussianSplatActor->GaussianSplatComponent)
	{
		GaussianSplatActor->SetSplatAsset(GaussianSplatAsset);
	}
}

UObject* UActorFactoryGaussianSplat::GetAssetFromActorInstance(AActor* ActorInstance)
{
	if (AGaussianSplatActor* GaussianSplatActor = Cast<AGaussianSplatActor>(ActorInstance))
	{
		if (GaussianSplatActor->GaussianSplatComponent)
		{
			return GaussianSplatActor->GetSplatAsset();
		}
	}

	return nullptr;
}
