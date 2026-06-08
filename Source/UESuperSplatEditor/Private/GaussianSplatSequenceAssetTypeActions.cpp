// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatSequenceAssetTypeActions.h"
#include "GaussianSplatSequenceAsset.h"
#include "ToolMenuSection.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Misc/MessageDialog.h"

#define LOCTEXT_NAMESPACE "AssetTypeActions_GaussianSplatSequenceAsset"

FText FAssetTypeActions_GaussianSplatSequenceAsset::GetName() const
{
	return LOCTEXT("AssetName", "4D Gaussian Splat Sequence");
}

FColor FAssetTypeActions_GaussianSplatSequenceAsset::GetTypeColor() const
{
	return FColor(180, 120, 255);
}

UClass* FAssetTypeActions_GaussianSplatSequenceAsset::GetSupportedClass() const
{
	return UGaussianSplatSequenceAsset::StaticClass();
}

uint32 FAssetTypeActions_GaussianSplatSequenceAsset::GetCategories()
{
	return EAssetTypeCategories::Misc;
}

void FAssetTypeActions_GaussianSplatSequenceAsset::GetActions(const TArray<UObject*>& InObjects, FToolMenuSection& Section)
{
	Section.AddMenuEntry(
		"GaussianSplatSequence_ShowInfo",
		LOCTEXT("ShowInfoLabel", "Show Info"),
		LOCTEXT("ShowInfoTooltip", "Display information about the 4D Gaussian Splat sequence"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateLambda([InObjects]()
		{
			for (UObject* Object : InObjects)
			{
				if (UGaussianSplatSequenceAsset* Sequence = Cast<UGaussianSplatSequenceAsset>(Object))
				{
					const FString Info = FString::Printf(
						TEXT("4D Gaussian Splat Sequence:\n\nName: %s\nFrames: %d\nFrame Rate: %.3f\nDuration: %.3f s\nSource: %s"),
						*Sequence->GetName(),
						Sequence->GetFrameCount(),
						Sequence->FrameRate,
						Sequence->GetDuration(),
						*Sequence->SourceManifestPath);
					FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Info));
				}
			}
		}))
	);
}

#undef LOCTEXT_NAMESPACE
