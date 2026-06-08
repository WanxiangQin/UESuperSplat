// Copyright Epic Games, Inc. All Rights Reserved.

#include "GaussianSplatThumbnailRenderer.h"
#include "GaussianSplatAsset.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"

void UGaussianSplatThumbnailRenderer::Draw(
	UObject* Object,
	int32 X, int32 Y,
	uint32 Width, uint32 Height,
	FRenderTarget* /*RenderTarget*/,
	FCanvas* Canvas,
	bool /*bAdditionalViewFamily*/)
{
	UGaussianSplatAsset* Asset = Cast<UGaussianSplatAsset>(Object);
	if (!IsValid(Asset)) return;

	FCanvasTileItem TileItem(
		FVector2D(X, Y),
		FVector2D(Width, Height),
		FLinearColor(0.18f, 0.08f, 0.35f, 1.0f));

	TileItem.BlendMode = SE_BLEND_Opaque;
	Canvas->DrawItem(TileItem);
}

bool UGaussianSplatThumbnailRenderer::CanVisualizeAsset(UObject* Object)
{
	UGaussianSplatAsset* Asset = Cast<UGaussianSplatAsset>(Object);
	return IsValid(Asset);
}
