// Fill out your copyright notice in the Description page of Project Settings.


#include "OctreeEdge.h"

#include "OctreeGraphNode.h"

bool FOctreeEdge::IsValid() const
{
	return NodeA.IsValid() && NodeB.IsValid();
}

bool FOctreeEdge::operator==(const FOctreeEdge& Other) const
{
	if (!NodeA.IsValid() || !NodeB.IsValid() || 
		!Other.NodeA.IsValid() || !Other.NodeB.IsValid())
	{
		return false;
	}
	
	return (*NodeA == *Other.NodeA && *NodeB == *Other.NodeB) ||
		(*NodeA == *Other.NodeB && *NodeB == *Other.NodeA);
}

uint32 GetTypeHash(const FOctreeEdge& Edge)
{
	return Edge.NodeA->ID ^ Edge.NodeB->ID;
}
