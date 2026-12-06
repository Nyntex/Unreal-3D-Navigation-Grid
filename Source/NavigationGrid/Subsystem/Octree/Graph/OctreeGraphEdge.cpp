// Fill out your copyright notice in the Description page of Project Settings.


#include "OctreeGraphEdge.h"

#include "OctreeGraphNode.h"

bool FOctreeGraphEdge::operator==(const FOctreeGraphEdge& Other) const
{
	if (!NodeA.IsValid() || !NodeB.IsValid() || 
		!Other.NodeA.IsValid() || !Other.NodeB.IsValid())
	{
		return false;
	}
	
	return (*NodeA == *Other.NodeA && *NodeB == *Other.NodeB) ||
		(*NodeA == *Other.NodeB && *NodeB == *Other.NodeA);
}

uint32 GetTypeHash(const FOctreeGraphEdge& Edge)
{
	return Edge.NodeA->ID ^ Edge.NodeB->ID;
}
