// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatCollisionComponent.h"
#include "GaussianSplatActor.h"
#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "MeshElementCollector.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/ConvexElem.h"
#include "PrimitiveDrawInterface.h"
#include "PrimitiveSceneProxy.h"
#include "PrimitiveViewRelevance.h"
#include "ProceduralMeshComponent.h"
#include "SceneView.h"

class FGaussianSplatCollisionSceneProxy final : public FPrimitiveSceneProxy
{
public:
	FGaussianSplatCollisionSceneProxy(const UGaussianSplatCollisionComponent* InComponent)
		: FPrimitiveSceneProxy(InComponent)
		, DebugHulls(InComponent->GetDebugHulls())
	{
		bWillEverBeLit = false;
	}

	SIZE_T GetTypeHash() const override
	{
		static size_t UniquePointer;
		return reinterpret_cast<size_t>(&UniquePointer);
	}

	virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily& ViewFamily, uint32 VisibilityMap, FMeshElementCollector& Collector) const override
	{
		const FColor LineColor(255, 160, 0, 255);

		for (int32 ViewIndex = 0; ViewIndex < Views.Num(); ++ViewIndex)
		{
			if ((VisibilityMap & (1 << ViewIndex)) == 0)
			{
				continue;
			}

			FPrimitiveDrawInterface* PDI = Collector.GetPDI(ViewIndex);
			const uint8 DepthPriority = GetDepthPriorityGroup(Views[ViewIndex]);

			for (const TArray<FVector>& Hull : DebugHulls)
			{
				if (Hull.Num() == 8)
				{
					DrawBoxHull(PDI, Hull, LineColor, DepthPriority);
				}
				else if (Hull.Num() >= 6 && Hull.Num() % 2 == 0)
				{
					DrawExtrudedHull(PDI, Hull, LineColor, DepthPriority);
				}
			}
		}
	}

	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
	{
		FPrimitiveViewRelevance Result;
		Result.bDrawRelevance = IsShown(View) && (IsSelected() || View->Family->EngineShowFlags.Collision);
		Result.bDynamicRelevance = true;
		Result.bEditorPrimitiveRelevance = UseEditorCompositing(View);
		return Result;
	}

	virtual uint32 GetMemoryFootprint() const override
	{
		return sizeof(*this) + GetAllocatedSize();
	}

	uint32 GetAllocatedSize() const
	{
		return FPrimitiveSceneProxy::GetAllocatedSize() + DebugHulls.GetAllocatedSize();
	}

private:
	void DrawLine(FPrimitiveDrawInterface* PDI, const FVector& A, const FVector& B, const FColor& Color, uint8 DepthPriority) const
	{
		PDI->DrawLine(GetLocalToWorld().TransformPosition(A), GetLocalToWorld().TransformPosition(B), Color, DepthPriority, 1.5f);
	}

	void DrawBoxHull(FPrimitiveDrawInterface* PDI, const TArray<FVector>& Hull, const FColor& Color, uint8 DepthPriority) const
	{
		static const int32 Edges[][2] = {
			{0, 1}, {1, 2}, {2, 3}, {3, 0},
			{4, 5}, {5, 6}, {6, 7}, {7, 4},
			{0, 4}, {1, 5}, {2, 6}, {3, 7}
		};

		for (const int32* Edge : Edges)
		{
			DrawLine(PDI, Hull[Edge[0]], Hull[Edge[1]], Color, DepthPriority);
		}
	}

	void DrawExtrudedHull(FPrimitiveDrawInterface* PDI, const TArray<FVector>& Hull, const FColor& Color, uint8 DepthPriority) const
	{
		const int32 RingCount = Hull.Num() / 2;
		for (int32 Index = 0; Index < RingCount; ++Index)
		{
			const int32 Next = (Index + 1) % RingCount;
			DrawLine(PDI, Hull[Index], Hull[Next], Color, DepthPriority);
			DrawLine(PDI, Hull[Index + RingCount], Hull[Next + RingCount], Color, DepthPriority);
			DrawLine(PDI, Hull[Index], Hull[Index + RingCount], Color, DepthPriority);
		}
	}

