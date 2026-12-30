// Copyright (c) 2026, Floyd Seiffert


#include "AsyncPathfindingOctreeThread.h"

FAsyncPathfindingOctreeThread::FAsyncPathfindingOctreeThread(TUniquePtr<FRunnableThread>&& InThread,
	const TSharedPtr<FAsyncPathfindingOctree>& InOctree)
		: Thread(MoveTemp(InThread)), AsyncOctree(InOctree)
{
}

FAsyncPathfindingOctreeThread::~FAsyncPathfindingOctreeThread()
{
	if (Thread.IsValid())
	{
		Thread->Kill(true);
	}
	Thread = nullptr;
	AsyncOctree = nullptr;
}

FAsyncPathfindingOctreeThread& FAsyncPathfindingOctreeThread::operator=(
	FAsyncPathfindingOctreeThread InAsyncOctreeThread)
{
	if (Thread.IsValid())
	{
		Thread->Kill(true);
	}
	Thread = MoveTemp(InAsyncOctreeThread.Thread);
	AsyncOctree = InAsyncOctreeThread.AsyncOctree;
	
	return *this;
}
