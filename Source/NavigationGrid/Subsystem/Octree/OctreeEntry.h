// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

struct FPathfindingOctree;

struct FOctreeEntry
{
	uint32 EntryID;
	FVector Position;
	FPathfindingOctree* OwningOctree;
	
	FBox Bounds {};
	TObjectPtr<AActor> Actor = nullptr;
	
	TArray<uint32> OwningNodesIDs;
	
	FOctreeEntry(const uint32 InID, const FVector& InPosition, FPathfindingOctree* InOwningOctree)
		: EntryID(InID), Position(InPosition), OwningOctree(InOwningOctree)
	{};
	
	FOctreeEntry(const uint32 InID, const FBox& InBounds, FPathfindingOctree* InOwningOctree)
		: EntryID(InID), Position(InBounds.GetCenter()), OwningOctree(InOwningOctree), Bounds(InBounds)
	{};
	
	~FOctreeEntry()
	{
		Actor = nullptr;
		OwningNodesIDs.Empty();
	}
	
	bool UsesBounds() const
	{
		return Bounds.IsValid || IsValid(Actor);
	}
};