private:
	TArray<TArray<FVector>> DebugHulls;
};

UGaussianSplatCollisionComponent::UGaussianSplatCollisionComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetGenerateOverlapEvents(false);
	SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Increase, 90.0f));
	CanCharacterStepUpOn = ECB_Yes;
	bHiddenInGame = true;
	LocalBounds = FBox(EForceInit::ForceInitToZero);
}

UBodySetup* UGaussianSplatCollisionComponent::GetBodySetup()
{
	return CollisionBodySetup;
}

FPrimitiveSceneProxy* UGaussianSplatCollisionComponent::CreateSceneProxy()
{
	return DebugHulls.Num() > 0 ? new FGaussianSplatCollisionSceneProxy(this) : nullptr;
}

FBoxSphereBounds UGaussianSplatCollisionComponent::CalcBounds(const FTransform& LocalToWorld) const
{
	if (LocalBounds.IsValid)
	{
		return FBoxSphereBounds(LocalBounds.TransformBy(LocalToWorld));
	}
	return FBoxSphereBounds(FVector::ZeroVector, FVector(1.0f), 1.0f);
}

void UGaussianSplatCollisionComponent::SetConvexHulls(const TArray<TArray<FVector>>& InHulls, const FBox& InLocalBounds, bool bBlock)
{
	CreateBodySetupIfNeeded();
	ClearGeneratedBoxComponents();
	ClearGeneratedCollisionMeshComponent();
	CollisionBodySetup->AggGeom.EmptyElements();
	DebugHulls.Reset();

	const bool bUseGeneratedBoxComponents = InHulls.Num() == 1;
	for (const TArray<FVector>& HullVertices : InHulls)
	{
		if (HullVertices.Num() < 4)
		{
			continue;
		}

		if ((!bUseGeneratedBoxComponents || !TryCreateBoxComponentForHull(HullVertices, bBlock)) && HullVertices.Num() >= 4)
		{
			FKConvexElem ConvexElem;
			ConvexElem.VertexData = HullVertices;
			ConvexElem.UpdateElemBox();
			CollisionBodySetup->AggGeom.ConvexElems.Add(ConvexElem);
		}

		DebugHulls.Add(HullVertices);
	}

	if (!bUseGeneratedBoxComponents && DebugHulls.Num() > 0)
	{
		CollisionBodySetup->AggGeom.EmptyElements();
		CreateCollisionMeshForHulls(DebugHulls, bBlock);
	}

	ConvexHullCount = CollisionBodySetup->AggGeom.ConvexElems.Num() + GeneratedBoxComponents.Num();
	if (GeneratedCollisionMeshComponent)
	{
		ConvexHullCount += DebugHulls.Num();
	}
	LocalBounds = InLocalBounds.IsValid ? InLocalBounds : FBox(EForceInit::ForceInitToZero);

	CollisionBodySetup->BodySetupGuid = FGuid::NewGuid();
	CollisionBodySetup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	if (bBlock)
	{
		CollisionBodySetup->DefaultInstance.SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	CollisionBodySetup->DefaultInstance.SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Increase, 90.0f));
	CollisionBodySetup->WalkableSlopeOverride = FWalkableSlopeOverride(WalkableSlope_Increase, 90.0f);
	CollisionBodySetup->bHasCookedCollisionData = true;
	CollisionBodySetup->InvalidatePhysicsData();
	CollisionBodySetup->CreatePhysicsMeshes();

	if (bBlock)
	{
		SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	const bool bHasInternalConvexCollision = CollisionBodySetup->AggGeom.ConvexElems.Num() > 0;
	SetCollisionEnabled(bHasInternalConvexCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	SetCollisionObjectType(ECC_WorldStatic);
	SetCollisionResponseToAllChannels(bBlock ? ECR_Block : ECR_Overlap);
	SetCollisionResponseToChannel(ECC_Pawn, bBlock ? ECR_Block : ECR_Overlap);
	SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	BodyInstance.SetObjectType(ECC_WorldStatic);
	BodyInstance.SetResponseToAllChannels(bBlock ? ECR_Block : ECR_Overlap);
	BodyInstance.SetResponseToChannel(ECC_Pawn, bBlock ? ECR_Block : ECR_Overlap);
	BodyInstance.SetResponseToChannel(ECC_WorldStatic, ECR_Block);
	BodyInstance.SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Increase, 90.0f));
	SetGenerateOverlapEvents(!bBlock);
	CanCharacterStepUpOn = bBlock ? ECB_Yes : ECB_No;

	RecreatePhysicsState();
	UpdateBounds();
	MarkRenderStateDirty();
}

