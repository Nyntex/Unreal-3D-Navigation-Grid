// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavigationGrid/NavigationGrid.h"

struct FPathfindingOctree;
struct FOctreeEdge;
struct FOctreeEntry;

struct FOctreeNode
{
	//this is either empty or filled with at least 8 entries to 
	//resemble a filled node
	TArray<TSharedPtr<FOctreeEntry>> Entries;
	TSharedPtr<FOctreeNode> Children[8];
	FBox Bounds;
	FBox CollisionBounds;
	float MinEdgeSize = 0;
	
	FPathfindingOctree* OwningOctree = nullptr;
	
	static uint32 NextID;
	uint32 ID;
	
	TArray<TSharedPtr<FOctreeEdge>> Edges;
	float gCost = 0.f;
	float hCost = FLT_MAX;
	float fCost = FLT_MAX;
	uint32 ParentID = 0;
	//const FOctreeNode* ParentNode = nullptr;

	explicit FOctreeNode(const FBox& Bounds, const FBox& CollisionBounds, FPathfindingOctree* InOctree, float MinEdgeSize = 100.f)
		: Bounds(Bounds), CollisionBounds(CollisionBounds), MinEdgeSize(MinEdgeSize), OwningOctree(InOctree)
	{
		if (!OwningOctree)
		{
			UE_LOG(LogPathfindOctree, Error, TEXT("[%s] - Input Octree is NULL"), TEXT(__FUNCTION__));
		}
		
		ID = NextID++;
	}
	
	bool HasChildren() const;
	void Insert(uint32 InsertID, const FVector& Position);
	void Insert(const TSharedPtr<FOctreeEntry>& Entry);
	bool Remove(uint32 RemoveID);
	void QueryRadius(const FVector& Center, float RadiusSq, const FBox& NodeBounds, TArray<uint32>& OutIDs) const;
	bool FindID(int32 FindID, TTuple<TSharedPtr<FOctreeNode>, TSharedPtr<FOctreeEntry>>& OutEntry);
	TArray<TSharedPtr<FOctreeEntry>> GetAllEntries();
	TArray<TSharedPtr<FOctreeNode>> GetEmptyNodes();

	bool operator==(const FOctreeNode& Other) const;
	FOctreeNode* GetNodeFromLocation(const FVector& Position);
	
	//compare operator override for std::priority_queue
	
	//"is better" operator
	bool operator>(const FOctreeNode& Other) const
	{
		return fCost < Other.fCost;
	}
	
	//"is worse" operator
	bool operator<(const FOctreeNode& Other) const
	{
		return fCost > Other.fCost;
	}
	
protected:
	bool TrySubdivide();
	bool TryCollapse();
	int32 GetAmountOfChildrenWithEntries() const;
	bool AllChildrenHaveEntries() const;
	bool IsPositionInBounds(const FVector& Position) const;
	bool IsBoundsSmallestPossible() const;
	static int32 GetChildIndex(const FVector& Position, const FBox& NodeBounds);
	static bool DoesEntryIntersectBounds(const FOctreeEntry& Entry, const FBox& NodeBounds);
	static FBox GetChildBounds(int32 Quadrant, const FBox& NodeBounds);
	static bool BoundsIntersectsSphere(const FBox& Box, const FVector& Center, float RadiusSq);
};

uint32 GetTypeHash(const FOctreeNode& Node);
