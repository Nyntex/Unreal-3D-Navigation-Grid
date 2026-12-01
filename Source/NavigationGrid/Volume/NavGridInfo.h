// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Grid.h"
#include "NavGridInfo.generated.h"

USTRUCT(BlueprintType)
struct FGridInfo
{
	GENERATED_BODY()
	
	FGridInfo(){}
	FGridInfo& operator=(const FGridInfo& Other)
	{
		Nodes = Other.Nodes;
		GridTransform = Other.GridTransform;
		Extents = Other.Extents;
		GridStartPosition = Other.GridStartPosition;
		GridEndPosition = Other.GridEndPosition;
		DistanceBetweenNodes = Other.DistanceBetweenNodes;
		GridPtr = Other.GridPtr;
		bValid = Other.bValid;
		
		return *this;
	}
	
	FGridInfo(const FGridInfo& Other)
		: Nodes(Other.Nodes), GridTransform(Other.GridTransform), Extents(Other.Extents), GridStartPosition(Other.GridStartPosition), 
		GridEndPosition(Other.GridEndPosition), DistanceBetweenNodes(Other.DistanceBetweenNodes), GridPtr(Other.GridPtr), bValid(Other.bValid)
	{}
	
	FGridInfo(const FVector& InNodes, const FTransform& InTransform, const FVector& InExtents, const FVector& InStartPosition, const FVector& InEndPosition, float InDistance, const TArray<F_YLayer>* InGrid)
		: Nodes(InNodes), GridTransform(InTransform), Extents(InExtents), GridStartPosition(InStartPosition), GridEndPosition(InEndPosition), DistanceBetweenNodes(InDistance), GridPtr(InGrid)
	{
		bValid = GridPtr ? true : false;
	}
	
	FVector Nodes = FVector::ZeroVector;
	
	FTransform GridTransform = FTransform::Identity;
	
	FVector Extents = FVector::ZeroVector;
	
	FVector GridStartPosition = FVector::ZeroVector;
	
	FVector GridEndPosition = FVector::ZeroVector;
	
	float DistanceBetweenNodes = 800.f;
	
	const TArray<F_YLayer>* GridPtr = nullptr;
	
	bool bValid = false;
	
	const TArray<F_YLayer>& Grid() const
	{
		ensure(GridPtr);
		
		return *GridPtr;
	}
	
	FVector GetForwardVector() const
	{
		return GridTransform.TransformVectorNoScale(FVector::ForwardVector);
	}
	
	FVector GetRightVector() const
	{
		return GridTransform.TransformVectorNoScale(FVector::RightVector);
	}
	
	FVector GetUpVector() const
	{
		return GridTransform.TransformVectorNoScale(FVector::UpVector);
	}
};
