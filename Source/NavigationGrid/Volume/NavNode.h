// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavNode.generated.h"

/**
 * 
 */
USTRUCT(BlueprintType, Blueprintable)
struct FNavNode
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere)
	int32 X = 0;
	UPROPERTY(VisibleAnywhere)
	int32 Y = 0;
	UPROPERTY(VisibleAnywhere)
	int32 Z = 0;

	UPROPERTY(VisibleAnywhere)
	int32 ParentX = -1;
	UPROPERTY(VisibleAnywhere)
	int32 ParentY = -1;
	UPROPERTY(VisibleAnywhere)
	int32 ParentZ = -1;

	UPROPERTY(VisibleAnywhere)
	bool bBlocked = false;

	UPROPERTY(VisibleAnywhere)
	float gCost = FLT_MAX;
	UPROPERTY(VisibleAnywhere)
	float hCost = FLT_MAX;
	UPROPERTY(VisibleAnywhere)
	float fCost = FLT_MAX;

	UPROPERTY(VisibleAnywhere)
	TArray<FVector> Neighbors = TArray<FVector>();
	
	FVector Pos() const { return FVector(X, Y, Z); }
	FVector ParentPos() const { return FVector(ParentX, ParentY, ParentZ); }
};

//Same Node when they share one position
inline bool operator==(const FNavNode& First, const FNavNode& Second)
{
	if (First.X == Second.X && 
		First.Y == Second.Y && 
		First.Z == Second.Z)
	{
		return true;
	}
	return false;
}

inline bool operator==(const FVector& First, const FNavNode& Second)
{
	if (First.X == Second.X && 
		First.Y == Second.Y && 
		First.Z == Second.Z)
	{
		return true;
	}
	return false;
}

inline bool operator==(const FNavNode& First, const FVector& Second)
{
	if (First.X == Second.X && 
		First.Y == Second.Y && 
		First.Z == Second.Z)
	{
		return true;
	}
	return false;
}

//inverted < operator to see what has lower costs, one is lower when it has greater cost
inline bool operator<(const FNavNode& First, const FNavNode& Second)
{
	return First.fCost > Second.fCost;
}

//inverted > operator to see what has lower costs, one is greater when it has lower cost
inline bool operator>(const FNavNode& First, const FNavNode& Second)
{
	return First.fCost < Second.fCost;
}