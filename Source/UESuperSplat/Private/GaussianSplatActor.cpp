// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatActor.h"
#include "GaussianSplatAsset.h"
#include "GaussianSplatCollisionComponent.h"
#include "GaussianSplatComponent.h"
#include "GaussianSplatQueryComponent.h"

AGaussianSplatActor::AGaussianSplatActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;

	GaussianSplatComponent = CreateDefaultSubobject<UGaussianSplatComponent>(TEXT("GaussianSplatComponent"));
	RootComponent = GaussianSplatComponent;

	CollisionComponent = CreateDefaultSubobject<UGaussianSplatCollisionComponent>(TEXT("GaussianSplatCollisionComponent"));
	CollisionComponent->SetupAttachment(GaussianSplatComponent);

	QueryComponent = CreateDefaultSubobject<UGaussianSplatQueryComponent>(TEXT("GaussianSplatQueryComponent"));
	QueryComponent->SetTargetComponent(GaussianSplatComponent);
}

void AGaussianSplatActor::PostLoad()
{
	Super::PostLoad();
	CachedAutoCollisionBounds.IsValid = CachedAutoCollisionHulls.Num() > 0;
}

void AGaussianSplatActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SyncSplatAssetToComponent();
	UpdateCollisionBounds();
}

void AGaussianSplatActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	SyncSplatAssetToComponent();
	UpdateCollisionBounds();
}

void AGaussianSplatActor::BeginPlay()
{
	Super::BeginPlay();
	SyncSplatAssetToComponent();
	UpdateCollisionBounds();
}