void UGaussianSplatCollisionComponent::ClearCollision()
{
	if (CollisionBodySetup)
	{
		CollisionBodySetup->AggGeom.EmptyElements();
		CollisionBodySetup->InvalidatePhysicsData();
	}

	ClearGeneratedBoxComponents();
	ClearGeneratedCollisionMeshComponent();
	ConvexHullCount = 0;
	DebugHulls.Reset();
	LocalBounds = FBox(EForceInit::ForceInitToZero);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CanCharacterStepUpOn = ECB_No;
	RecreatePhysicsState();
	UpdateBounds();
	MarkRenderStateDirty();
}

void UGaussianSplatCollisionComponent::RebuildOwnerAutoCollision()
{
	if (AGaussianSplatActor* SplatActor = Cast<AGaussianSplatActor>(GetOwner()))
	{
		SplatActor->RebuildAutoCollision();
	}
}

void UGaussianSplatCollisionComponent::ClearOwnerAutoCollision()
{
	if (AGaussianSplatActor* SplatActor = Cast<AGaussianSplatActor>(GetOwner()))
	{
		SplatActor->ClearAutoCollision();
	}
	else
	{
		ClearCollision();
	}
}

void UGaussianSplatCollisionComponent::CreateBodySetupIfNeeded()
{
	if (!CollisionBodySetup)
	{
		CollisionBodySetup = NewObject<UBodySetup>(this, NAME_None, RF_Transient);
		CollisionBodySetup->BodySetupGuid = FGuid::NewGuid();
		CollisionBodySetup->bGenerateMirroredCollision = false;
		CollisionBodySetup->bDoubleSidedGeometry = false;
		CollisionBodySetup->DefaultInstance.SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		CollisionBodySetup->DefaultInstance.SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Increase, 90.0f));
		CollisionBodySetup->WalkableSlopeOverride = FWalkableSlopeOverride(WalkableSlope_Increase, 90.0f);
	}
}

void UGaussianSplatCollisionComponent::ClearGeneratedBoxComponents()
{
	AActor* Owner = GetOwner();
	for (UBoxComponent* BoxComponent : GeneratedBoxComponents)
	{
		if (BoxComponent)
		{
			if (Owner)
			{
				Owner->RemoveInstanceComponent(BoxComponent);
			}
			BoxComponent->DestroyComponent();
		}
	}

	GeneratedBoxComponents.Reset();
}

void UGaussianSplatCollisionComponent::ClearGeneratedCollisionMeshComponent()
{
	if (GeneratedCollisionMeshComponent)
	{
		if (AActor* Owner = GetOwner())
		{
			Owner->RemoveInstanceComponent(GeneratedCollisionMeshComponent);
		}

		GeneratedCollisionMeshComponent->ClearAllMeshSections();
		GeneratedCollisionMeshComponent->DestroyComponent();
		GeneratedCollisionMeshComponent = nullptr;
	}
}

