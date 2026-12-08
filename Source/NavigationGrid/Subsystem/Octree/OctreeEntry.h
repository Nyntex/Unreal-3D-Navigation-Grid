// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

struct FOctreeEntry
{
	int32 EntryID;
	FVector Position;
	FBox Bounds {};
	TObjectPtr<AActor> Actor = nullptr;
	
	TArray<uint32> OwningNodesIDs;
	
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
