// Copyright Epic Games, Inc. All Rights Reserved.

#include "UESuperSplatEditorModule.h"
#include "GaussianSplatAssetTypeActions.h"
#include "GaussianSplatSequenceAssetTypeActions.h"
#include "GaussianSplatThumbnailRenderer.h"
#include "GaussianSplatAsset.h"
#include "GaussianSplatSequenceAsset.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "ThumbnailRendering/ThumbnailManager.h"

#define LOCTEXT_NAMESPACE "FUESuperSplatEditorModule"

void FUESuperSplatEditorModule::StartupModule()
{
	// Register asset type actions
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

	// Register Gaussian Splat asset type
	TSharedPtr<IAssetTypeActions> GaussianSplatAssetActions = MakeShareable(new FAssetTypeActions_GaussianSplatAsset());
	AssetTools.RegisterAssetTypeActions(GaussianSplatAssetActions.ToSharedRef());
	RegisteredAssetTypeActions.Add(GaussianSplatAssetActions);

	TSharedPtr<IAssetTypeActions> GaussianSplatSequenceAssetActions = MakeShareable(new FAssetTypeActions_GaussianSplatSequenceAsset());
	AssetTools.RegisterAssetTypeActions(GaussianSplatSequenceAssetActions.ToSharedRef());
	RegisteredAssetTypeActions.Add(GaussianSplatSequenceAssetActions);

	// Register custom thumbnail renderer for Gaussian Splat assets
	UThumbnailManager::Get().RegisterCustomRenderer(
		UGaussianSplatAsset::StaticClass(),
		UGaussianSplatThumbnailRenderer::StaticClass());

	UE_LOG(LogTemp, Log, TEXT("GaussianSplattingEditor module started."));
}

void FUESuperSplatEditorModule::ShutdownModule()
{
	// Unregister asset type actions
	if (FModuleManager::Get().IsModuleLoaded("AssetTools"))
	{
		IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
		for (auto& Action : RegisteredAssetTypeActions)
		{
			AssetTools.UnregisterAssetTypeActions(Action.ToSharedRef());
		}
	}
	RegisteredAssetTypeActions.Empty();

	UE_LOG(LogTemp, Log, TEXT("GaussianSplattingEditor module shutdown."));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUESuperSplatEditorModule, UESuperSplatEditor)
