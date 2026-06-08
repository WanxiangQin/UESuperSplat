// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatShaders.h"
#include "ShaderParameterUtils.h"
#include "RHIStaticStates.h"

// Implement global shaders
IMPLEMENT_GLOBAL_SHADER(FGaussianSplatCalcViewDataCS, "/Plugin/UESuperSplat/Private/CalcViewData.usf", "MainCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FGaussianSplatCalcDistancesCS, "/Plugin/UESuperSplat/Private/CalcDistances.usf", "MainCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FGaussianSplatVS, "/Plugin/UESuperSplat/Private/GaussianSplatRendering.usf", "MainVS", SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FGaussianSplatPS, "/Plugin/UESuperSplat/Private/GaussianSplatRendering.usf", "MainPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FGaussianSplatCompositeVS, "/Plugin/UESuperSplat/Private/GaussianSplatComposite.usf", "MainVS", SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FGaussianSplatCompositePS, "/Plugin/UESuperSplat/Private/GaussianSplatComposite.usf", "MainPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FRadixSortCountCS, "/Plugin/UESuperSplat/Private/RadixSort.usf", "CountCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FRadixSortPrefixSumCS, "/Plugin/UESuperSplat/Private/RadixSort.usf", "PrefixSumCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FRadixSortDigitPrefixSumCS, "/Plugin/UESuperSplat/Private/RadixSort.usf", "DigitPrefixSumCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FRadixSortScatterCS, "/Plugin/UESuperSplat/Private/RadixSort.usf", "ScatterCS", SF_Compute);

// Cluster culling shaders
IMPLEMENT_GLOBAL_SHADER(FClusterCullingResetCS, "/Plugin/UESuperSplat/Private/ClusterCulling.usf", "ResetCounterCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FClusterCullingCS, "/Plugin/UESuperSplat/Private/ClusterCulling.usf", "MainCS", SF_Compute);

// Splat compaction shaders (GPU-driven work reduction)
IMPLEMENT_GLOBAL_SHADER(FCompactSplatsCS, "/Plugin/UESuperSplat/Private/CompactSplats.usf", "MainCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FPrepareIndirectArgsCS, "/Plugin/UESuperSplat/Private/PrepareIndirectArgs.usf", "MainCS", SF_Compute);

// NOTE: GPU-driven LOD shaders removed in unified approach
// LOD splats are now processed by CalcViewData.usf using the same buffers as original splats

// Global accumulator + compaction prefix-sum shaders
IMPLEMENT_GLOBAL_SHADER(FGatherVisibleCountsCS,     "/Plugin/UESuperSplat/Private/GlobalAccumulatorPrefixSum.usf", "MainCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FPrefixSumVisibleCountsCS,  "/Plugin/UESuperSplat/Private/GlobalAccumulatorPrefixSum.usf", "MainCS", SF_Compute);
