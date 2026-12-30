// Copyright (c) 2026, Floyd Seiffert


#include "AsyncPathfindingOctree.h"

#include "NavigationGrid/NavigationGrid.h"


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
		
		CopyPendingEntries();
		
		if (InternalPendingResizeBounds.IsValid)
		{
			FScopeLock Lock(&CalculationLock);
			Octree->Resize(InternalPendingResizeBounds, Octree->BoxMinSize);
			InternalPendingResizeBounds = FBox();
		}
		
		FScopeLock Lock(&CalculationLock);
		if (!InternalPendingAddEntries.IsEmpty())
		{
			//not adding all at once ensures we can grab the calculation lock in between cycles for other stuff
			TArray<TSharedPtr<FOctreeEntry>> ToInsert;
			//TODO: Remove hardcoded value
			ToInsert.Reserve(10);
			int Inserted = 0;
			for (int32 i = InternalPendingAddEntries.Num() - 1; i >= 0 && Inserted <= 10; --i)
			{
				++Inserted;
				ToInsert.Add(InternalPendingAddEntries.Pop());
			}
			Octree->BatchInsert(ToInsert);
		}
		else if (!InternalPendingRemoveEntries.IsEmpty())
		{
			Octree->BatchRemove(InternalPendingRemoveEntries);
			InternalPendingRemoveEntries.Empty();
		}
		else if (!InternalPendingUpdateEntries.IsEmpty())
		{
			//not updating all at once, same reason as before
			TArray<TTuple<uint32, FVector>> ToUpdate;
			//TODO: Remove hardcoded value
			ToUpdate.Reserve(10);
			int Inserted = 0;
			for (int32 i = InternalPendingUpdateEntries.Num() - 1; i >= 0 && Inserted <= 10; --i)
			{
				++Inserted;
				ToUpdate.Add(InternalPendingUpdateEntries.Pop());
			}
			Octree->BatchUpdate(InternalPendingUpdateEntries);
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

void FAsyncPathfindingOctree::Resize(const FBox& NewBounds)
{
	FScopeLock Lock(&EntryLock);
	
	PendingResizeBounds = NewBounds;
}

TArray<FVector> FAsyncPathfindingOctree::FindPath(const FVector& StartPos, const FVector& GoalPos)
{
	FScopeLock Scope(&CalculationLock);
	
	if (!CheckIsValid())
	{
		Stop();
		StopCode = 1;
		return {};
	}
	
	return Octree->FindPath(StartPos, GoalPos);
}

void FAsyncPathfindingOctree::Draw(const EOctreeDrawType DrawType, const UWorld* World, const FColor& InitialColor )
{
	FScopeLock Scope(&CalculationLock);
	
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

void FAsyncPathfindingOctree::CopyPendingEntries()
{
	FScopeLock Lock(&EntryLock);
	
	InternalPendingAddEntries.Append(PendingAddEntries);
	PendingAddEntries.Empty();
	
	InternalPendingRemoveEntries.Append(PendingRemoveEntries);
	PendingRemoveEntries.Empty();
	
	InternalPendingUpdateEntries.Append(PendingUpdateEntries);
	PendingUpdateEntries.Empty();
	
	if (PendingResizeBounds.IsValid)
	{
		InternalPendingResizeBounds = PendingResizeBounds;
		PendingResizeBounds = FBox();
	}
}


