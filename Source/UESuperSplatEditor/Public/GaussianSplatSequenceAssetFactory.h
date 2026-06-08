// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "GaussianDataTypes.h"
#include "GaussianSplatSequenceAssetFactory.generated.h"

UCLASS(hidecategories = Object)
class UESUPERSPLATEDITOR_API UGaussianSplatSequenceAssetFactory : public UFactory
{
	GENERATED_BODY()

public:
	UGaussianSplatSequenceAssetFactory();

	virtual bool FactoryCanImport(const FString& Filename) override;
	virtual UObject* FactoryCreateFile(
		UClass* InClass,
		UObject* InParent,
		FName InName,
		EObjectFlags Flags,
		const FString& Filename,
		const TCHAR* Parms,
		FFeedbackContext* Warn,
		bool& bOutOperationCanceled
	) override;
	virtual bool CanCreateNew() const override { return false; }
	virtual FText GetDisplayName() const override;

	UPROPERTY(EditAnywhere, Category = "Gaussian Splatting|4DGS")
	EGaussianQualityLevel QualityLevel = EGaussianQualityLevel::VeryHigh;
};
