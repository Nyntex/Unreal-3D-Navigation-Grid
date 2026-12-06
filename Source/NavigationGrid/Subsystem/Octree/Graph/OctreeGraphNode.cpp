// Fill out your copyright notice in the Description page of Project Settings.


#include "OctreeGraphNode.h"


//uint32 FOctreeGraphNode::NextID = 0;

uint32 GetTypeHash(const FOctreeGraphNode& Node)
{
	return Node.ID;
}