#if WITH_EDITOR
void AGaussianSplatActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, SplatAsset) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, CollisionMode) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, AutoCollisionMaxSamples) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, AutoCollisionSliceCount) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, AutoCollisionMaxHullVertices) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, VoxelCollisionSize) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, VoxelCollisionMaxSamples) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, VoxelCollisionMaxVoxels) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, VoxelCollisionMinPointsPerVoxel) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, VoxelCollisionMinNeighbors) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, VoxelCollisionOpacityThreshold) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, bFilterVoxelCollisionIslands) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, VoxelCollisionMaxIslands) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, VoxelCollisionMinIslandVoxels) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, bMergeAdjacentVoxels) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, bAutoCollisionBlocks))
	{
		if (PropertyName == GET_MEMBER_NAME_CHECKED(AGaussianSplatActor, SplatAsset))
		{
			ResetCachedAutoCollision();
			SetSplatAsset(SplatAsset);
		}
		else
		{
			RebuildAutoCollision();
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

void AGaussianSplatActor::SetSplatAsset(UGaussianSplatAsset* NewAsset)
{
	if (SplatAsset != NewAsset)
	{
		ResetCachedAutoCollision();
	}

	SplatAsset = NewAsset;
	SyncSplatAssetToComponent();
	UpdateCollisionBounds();
}

void AGaussianSplatActor::SyncSplatAssetToComponent()
{
	if (!SplatAsset && GaussianSplatComponent && GaussianSplatComponent->GetSplatAsset())
	{
		SplatAsset = GaussianSplatComponent->GetSplatAsset();
	}

	if (GaussianSplatComponent)
	{
		GaussianSplatComponent->SetSplatAsset(SplatAsset);
		GaussianSplatComponent->CollisionMode = CollisionMode;
		GaussianSplatComponent->AutoCollisionMaxSamples = AutoCollisionMaxSamples;
		GaussianSplatComponent->AutoCollisionSliceCount = AutoCollisionSliceCount;
		GaussianSplatComponent->AutoCollisionMaxHullVertices = AutoCollisionMaxHullVertices;
		GaussianSplatComponent->VoxelCollisionSize = VoxelCollisionSize;
		GaussianSplatComponent->VoxelCollisionMaxSamples = VoxelCollisionMaxSamples;
		GaussianSplatComponent->VoxelCollisionMaxVoxels = VoxelCollisionMaxVoxels;
		GaussianSplatComponent->VoxelCollisionMinPointsPerVoxel = VoxelCollisionMinPointsPerVoxel;
		GaussianSplatComponent->VoxelCollisionMinNeighbors = VoxelCollisionMinNeighbors;
		GaussianSplatComponent->VoxelCollisionOpacityThreshold = VoxelCollisionOpacityThreshold;
		GaussianSplatComponent->bFilterVoxelCollisionIslands = bFilterVoxelCollisionIslands;
		GaussianSplatComponent->VoxelCollisionMaxIslands = VoxelCollisionMaxIslands;
		GaussianSplatComponent->VoxelCollisionMinIslandVoxels = VoxelCollisionMinIslandVoxels;
		GaussianSplatComponent->bMergeAdjacentVoxels = bMergeAdjacentVoxels;
		GaussianSplatComponent->bAutoCollisionBlocks = bAutoCollisionBlocks;
	}
}

void AGaussianSplatActor::UpdateCollisionBounds()
{
	if (CollisionMode == EGaussianSplatCollisionMode::None)
	{
		ClearAutoCollision();
		return;
	}

	if (CollisionMode == EGaussianSplatCollisionMode::BoundsBox)
	{
		RebuildAutoCollision();
		return;
	}

	RestoreCachedAutoCollision();
}

bool AGaussianSplatActor::RestoreCachedAutoCollision()
{
	if (!CollisionComponent ||
		CachedAutoCollisionMode != CollisionMode ||
		CachedAutoCollisionHulls.Num() == 0 ||
		!CachedAutoCollisionBounds.IsValid)
	{
		return false;
	}

	TArray<TArray<FVector>> Hulls;
	Hulls.Reserve(CachedAutoCollisionHulls.Num());
	for (const FGaussianSplatCollisionHull& CachedHull : CachedAutoCollisionHulls)
	{
		if (CachedHull.Vertices.Num() >= 4)
		{
			Hulls.Add(CachedHull.Vertices);
		}
	}

	if (Hulls.Num() == 0)
	{
		return false;
	}

	CollisionComponent->SetConvexHulls(Hulls, CachedAutoCollisionBounds, bAutoCollisionBlocks);
	return true;
}

void AGaussianSplatActor::RebuildAutoCollision()
{
	if (!GaussianSplatComponent || !CollisionComponent)
	{
		return;
	}

	UGaussianSplatAsset* Asset = GaussianSplatComponent->GetSplatAsset();
	if (CollisionMode == EGaussianSplatCollisionMode::None || !Asset || !Asset->IsValid())
	{
		ClearAutoCollision();
		return;
	}

	const FBox LocalBounds = Asset->GetBounds();
	if (CollisionMode == EGaussianSplatCollisionMode::BoundsBox)
	{
		const FVector Min = LocalBounds.Min;
		const FVector Max = LocalBounds.Max;
		TArray<TArray<FVector>> Hulls;
		TArray<FVector>& Hull = Hulls.AddDefaulted_GetRef();
		Hull = {
			FVector(Min.X, Min.Y, Min.Z), FVector(Max.X, Min.Y, Min.Z), FVector(Max.X, Max.Y, Min.Z), FVector(Min.X, Max.Y, Min.Z),
			FVector(Min.X, Min.Y, Max.Z), FVector(Max.X, Min.Y, Max.Z), FVector(Max.X, Max.Y, Max.Z), FVector(Min.X, Max.Y, Max.Z)
		};
		CacheAutoCollision(Hulls, LocalBounds);
		CollisionComponent->SetConvexHulls(Hulls, LocalBounds, bAutoCollisionBlocks);
		return;
	}

	if (CollisionMode == EGaussianSplatCollisionMode::ConvexHulls)
	{
		const TArray<FGaussianSplatCollisionHull>& CachedHulls = Asset->GetOrBuildCollisionHulls(
			AutoCollisionMaxSamples,
			AutoCollisionSliceCount,
			AutoCollisionMaxHullVertices);

		TArray<TArray<FVector>> Hulls;
		Hulls.Reserve(CachedHulls.Num());
		for (const FGaussianSplatCollisionHull& CachedHull : CachedHulls)
		{
			Hulls.Add(CachedHull.Vertices);
		}

		CacheAutoCollision(Hulls, LocalBounds);
		CollisionComponent->SetConvexHulls(Hulls, LocalBounds, bAutoCollisionBlocks);
	}
	else if (CollisionMode == EGaussianSplatCollisionMode::VoxelGrid)
	{
		const TArray<TArray<FVector>> Hulls = BuildVoxelCollisionHulls(Asset);
		CacheAutoCollision(Hulls, LocalBounds);
		CollisionComponent->SetConvexHulls(Hulls, LocalBounds, bAutoCollisionBlocks);
	}
}

void AGaussianSplatActor::ClearAutoCollision()
{
	if (CollisionComponent)
	{
		CollisionComponent->ClearCollision();
	}
	ResetCachedAutoCollision();
}

void AGaussianSplatActor::CacheAutoCollision(const TArray<TArray<FVector>>& Hulls, const FBox& LocalBounds)
{
	const int32 OldCachedHullCount = CachedAutoCollisionHulls.Num();
	const EGaussianSplatCollisionMode OldCachedMode = CachedAutoCollisionMode;
	const FBox OldCachedBounds = CachedAutoCollisionBounds;

	CachedAutoCollisionHulls.Reset();
	CachedAutoCollisionHulls.Reserve(Hulls.Num());

	for (const TArray<FVector>& Hull : Hulls)
	{
		if (Hull.Num() < 4)
		{
			continue;
		}

		FGaussianSplatCollisionHull& CachedHull = CachedAutoCollisionHulls.AddDefaulted_GetRef();
		CachedHull.Vertices = Hull;
	}

	CachedAutoCollisionBounds = LocalBounds;
	CachedAutoCollisionBounds.IsValid = CachedAutoCollisionHulls.Num() > 0 && LocalBounds.IsValid;
	CachedAutoCollisionMode = CachedAutoCollisionHulls.Num() > 0 ? CollisionMode : EGaussianSplatCollisionMode::None;

#if WITH_EDITOR
	if (OldCachedHullCount != CachedAutoCollisionHulls.Num() ||
		OldCachedMode != CachedAutoCollisionMode ||
		OldCachedBounds != CachedAutoCollisionBounds)
	{
		MarkPackageDirty();
	}
#endif
}

void AGaussianSplatActor::ResetCachedAutoCollision()
{
	const bool bHadCachedCollision = CachedAutoCollisionHulls.Num() > 0 || CachedAutoCollisionMode != EGaussianSplatCollisionMode::None;
	CachedAutoCollisionHulls.Reset();
	CachedAutoCollisionBounds = FBox(EForceInit::ForceInitToZero);
	CachedAutoCollisionMode = EGaussianSplatCollisionMode::None;

#if WITH_EDITOR
	if (bHadCachedCollision)
	{
		MarkPackageDirty();
	}
#endif
}

TArray<TArray<FVector>> AGaussianSplatActor::BuildVoxelCollisionHulls(UGaussianSplatAsset* Asset) const
{
	TArray<TArray<FVector>> Hulls;
	if (!Asset || !Asset->IsValid())
	{
		return Hulls;
	}

	TArray<FVector> Positions = Asset->GetDecompressedPositions();
	if (Positions.Num() == 0)
	{
		return Hulls;
	}

	const float RequestedVoxelSize = FMath::Max(1.0f, VoxelCollisionSize);
	const int32 MaxSamples = FMath::Clamp(VoxelCollisionMaxSamples, 1, Positions.Num());
	const int32 MaxVoxels = FMath::Max(1, VoxelCollisionMaxVoxels);
	const int32 MinPointsPerVoxel = FMath::Max(1, VoxelCollisionMinPointsPerVoxel);
	const int32 MinNeighbors = FMath::Clamp(VoxelCollisionMinNeighbors, 0, 26);
	const float OpacityThreshold = FMath::Clamp(VoxelCollisionOpacityThreshold, 0.0f, 1.0f);
	const TArray<float> Opacities = Asset->GetDecompressedOpacities();
	const int32 SampleStride = FMath::Max(1, FMath::DivideAndRoundUp(Positions.Num(), MaxSamples));

	static const FIntVector NeighborOffsets6[6] = {
		FIntVector(1, 0, 0), FIntVector(-1, 0, 0),
		FIntVector(0, 1, 0), FIntVector(0, -1, 0),
		FIntVector(0, 0, 1), FIntVector(0, 0, -1)
	};

	const auto CountNeighbors26 = [](const TSet<FIntVector>& Cells, const FIntVector& Cell) -> int32
	{
		int32 NeighborCount = 0;
		for (int32 X = -1; X <= 1; ++X)
		{
			for (int32 Y = -1; Y <= 1; ++Y)
			{
				for (int32 Z = -1; Z <= 1; ++Z)
				{
					if (X == 0 && Y == 0 && Z == 0)
					{
						continue;
					}

					if (Cells.Contains(FIntVector(Cell.X + X, Cell.Y + Y, Cell.Z + Z)))
					{
						++NeighborCount;
					}
				}
			}
		}
		return NeighborCount;
	};

	const auto FilterIslands = [this](TSet<FIntVector>& Cells)
	{
		if (!bFilterVoxelCollisionIslands || Cells.Num() == 0)
		{
			return;
		}

		TSet<FIntVector> UnvisitedCells = Cells;
		TArray<TArray<FIntVector>> Islands;

		while (UnvisitedCells.Num() > 0)
		{
			const FIntVector StartCell = *UnvisitedCells.CreateConstIterator();
			UnvisitedCells.Remove(StartCell);

			TArray<FIntVector>& Island = Islands.AddDefaulted_GetRef();
			TArray<FIntVector> Stack;
			Stack.Add(StartCell);

			while (Stack.Num() > 0)
			{
				const FIntVector Cell = Stack.Pop(EAllowShrinking::No);
				Island.Add(Cell);

				for (const FIntVector& Offset : NeighborOffsets6)
				{
					const FIntVector Neighbor(Cell.X + Offset.X, Cell.Y + Offset.Y, Cell.Z + Offset.Z);
					if (UnvisitedCells.Remove(Neighbor) > 0)
					{
						Stack.Add(Neighbor);
					}
				}
			}
		}

		const int32 MinIslandVoxels = FMath::Max(1, VoxelCollisionMinIslandVoxels);
		Islands.RemoveAll([MinIslandVoxels](const TArray<FIntVector>& Island)
		{
			return Island.Num() < MinIslandVoxels;
		});

		Islands.Sort([](const TArray<FIntVector>& A, const TArray<FIntVector>& B)
		{
			return A.Num() > B.Num();
		});

		TSet<FIntVector> FilteredCells;
		const int32 IslandsToKeep = FMath::Min(FMath::Max(1, VoxelCollisionMaxIslands), Islands.Num());
		for (int32 IslandIndex = 0; IslandIndex < IslandsToKeep; ++IslandIndex)
		{
			for (const FIntVector& Cell : Islands[IslandIndex])
			{
				FilteredCells.Add(Cell);
			}
		}

		if (FilteredCells.Num() > 0)
		{
			Cells = MoveTemp(FilteredCells);
		}
	};

	const auto BuildOccupiedCells = [&](float EffectiveVoxelSize) -> TSet<FIntVector>
	{
		TMap<FIntVector, int32> CellCounts;
		CellCounts.Reserve(MaxSamples);

		for (int32 Index = 0; Index < Positions.Num(); ++Index)
		{
			if (SampleStride > 1)
			{
				const uint32 Hash = static_cast<uint32>(Index) * 2654435761u;
				if ((Hash % static_cast<uint32>(SampleStride)) != 0u)
				{
					continue;
				}
			}

			if (Opacities.Num() == Positions.Num() && Opacities[Index] < OpacityThreshold)
			{
				continue;
			}

			const FVector& Position = Positions[Index];
			const FIntVector Cell(
				FMath::FloorToInt(Position.X / EffectiveVoxelSize),
				FMath::FloorToInt(Position.Y / EffectiveVoxelSize),
				FMath::FloorToInt(Position.Z / EffectiveVoxelSize));

			++CellCounts.FindOrAdd(Cell);
		}

		if (CellCounts.Num() == 0)
		{
			return TSet<FIntVector>();
		}

		int32 MaxCellCount = 1;
		for (const TPair<FIntVector, int32>& CellCount : CellCounts)
		{
			MaxCellCount = FMath::Max(MaxCellCount, CellCount.Value);
		}

		const int32 EffectiveMinPoints = FMath::Clamp(MinPointsPerVoxel, 1, MaxCellCount);
		TSet<FIntVector> CandidateCells;
		CandidateCells.Reserve(CellCounts.Num());
		for (const TPair<FIntVector, int32>& CellCount : CellCounts)
		{
			if (CellCount.Value >= EffectiveMinPoints)
			{
				CandidateCells.Add(CellCount.Key);
			}
		}

		if (CandidateCells.Num() == 0)
		{
			for (const TPair<FIntVector, int32>& CellCount : CellCounts)
			{
				CandidateCells.Add(CellCount.Key);
			}
		}

		TSet<FIntVector> OccupiedCells;
		OccupiedCells.Reserve(CandidateCells.Num());
		for (const FIntVector& Cell : CandidateCells)
		{
			if (CountNeighbors26(CandidateCells, Cell) >= MinNeighbors)
			{
				OccupiedCells.Add(Cell);
			}
		}
		if (OccupiedCells.Num() == 0)
		{
			OccupiedCells = MoveTemp(CandidateCells);
		}

		// Fill one-voxel cracks between two occupied cells. This is especially useful for
		// indoor scans where walls and floors are thin splat sheets with small gaps.
		TArray<FIntVector> BridgeCells;
		for (const FIntVector& Cell : OccupiedCells)
		{
			for (const FIntVector& Offset : NeighborOffsets6)
			{
				const FIntVector Gap(Cell.X + Offset.X, Cell.Y + Offset.Y, Cell.Z + Offset.Z);
				const FIntVector Across(Cell.X + Offset.X * 2, Cell.Y + Offset.Y * 2, Cell.Z + Offset.Z * 2);
				if (!OccupiedCells.Contains(Gap) && OccupiedCells.Contains(Across))
				{
					BridgeCells.Add(Gap);
				}
			}
		}
		for (const FIntVector& Cell : BridgeCells)
		{
			OccupiedCells.Add(Cell);
		}

		// Add one voxel of thickness to surfaces so thin floors/walls produce stable blocking.
		// If this overflows the voxel budget, the outer loop will automatically coarsen and rebuild.
		TSet<FIntVector> PaddedCells = OccupiedCells;
		for (const FIntVector& Cell : OccupiedCells)
		{
			for (const FIntVector& Offset : NeighborOffsets6)
			{
				PaddedCells.Add(FIntVector(Cell.X + Offset.X, Cell.Y + Offset.Y, Cell.Z + Offset.Z));
			}
		}
		OccupiedCells = MoveTemp(PaddedCells);

		FilterIslands(OccupiedCells);
		return OccupiedCells;
	};

	float EffectiveVoxelSize = RequestedVoxelSize;
	TSet<FIntVector> OccupiedCells;
	for (int32 Attempt = 0; Attempt < 8; ++Attempt)
	{
		OccupiedCells = BuildOccupiedCells(EffectiveVoxelSize);
		if (OccupiedCells.Num() <= MaxVoxels || OccupiedCells.Num() == 0 || Attempt == 7)
		{
			break;
		}

		const float Ratio = static_cast<float>(OccupiedCells.Num()) / static_cast<float>(MaxVoxels);
		const float Scale = FMath::Clamp(FMath::Sqrt(Ratio), 1.2f, 2.0f);
		EffectiveVoxelSize *= Scale;
	}

	const auto AddBoxHull = [&Hulls, EffectiveVoxelSize](const FIntVector& MinCell, const FIntVector& MaxCell)
	{
		const FVector Min(MinCell.X * EffectiveVoxelSize, MinCell.Y * EffectiveVoxelSize, MinCell.Z * EffectiveVoxelSize);
		const FVector Max((MaxCell.X + 1) * EffectiveVoxelSize, (MaxCell.Y + 1) * EffectiveVoxelSize, (MaxCell.Z + 1) * EffectiveVoxelSize);
		TArray<FVector>& Hull = Hulls.AddDefaulted_GetRef();
		Hull = {
			FVector(Min.X, Min.Y, Min.Z), FVector(Max.X, Min.Y, Min.Z), FVector(Max.X, Max.Y, Min.Z), FVector(Min.X, Max.Y, Min.Z),
			FVector(Min.X, Min.Y, Max.Z), FVector(Max.X, Min.Y, Max.Z), FVector(Max.X, Max.Y, Max.Z), FVector(Min.X, Max.Y, Max.Z)
		};
	};

	if (!bMergeAdjacentVoxels)
	{
		Hulls.Reserve(OccupiedCells.Num());
		for (const FIntVector& Cell : OccupiedCells)
		{
			AddBoxHull(Cell, Cell);
		}
		return Hulls;
	}

	Hulls.Reserve(FMath::Max(1, OccupiedCells.Num() / 4));
	TSet<FIntVector> RemainingCells = MoveTemp(OccupiedCells);

	const auto HasFullRect = [&RemainingCells](const FIntVector& MinCell, const FIntVector& MaxCell) -> bool
	{
		for (int32 X = MinCell.X; X <= MaxCell.X; ++X)
		{
			for (int32 Y = MinCell.Y; Y <= MaxCell.Y; ++Y)
			{
				for (int32 Z = MinCell.Z; Z <= MaxCell.Z; ++Z)
				{
					if (!RemainingCells.Contains(FIntVector(X, Y, Z)))
					{
						return false;
					}
				}
			}
		}
		return true;
	};

	const auto RemoveRect = [&RemainingCells](const FIntVector& MinCell, const FIntVector& MaxCell)
	{
		for (int32 X = MinCell.X; X <= MaxCell.X; ++X)
		{
			for (int32 Y = MinCell.Y; Y <= MaxCell.Y; ++Y)
			{
				for (int32 Z = MinCell.Z; Z <= MaxCell.Z; ++Z)
				{
					RemainingCells.Remove(FIntVector(X, Y, Z));
				}
			}
		}
	};

	while (RemainingCells.Num() > 0)
	{
		const FIntVector StartCell = *RemainingCells.CreateConstIterator();
		FIntVector MinCell = StartCell;
		FIntVector MaxCell = StartCell;

		while (HasFullRect(MinCell, FIntVector(MaxCell.X + 1, MaxCell.Y, MaxCell.Z)))
		{
			++MaxCell.X;
		}

		while (HasFullRect(MinCell, FIntVector(MaxCell.X, MaxCell.Y + 1, MaxCell.Z)))
		{
			++MaxCell.Y;
		}

		while (HasFullRect(MinCell, FIntVector(MaxCell.X, MaxCell.Y, MaxCell.Z + 1)))
		{
			++MaxCell.Z;
		}

		AddBoxHull(MinCell, MaxCell);
		RemoveRect(MinCell, MaxCell);
	}

	return Hulls;
}
