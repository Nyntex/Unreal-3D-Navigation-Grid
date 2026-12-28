// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "AsyncPathfindingOctreeThread.h"
#include "PathfindingOctree.h"

enum class EOctreeDrawType : uint8
{
	BlockedNodes,
	Nodes,
	Edges,
	All,
};

class NAVIGATIONGRID_API FAsyncPathfindingOctree : public FRunnable
{
public:
	FAsyncPathfindingOctree(const FBox& InBounds, float InBoxMinSize);
	
	static FAsyncPathfindingOctreeThread CreateAsyncPathfindingOctree(const FBox& InBounds, float InBoxMinSize);
	
	// FRunnable 
	virtual bool Init() override;
	virtual uint32 Run() override;
	virtual void Stop() override;
	virtual void Exit() override;
	// End FRunnable
	
	void AddEntries(const TArray<TSharedPtr<FOctreeEntry>>& Entries);
	void RemoveEntries(const TArray<uint32>& Entries);
	void UpdateEntries(const TArray<TTuple<uint32, FVector>>& Entries);
	void Resize(const FBox& NewBounds);
	
	TArray<FVector> FindPath(const FVector& StartPos, const FVector& GoalPos);
	
	void Draw(const EOctreeDrawType DrawType, const UWorld* World, const FColor& InitialColor);
	
	bool CheckIsValid() const;
	
protected:
	void CopyPendingEntries();
	
	bool bIsRunning = true;
	int32 StopCode = 0;
	
	TUniquePtr<FPathfindingOctree> Octree;
	
	//Ensures only one thread accesses these variables
	FCriticalSection EntryLock;
	TArray<TSharedPtr<FOctreeEntry>> PendingAddEntries;
	TArray<uint32> PendingRemoveEntries;
	TArray<TTuple<uint32, FVector>> PendingUpdateEntries;
	FBox PendingResizeBounds;
	
	//Ensures the Octree is not calculating anything while we access it
	FCriticalSection CalculationLock;
	TArray<TSharedPtr<FOctreeEntry>> InternalPendingAddEntries;
	TArray<uint32> InternalPendingRemoveEntries;
	TArray<TTuple<uint32, FVector>> InternalPendingUpdateEntries;
	FBox InternalPendingResizeBounds;
	
	
	friend class UNavGridWorldSubsystem;
};