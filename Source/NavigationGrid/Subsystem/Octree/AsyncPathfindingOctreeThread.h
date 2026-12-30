// Copyright (c) 2026, Floyd Seiffert

#pragma once

class FAsyncPathfindingOctree;

struct FAsyncPathfindingOctreeThread
{
	FAsyncPathfindingOctreeThread() {};
	FAsyncPathfindingOctreeThread(TUniquePtr<FRunnableThread>&& InThread, const TSharedPtr<FAsyncPathfindingOctree>& InOctree);
	~FAsyncPathfindingOctreeThread();
	
	TUniquePtr<FRunnableThread> Thread = nullptr;
	TSharedPtr<FAsyncPathfindingOctree> AsyncOctree = nullptr;
	
	FAsyncPathfindingOctreeThread& operator=(FAsyncPathfindingOctreeThread InAsyncOctreeThread);
};
