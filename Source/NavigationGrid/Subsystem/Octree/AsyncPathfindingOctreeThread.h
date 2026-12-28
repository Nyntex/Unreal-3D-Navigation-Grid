// Fill out your copyright notice in the Description page of Project Settings.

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
