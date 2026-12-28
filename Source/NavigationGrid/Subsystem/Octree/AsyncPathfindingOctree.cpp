// Fill out your copyright notice in the Description page of Project Settings.


#include "AsyncPathfindingOctree.h"


FAsyncPathfindingOctree::FAsyncPathfindingOctree(const FBox& InBounds, float InBoxMinSize)
{
	Octree = MakeUnique<FPathfindingOctree>(InBounds, InBoxMinSize);
}

FAsyncPathfindingOctreeThread FAsyncPathfindingOctree::CreateAsyncPathfindingOctree(const FBox& InBounds,
	float InBoxMinSize)
{
	TSharedPtr<FAsyncPathfindingOctree> AsyncPathfindingOctree = MakeShared<FAsyncPathfindingOctree>(InBounds, InBoxMinSize);
	TUniquePtr<FRunnableThread> Thread;
	Thread.Reset(FRunnableThread::Create(AsyncPathfindingOctree.Get(), TEXT("AsyncPathfindingOctree")));
	
	return FAsyncPathfindingOctreeThread(MoveTemp(Thread), AsyncPathfindingOctree);
}

bool FAsyncPathfindingOctree::Init()
{
	return true;
}

uint32 FAsyncPathfindingOctree::Run()
{
	while (bIsRunning)
	{
		if (!CheckIsValid())
		{
			UE_LOG(LogPathfindOctree, Error, TEXT("[%s] - Pathfind Octree became invalid during execution!"), TEXT(__FUNCTION__));
			Stop();
			return 1;
		}
		
		if (!PendingAddEntries.IsEmpty())
		{
			FScopeLock Lock(&EntryLock);
			Octree->BatchInsert(PendingAddEntries);
			PendingAddEntries.Empty();
		}
		else if (!PendingRemoveEntries.IsEmpty())
		{
			FScopeLock Lock(&EntryLock);
			Octree->BatchRemove(PendingRemoveEntries);
			PendingRemoveEntries.Empty();
		}
		else if (!PendingUpdateEntries.IsEmpty())
		{
			FScopeLock Lock(&EntryLock);
			Octree->BatchUpdate(PendingUpdateEntries);
			PendingUpdateEntries.Empty();
		}
	}
	
	return StopCode;
}

void FAsyncPathfindingOctree::Stop()
{
	bIsRunning = false;
}

void FAsyncPathfindingOctree::Exit()
{
}

void FAsyncPathfindingOctree::AddEntries(const TArray<TSharedPtr<FOctreeEntry>>& Entries)
{
	FScopeLock Lock(&EntryLock);
	
	if (!CheckIsValid())
	{
		Stop();
		StopCode = 1;
		return;
	}
	
	PendingAddEntries.Append(Entries);
}

void FAsyncPathfindingOctree::RemoveEntries(const TArray<uint32>& Entries)
{
	FScopeLock Lock(&EntryLock);
	if (!CheckIsValid())
	{
		Stop();
		StopCode = 1;
		return;
	}
	
	PendingRemoveEntries.Append(Entries);
}

void FAsyncPathfindingOctree::UpdateEntries(const TArray<TTuple<uint32, FVector>>& Entries)
{
	FScopeLock Lock(&EntryLock);
	if (!CheckIsValid())
	{
		Stop();
		StopCode = 1;
		return;
	}
	
	PendingUpdateEntries.Append(Entries);
}

void FAsyncPathfindingOctree::Draw(const EOctreeDrawType DrawType, const UWorld* World, const FColor& InitialColor )
{
	FScopeLock Scope(&EntryLock);
	
	if (!CheckIsValid() || 
		!IsValid(World))
	{
		Stop();
		StopCode = 1;
		return;
	}
	
	switch (DrawType)
	{
	case EOctreeDrawType::BlockedNodes:
		Octree->DrawBlockedNodes(World, *Octree->Root, InitialColor);
		break;
	case EOctreeDrawType::Nodes:
		Octree->DrawNodes(World, *Octree->Root, InitialColor);
		break;
	case EOctreeDrawType::Edges:
		Octree->DrawEdges(World, *Octree->Root, InitialColor);
		break;
	case EOctreeDrawType::All:
		Octree->DrawAll(World, *Octree->Root, InitialColor);
		break;
	default:
		break;
	}
}

bool FAsyncPathfindingOctree::CheckIsValid() const
{
	return Octree.IsValid() &&
		Octree->IsOctreeValid();
}


