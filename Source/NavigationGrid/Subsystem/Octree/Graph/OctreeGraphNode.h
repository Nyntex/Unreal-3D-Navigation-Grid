// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "OctreeGraphEdge.h"
#include "NavigationGrid/Subsystem/Octree/OctreeNode.h"

struct FOctreeNode;

struct FOctreeGraphNode
{
	//static uint32 NextID;
	TArray<TSharedPtr<FOctreeGraphEdge>> Edges;
	const FOctreeNode& Origin;
	uint32 ID = 0;
	
	//for pathfinding
	float gCost = 0.f;
	float hCost = 0.f;
	float fCost = 0.f;
	FOctreeNode* ParentNode = nullptr;
	
	//FOctreeGraphNode(){};
	FOctreeGraphNode(const FOctreeNode& InOrigin)
		: Origin(InOrigin), ID(InOrigin.ID)
	{
	};
	
	bool operator==(const FOctreeGraphNode& A) const
	{
		return ID == A.ID;
	}
};

uint32 GetTypeHash(const FOctreeGraphNode& Node);
