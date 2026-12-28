// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "Graph/OctreeGraph.h"
#include "NavigationGrid/Subsystem/NavGridWorldSubsystem.h"

struct FOctreeNode;
struct FOctreeEntry;
struct FOctreeEdge;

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
	FPathfindingOctree() = delete;
	//Box size will be normalized based on input minsize and bounds
	explicit FPathfindingOctree(const FBox& InBounds, float InBoxMinSize);
	
	void BatchInsert(const TArray<uint32>& InIDs, const TArray<FVector>& Positions);
	void BatchInsert(const TArray<TSharedPtr<FOctreeEntry>>& Entries);
	void Insert(uint32 ID, const FVector& Position);
	void Insert(const TSharedPtr<FOctreeEntry>& Entry);
	void BatchRemove(const TArray<uint32>& IDs);
	void Remove(uint32 ID);
	void BatchUpdate(const TArray<TTuple<uint32, FVector>>& Updates);
	void Update(uint32 ID, const FVector& NewPosition);
	void QueryRadius(const FVector& Center, float Radius, TArray<uint32>& OutIDs) const;
	FOctreeNode* GetNodeFromLocation(const FVector& Location) const;
	FOctreeEntry* FindID(uint32 ID);
	void Clear();

	void Resize(const FBox& NewBounds, float NewBoxMinSize);
	
	void DrawAll(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const;
	void DrawEdges(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const;
	void DrawNodes(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const;
	void DrawBlockedNodes(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const;
	
	TArray<FVector> FindPath(const FVector& StartPosition, const FVector& GoalPosition);
	bool IsOctreeValid() const;

protected:
	
	TArray<FVector> FindPath(const FOctreeNode& StartNode, const FOctreeNode& GoalNode);
	static TArray<FVector> BacktrackPath(const TMap<uint32, FOctreeNode>& NodeMap, const FOctreeNode& GoalNode);
	static float CalculateHeuristicDistance(const FOctreeNode& StartNode, const FOctreeNode& GoalNode);
	
	void AddEdge(const FOctreeNode& InNodeA, const FOctreeNode& InNodeB);
	void ClearEdgesFor(const FOctreeNode& InNode);
	
	TArray<TSharedPtr<FOctreeEntry>> GetAllEntries();
	void RecalculateEmptyNodesAndEdges(FOctreeNode& Node, bool Init = false);
	void UpdateEmptyNodeEdges();

	void MakeRequiredUpdates();
	void RemoveNodesWithEntriesAndChildren(TArray<TSharedPtr<FOctreeNode>>& RequiredEdgeUpdates);
	
	static TArray<TSharedPtr<FOctreeNode>> ConvertIDsToNodes(const TMap<uint32, TSharedPtr<FOctreeNode>>& NodesByID, const TSet<uint32>& IDs);
	static TArray<TSharedPtr<FOctreeNode>> AddEdgesOfNodes(const TArray<TSharedPtr<FOctreeNode>>& Nodes);
	
public:
	TArray<FOctreeNode*> EmptyNodes;
	TArray<FOctreeNode*> BlockedNodes;
	TSharedPtr<FOctreeNode> Root;
	
	TMap<uint32, TSharedPtr<FOctreeEntry>> EntriesByID;
	TMap<uint32, TSharedPtr<FOctreeNode>> NodesByID;
	TSet<TSharedPtr<FOctreeEdge>> Edges;
	
	TSet<uint32> NodesThatRequireEdgeUpdate;
	
	//FOctreeGraph Graph;
	
	FBox Bounds;
	float BoxMinSize;

	friend class FAsyncPathfindingOctree;
};