bool UGaussianSplatCollisionComponent::TryCreateBoxComponentForHull(const TArray<FVector>& HullVertices, bool bBlock)
{
	AActor* Owner = GetOwner();
	if (HullVertices.Num() < 4 || !Owner)
	{
		return false;
	}

	FBox HullBox(EForceInit::ForceInit);
	for (const FVector& Vertex : HullVertices)
	{
		HullBox += Vertex;
	}

	if (!HullBox.IsValid || HullBox.GetExtent().IsNearlyZero())
	{
		return false;
	}

	UBoxComponent* BoxComponent = NewObject<UBoxComponent>(Owner, NAME_None, RF_Transient);
	Owner->AddInstanceComponent(BoxComponent);
	BoxComponent->AttachToComponent(this, FAttachmentTransformRules::KeepRelativeTransform);
	BoxComponent->SetMobility(Mobility);
	BoxComponent->SetRelativeLocation(HullBox.GetCenter());
	BoxComponent->SetRelativeRotation(FRotator::ZeroRotator);
	BoxComponent->SetRelativeScale3D(FVector::OneVector);
	BoxComponent->SetBoxExtent(HullBox.GetExtent(), false);
	BoxComponent->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	BoxComponent->SetCollisionEnabled(bBlock ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::QueryOnly);
	BoxComponent->SetCollisionObjectType(ECC_WorldStatic);
	BoxComponent->SetCollisionResponseToAllChannels(bBlock ? ECR_Block : ECR_Overlap);
	BoxComponent->SetCollisionResponseToChannel(ECC_Pawn, bBlock ? ECR_Block : ECR_Overlap);
	BoxComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	BoxComponent->SetGenerateOverlapEvents(!bBlock);
	BoxComponent->SetHiddenInGame(true);
	BoxComponent->SetVisibility(false);
	BoxComponent->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Increase, 90.0f));
	BoxComponent->CanCharacterStepUpOn = bBlock ? ECB_Yes : ECB_No;
	if (UWorld* World = GetWorld())
	{
		BoxComponent->RegisterComponentWithWorld(World);
	}
	else
	{
		BoxComponent->RegisterComponent();
	}

	GeneratedBoxComponents.Add(BoxComponent);
	return true;
}

