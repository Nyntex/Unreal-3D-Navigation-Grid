// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavNode.h"
#include "Grid.generated.h"

USTRUCT(BlueprintType, Blueprintable)
struct F_ZLayer
{
	GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly)
	TArray<FNavNode> zLayer = TArray<FNavNode>();

	FNavNode& operator[](int32 i)
	{
		return zLayer[i];
	}

	const FNavNode& operator[](int32 i) const
	{
		return zLayer[i];
	}

	int Num() const
	{
		return zLayer.Num();
	}
	
	bool IsEmpty() const
	{
		return zLayer.IsEmpty();
	}
};


USTRUCT(BlueprintType, Blueprintable)
struct F_YLayer
{
	GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly)
	TArray<F_ZLayer> yLayer = TArray<F_ZLayer>();

	F_ZLayer& operator[](int32 i)
	{
		return yLayer[i];
	}

	const F_ZLayer& operator[](int32 i) const
	{
		return yLayer[i];
	}

	int Num() const
	{
		return yLayer.Num();
	}
	
	bool IsEmpty() const
	{
		return yLayer.IsEmpty();
	}
};