// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavigationGrid/Subsystem/Octree/OctreeNode.h"

struct FOctreeNode;
struct FOctreeGraphEdge;

struct FOctreeGraphNode
{
	//static uint32 NextID;
	TArray<TSharedPtr<FOctreeGraphEdge>> Edges;
	const FOctreeNode* Origin;
	uint32 ID = 0;
	
	//for pathfinding
	float gCost = 0.f;
	float hCost = FLT_MAX;
	float fCost = FLT_MAX;
	const FOctreeNode* ParentNode = nullptr;
	
	FOctreeGraphNode(const FOctreeNode& InOrigin)
		: Origin(&InOrigin), ID(InOrigin.ID)
	{
	};
	
	FOctreeGraphNode(const FOctreeGraphNode& Other)
		: Edges(Other.Edges), Origin(Other.Origin), ID(Other.ID), 
	gCost(Other.gCost), hCost(Other.hCost), fCost(Other.fCost), 
	ParentNode(Other.ParentNode)
	{
	};
	
	bool IsValid() const
	{
		return Origin != nullptr &&
			Origin->ID == ID;
	}
	
	FOctreeGraphNode& operator=(const FOctreeGraphNode& Other)
	{
		if (this == &Other)
		{
			return *this;
		}
		
		Edges = Other.Edges;
		Origin = Other.Origin;
		ID = Other.ID;
		gCost = Other.gCost;
		hCost = Other.hCost;
		fCost = Other.fCost;
		ParentNode = Other.ParentNode;
		return *this;
	}
	
	bool operator==(const FOctreeGraphNode& A) const
	{
		return ID == A.ID;
	}
	
	//"Is better" operator
	bool operator>(const FOctreeGraphNode& Other) const
	{
		return fCost < Other.fCost;
	}
	
	//"is worse" operator
	bool operator<(const FOctreeGraphNode& Other) const
	{
		return fCost > Other.fCost;
	}
};

uint32 GetTypeHash(const FOctreeGraphNode& Node);
