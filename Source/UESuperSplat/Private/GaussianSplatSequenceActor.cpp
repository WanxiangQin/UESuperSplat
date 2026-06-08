// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatSequenceActor.h"
#include "GaussianSplatComponent.h"
#include "GaussianSplatSequenceComponent.h"
#include "GaussianSplatSequenceAsset.h"

AGaussianSplatSequenceActor::AGaussianSplatSequenceActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UGaussianSplatSequenceComponent>(TEXT("GaussianSplatComponent")))
{
	PrimaryActorTick.bCanEverTick = true;
	bShow3DGSAssetSlot = false;
}

void AGaussianSplatSequenceActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	SetSplatSequence(SplatSequence);
}

#if WITH_EDITOR
void AGaussianSplatSequenceActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatSequenceActor, SplatSequence))
	{
		SetSplatSequence(SplatSequence);
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

void AGaussianSplatSequenceActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (UGaussianSplatSequenceComponent* SequenceComponent = GetSplatSequenceComponent())
	{
		if (SequenceComponent->CurrentFrameIndex != LastCollisionFrameIndex)
		{
			UpdateCollisionBounds();
			LastCollisionFrameIndex = SequenceComponent->CurrentFrameIndex;
		}
	}
}

void AGaussianSplatSequenceActor::SetSplatSequence(UGaussianSplatSequenceAsset* SequenceAsset)
{
	if (UGaussianSplatSequenceComponent* SequenceComponent = GetSplatSequenceComponent())
	{
		SplatSequence = SequenceAsset;
		SequenceComponent->SetSplatSequence(SequenceAsset);
		UpdateCollisionBounds();
		LastCollisionFrameIndex = SequenceComponent->CurrentFrameIndex;
	}
}

UGaussianSplatSequenceAsset* AGaussianSplatSequenceActor::GetSplatSequence() const
{
	return SplatSequence;
}

UGaussianSplatSequenceComponent* AGaussianSplatSequenceActor::GetSplatSequenceComponent() const
{
	return Cast<UGaussianSplatSequenceComponent>(GaussianSplatComponent);
}

void AGaussianSplatSequenceActor::SyncSplatAssetToComponent()
{
	if (UGaussianSplatSequenceComponent* SequenceComponent = GetSplatSequenceComponent())
	{
		if (!SplatSequence && SequenceComponent->GetSplatSequence())
		{
			SplatSequence = SequenceComponent->GetSplatSequence();
		}
		SequenceComponent->SetSplatSequence(SplatSequence);
	}
}
