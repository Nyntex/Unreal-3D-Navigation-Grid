// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "OctreeEntry.h"
#include "OctreeNode.h"
#include "Graph/OctreeGraph.h"

/** 
 * a special type of octree that, instead of branching 
 * when a certain number of items are reached, branches
 * up to its minimum desired size as it is used for pathfinding
 * and collapses if all children are blocked.
 * 
 * Each entry resembles a collider.
 * 
 * Entries should be added in a way that a minimum sized node is either 
 * blocked or not while any other node with no item is free for pathfind.
 * Therefore, any entry will be normalized to fit into the min length size, 
 * truncating when necessary.
 * 
 * a smaller BoxMinSize allows for finer movement for potentially worse performance
 */
struct FPathfindingOctree
{
	//Box size will be normalized based on input band bounds
	FPathfindingOctree() = delete;
	explicit FPathfindingOctree(const FBox& InBounds, float InBoxMinSize);
	
	void Insert(int32 ID, const FVector& Position);
	void Remove(int32 ID);
	void Update(int32 ID, const FVector& NewPosition);
	void QueryRadius(const FVector& Center, float Radius, TArray<int32>& OutIDs) const;
	FOctreeNode* GetNodeFromLocation(const FVector& Location) const;
	FVector FindID(int32 ID);
	void Clear();

	void Resize(const FBox& NewBounds, float NewBoxMinSize);
	
	void DrawAll(UWorld* World, const FOctreeNode& Node, const FColor& DrawColor);
	void DrawGraph(UWorld* World, const FColor& DrawColor);
	void DrawNodes(UWorld* World, const FOctreeNode& Node, const FColor& DrawColor);
	void DrawBlockedNodes(UWorld* World, const FOctreeNode& Node, const FColor& DrawColor);
protected:
	
	TArray<FOctreeEntry> GetAllEntries();
	void UpdateEmptyNodesAndEdges(FOctreeNode& Node, bool Init = false);
	
public:
	TArray<FOctreeNode*> EmptyNodes;
	TArray<FOctreeNode*> BlockedNodes;
	TSharedPtr<FOctreeNode> Root;
	FOctreeGraph Graph;
	
	FBox Bounds;
	float BoxMinSize;
};