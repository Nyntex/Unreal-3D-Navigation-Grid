// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PathfindingOctree.h"

class FAsyncPathfindingOctree;
struct FAsyncPathfindingOctreeThread;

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
	
	void Draw(const EOctreeDrawType DrawType, const UWorld* World, const FColor& InitialColor);
	
protected:
	bool CheckIsValid() const;
	
	bool bIsRunning = false;
	int32 StopCode = 0;
	
	TUniquePtr<FPathfindingOctree> Octree;
	
	FCriticalSection EntryLock;
	TArray<TSharedPtr<FOctreeEntry>> PendingAddEntries;
	TArray<uint32> PendingRemoveEntries;
	TArray<TTuple<uint32, FVector>> PendingUpdateEntries;
};

struct FAsyncPathfindingOctreeThread
{
	TUniquePtr<FRunnableThread> Thread = nullptr;
	TSharedPtr<FAsyncPathfindingOctree> AsyncOctree = nullptr;
};