bool UGaussianSplatCollisionComponent::CreateCollisionMeshForHulls(const TArray<TArray<FVector>>& InHulls, bool bBlock)
{
	AActor* Owner = GetOwner();
	if (!Owner || InHulls.Num() == 0)
	{
		return false;
	}

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UV0;
	TArray<FColor> VertexColors;
	TArray<FProcMeshTangent> Tangents;
	TArray<TArray<FVector>> ConvexMeshes;

	Vertices.Reserve(InHulls.Num() * 8);
	Triangles.Reserve(InHulls.Num() * 36);
	ConvexMeshes.Reserve(InHulls.Num());

	const auto AddTriangle = [&Triangles](int32 A, int32 B, int32 C)
	{
		Triangles.Add(A);
		Triangles.Add(B);
		Triangles.Add(C);
	};

	const auto AddBoxMesh = [&](const FBox& Box)
	{
		const int32 BaseIndex = Vertices.Num();
		const FVector Min = Box.Min;
		const FVector Max = Box.Max;

		Vertices.Add(FVector(Min.X, Min.Y, Min.Z));
		Vertices.Add(FVector(Max.X, Min.Y, Min.Z));
		Vertices.Add(FVector(Max.X, Max.Y, Min.Z));
		Vertices.Add(FVector(Min.X, Max.Y, Min.Z));
		Vertices.Add(FVector(Min.X, Min.Y, Max.Z));
		Vertices.Add(FVector(Max.X, Min.Y, Max.Z));
		Vertices.Add(FVector(Max.X, Max.Y, Max.Z));
		Vertices.Add(FVector(Min.X, Max.Y, Max.Z));

		TArray<FVector>& ConvexVerts = ConvexMeshes.AddDefaulted_GetRef();
		ConvexVerts.Reserve(8);
		for (int32 VertexIndex = 0; VertexIndex < 8; ++VertexIndex)
		{
			ConvexVerts.Add(Vertices[BaseIndex + VertexIndex]);
		}

		AddTriangle(BaseIndex + 0, BaseIndex + 2, BaseIndex + 1);
		AddTriangle(BaseIndex + 0, BaseIndex + 3, BaseIndex + 2);
		AddTriangle(BaseIndex + 4, BaseIndex + 5, BaseIndex + 6);
		AddTriangle(BaseIndex + 4, BaseIndex + 6, BaseIndex + 7);
		AddTriangle(BaseIndex + 0, BaseIndex + 1, BaseIndex + 5);
		AddTriangle(BaseIndex + 0, BaseIndex + 5, BaseIndex + 4);
		AddTriangle(BaseIndex + 1, BaseIndex + 2, BaseIndex + 6);
		AddTriangle(BaseIndex + 1, BaseIndex + 6, BaseIndex + 5);
		AddTriangle(BaseIndex + 2, BaseIndex + 3, BaseIndex + 7);
		AddTriangle(BaseIndex + 2, BaseIndex + 7, BaseIndex + 6);
		AddTriangle(BaseIndex + 3, BaseIndex + 0, BaseIndex + 4);
		AddTriangle(BaseIndex + 3, BaseIndex + 4, BaseIndex + 7);
	};

	for (const TArray<FVector>& HullVertices : InHulls)
	{
		FBox HullBox(EForceInit::ForceInit);
		for (const FVector& Vertex : HullVertices)
		{
			HullBox += Vertex;
		}

		if (HullBox.IsValid && !HullBox.GetExtent().IsNearlyZero())
		{
			AddBoxMesh(HullBox);
		}
	}

	if (Vertices.Num() == 0 || Triangles.Num() == 0)
	{
		return false;
	}

	GeneratedCollisionMeshComponent = NewObject<UProceduralMeshComponent>(Owner, NAME_None, RF_Transient);
	Owner->AddInstanceComponent(GeneratedCollisionMeshComponent);
	GeneratedCollisionMeshComponent->AttachToComponent(this, FAttachmentTransformRules::KeepRelativeTransform);
	GeneratedCollisionMeshComponent->SetMobility(Mobility);
	GeneratedCollisionMeshComponent->SetRelativeLocation(FVector::ZeroVector);
	GeneratedCollisionMeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
	GeneratedCollisionMeshComponent->SetRelativeScale3D(FVector::OneVector);
	GeneratedCollisionMeshComponent->bUseAsyncCooking = false;
	GeneratedCollisionMeshComponent->bUseComplexAsSimpleCollision = false;
	GeneratedCollisionMeshComponent->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	GeneratedCollisionMeshComponent->SetCollisionEnabled(bBlock ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::QueryOnly);
	GeneratedCollisionMeshComponent->SetCollisionObjectType(ECC_WorldStatic);
	GeneratedCollisionMeshComponent->SetCollisionResponseToAllChannels(bBlock ? ECR_Block : ECR_Overlap);
	GeneratedCollisionMeshComponent->SetCollisionResponseToChannel(ECC_Pawn, bBlock ? ECR_Block : ECR_Overlap);
	GeneratedCollisionMeshComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	GeneratedCollisionMeshComponent->SetGenerateOverlapEvents(!bBlock);
	GeneratedCollisionMeshComponent->SetHiddenInGame(true);
	GeneratedCollisionMeshComponent->SetVisibility(false);
	GeneratedCollisionMeshComponent->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Increase, 90.0f));
	GeneratedCollisionMeshComponent->CanCharacterStepUpOn = bBlock ? ECB_Yes : ECB_No;

	if (UWorld* World = GetWorld())
	{
		GeneratedCollisionMeshComponent->RegisterComponentWithWorld(World);
	}
	else
	{
		GeneratedCollisionMeshComponent->RegisterComponent();
	}

	GeneratedCollisionMeshComponent->CreateMeshSection(0, Vertices, Triangles, Normals, UV0, VertexColors, Tangents, false);
	GeneratedCollisionMeshComponent->SetMeshSectionVisible(0, false);
	GeneratedCollisionMeshComponent->SetCollisionConvexMeshes(ConvexMeshes);
	GeneratedCollisionMeshComponent->RecreatePhysicsState();
	return true;
}
