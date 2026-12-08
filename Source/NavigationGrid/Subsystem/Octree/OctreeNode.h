// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "OctreeEntry.h"

struct FOctreeNode
{
	//this is either empty or filled with at least 8 entries to 
	//resemble a filled node
	TArray<FOctreeEntry> Entries;
	TSharedPtr<FOctreeNode> Children[8];
	FBox Bounds;
	FBox CollisionBounds;
	float MinEdgeSize = 0;
	
	static uint32 NextID;
	uint32 ID;

	explicit FOctreeNode(const FBox& Bounds, const FBox& CollisionBounds, float MinEdgeSize = 100.f)
		: Bounds(Bounds), CollisionBounds(CollisionBounds), MinEdgeSize(MinEdgeSize)
	{
		ID = NextID++;
	}
	
	bool HasChildren() const;
	void Insert(int32 InsertID, const FVector& Position);
	void Insert(const FOctreeEntry& Entry);
	bool Remove(int32 RemoveID);
	void QueryRadius(const FVector& Center, float RadiusSq, const FBox& NodeBounds, TArray<int32>& OutIDs) const;
	bool FindID(int32 FindID, TTuple<TSharedPtr<FOctreeNode>, FOctreeEntry>& OutEntry);
	TArray<FOctreeEntry> GetAllEntries();
	TArray<TSharedPtr<FOctreeNode>> GetEmptyNodes();

	bool operator==(const FOctreeNode& Other) const;
	FOctreeNode* GetNodeFromLocation(const FVector& Position);

protected:
	void Subdivide();
	void TryCollapse();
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
