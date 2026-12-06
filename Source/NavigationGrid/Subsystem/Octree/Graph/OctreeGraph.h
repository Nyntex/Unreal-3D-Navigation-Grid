// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "OctreeGraphEdge.h"
#include "OctreeGraphNode.h"
#include "NavigationGrid/Subsystem/Octree/OctreeNode.h"

struct FOctreeGraph
{
	TMap<uint32, FOctreeNode*> OctreeNodesByID;
	TMap<uint32, TSharedPtr<FOctreeGraphNode>> Nodes;
	TSet<TSharedPtr<FOctreeGraphEdge>> Edges;
	
	//TArray<FOctreeGraphNode&> Path;
	
	void AddNode(FOctreeNode& InNode);
	void AddEdge(const FOctreeNode& InNodeA, const FOctreeNode& InNodeB);
	TSharedPtr<FOctreeGraphNode>* FindNode(const FOctreeNode& Node);
};

uint32 GetTypeHash(const TSharedPtr<FOctreeGraphEdge>& Edge);
