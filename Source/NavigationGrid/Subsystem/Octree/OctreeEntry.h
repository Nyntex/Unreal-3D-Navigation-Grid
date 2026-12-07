// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

struct FOctreeEntry
{
	int32 EntryID;
	FVector Position;
	TObjectPtr<AActor> Actor = nullptr;
	
	TArray<uint32> OwningNodesIDs;
};
