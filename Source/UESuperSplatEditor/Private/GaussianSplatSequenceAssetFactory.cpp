// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatSequenceAssetFactory.h"
#include "GaussianSplatAsset.h"
#include "GaussianSplatSequenceAsset.h"
#include "PLYFileReader.h"
#include "Misc/FeedbackContext.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopedSlowTask.h"

UGaussianSplatSequenceAssetFactory::UGaussianSplatSequenceAssetFactory()
{
	bCreateNew = false;
	bEditorImport = true;
	bText = true;

	SupportedClass = UGaussianSplatSequenceAsset::StaticClass();
	Formats.Add(TEXT("gs4d;4D Gaussian Splat Sequence Manifest"));
}

bool UGaussianSplatSequenceAssetFactory::FactoryCanImport(const FString& Filename)
{
	return FPaths::GetExtension(Filename).Equals(TEXT("gs4d"), ESearchCase::IgnoreCase);
}

UObject* UGaussianSplatSequenceAssetFactory::FactoryCreateFile(
	UClass* InClass,
	UObject* InParent,
	FName InName,
	EObjectFlags Flags,
	const FString& Filename,
	const TCHAR* Parms,
	FFeedbackContext* Warn,
	bool& bOutOperationCanceled)
{
	bOutOperationCanceled = false;

	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *Filename))
	{
		if (Warn)
		{
			Warn->Logf(ELogVerbosity::Error, TEXT("Failed to read 4DGS manifest: %s"), *Filename);
		}
		return nullptr;
	}

	TArray<FString> FramePaths;
	float FrameRate = 24.0f;
	const FString ManifestDir = FPaths::GetPath(Filename);

	for (FString Line : Lines)
	{
		Line.TrimStartAndEndInline();
		if (Line.IsEmpty() || Line.StartsWith(TEXT("#")))
		{
			continue;
		}

		FString Key;
		FString Value;
		if (Line.Split(TEXT("="), &Key, &Value))
		{
			Key.TrimStartAndEndInline();
			Value.TrimStartAndEndInline();
			if (Key.Equals(TEXT("FrameRate"), ESearchCase::IgnoreCase) || Key.Equals(TEXT("FPS"), ESearchCase::IgnoreCase))
			{
				FrameRate = FMath::Max(0.001f, FCString::Atof(*Value));
			}
			continue;
		}

		FString ResolvedPath = Line;
		if (FPaths::IsRelative(ResolvedPath))
		{
			ResolvedPath = FPaths::ConvertRelativePathToFull(ManifestDir, ResolvedPath);
		}

		if (FPaths::GetExtension(ResolvedPath).Equals(TEXT("ply"), ESearchCase::IgnoreCase))
		{
			FramePaths.Add(ResolvedPath);
		}
	}

	if (FramePaths.Num() == 0)
	{
		if (Warn)
		{
			Warn->Logf(ELogVerbosity::Error, TEXT("4DGS manifest has no .ply frames: %s"), *Filename);
		}
		return nullptr;
	}

	UGaussianSplatSequenceAsset* SequenceAsset = NewObject<UGaussianSplatSequenceAsset>(InParent, UGaussianSplatSequenceAsset::StaticClass(), InName, Flags);
	if (!SequenceAsset)
	{
		return nullptr;
	}

	SequenceAsset->FrameRate = FrameRate;
	SequenceAsset->SourceManifestPath = Filename;
	SequenceAsset->Frames.Reset(FramePaths.Num());

	FScopedSlowTask SlowTask(static_cast<float>(FramePaths.Num()), FText::FromString(TEXT("Importing 4D Gaussian Splat sequence...")));
	SlowTask.MakeDialog(true);

	for (int32 FrameIndex = 0; FrameIndex < FramePaths.Num(); ++FrameIndex)
	{
		const FString& FramePath = FramePaths[FrameIndex];
		SlowTask.EnterProgressFrame(1.0f, FText::FromString(FString::Printf(TEXT("Importing frame %d / %d"), FrameIndex + 1, FramePaths.Num())));

		if (!FPaths::FileExists(FramePath) || !FPLYFileReader::IsValidPLYFile(FramePath))
		{
			UE_LOG(LogTemp, Warning, TEXT("Skipping invalid 4DGS frame: %s"), *FramePath);
			continue;
		}

		TArray<FGaussianSplatData> SplatData;
		FString ErrorMessage;
		int32 DetectedSHBands = 0;
		if (!FPLYFileReader::ReadPLYFile(FramePath, SplatData, ErrorMessage, &DetectedSHBands))
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to import 4DGS frame %s: %s"), *FramePath, *ErrorMessage);
			continue;
		}

		const FName FrameObjectName = MakeUniqueObjectName(SequenceAsset, UGaussianSplatAsset::StaticClass(), *FString::Printf(TEXT("%s_Frame_%04d"), *InName.ToString(), FrameIndex));
		UGaussianSplatAsset* FrameAsset = NewObject<UGaussianSplatAsset>(SequenceAsset, UGaussianSplatAsset::StaticClass(), FrameObjectName, RF_Public);
		FrameAsset->SourceFilePath = FramePath;
		FrameAsset->SHBands = DetectedSHBands;
		FrameAsset->InitializeFromSplatData(SplatData, QualityLevel);
		FrameAsset->ClusterHierarchy.Reset();

		FGaussianSplatSequenceFrame Frame;
		Frame.Asset = FrameAsset;
		Frame.SourceFilePath = FramePath;
		Frame.TimeSeconds = FrameRate > 0.0f ? FrameIndex / FrameRate : 0.0f;
		SequenceAsset->Frames.Add(Frame);
	}

	if (SequenceAsset->Frames.Num() == 0)
	{
		if (Warn)
		{
			Warn->Logf(ELogVerbosity::Error, TEXT("Failed to import any valid 4DGS frames from: %s"), *Filename);
		}
		return nullptr;
	}

	SequenceAsset->MarkPackageDirty();
	UE_LOG(LogTemp, Log, TEXT("Imported 4DGS sequence: %d frames at %.3f fps"), SequenceAsset->Frames.Num(), SequenceAsset->FrameRate);
	return SequenceAsset;
}

FText UGaussianSplatSequenceAssetFactory::GetDisplayName() const
{
	return FText::FromString(TEXT("4D Gaussian Splat Sequence"));
}
