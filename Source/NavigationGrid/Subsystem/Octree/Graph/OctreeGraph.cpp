// Fill out your copyright notice in the Description page of Project Settings.


#include "OctreeGraph.h"


// void FOctreeGraph::AddNode(FOctreeNode& InNode)
// {
// 	// if (!Nodes.Contains(InNode.ID))
// 	// {
// 	// 	Nodes.Add(InNode.ID, MakeShared<FOctreeGraphNode>(InNode));
// 	// }
// }
//
// void FOctreeGraph::AddEdge(const FOctreeNode& InNodeA, const FOctreeNode& InNodeB)
// {
// 	TSharedPtr<FOctreeGraphNode>* FoundNodeA = FindNode(InNodeA);
// 	TSharedPtr<FOctreeGraphNode>* FoundNodeB = FindNode(InNodeB);
// 	
// 	if (!FoundNodeA || !FoundNodeB ||
// 		!FoundNodeA->IsValid() || !FoundNodeB->IsValid())
// 	{
// 		return;
// 	}
// 	
// 	TSharedPtr<FOctreeGraphEdge> NewEdge = MakeShared<FOctreeGraphEdge>(*FoundNodeA, *FoundNodeB);
// 	if (!Edges.Contains(NewEdge))
// 	{
// 		Edges.Add(NewEdge);
// 		(*FoundNodeA)->Edges.Add(NewEdge);
// 		(*FoundNodeB)->Edges.Add(NewEdge);
// 	}
// }
//
// TSharedPtr<FOctreeGraphNode>* FOctreeGraph::FindNode(const FOctreeNode& Node)
// {
// 	//return Nodes.Find(Node.ID);
// 	return nullptr;
// }

// uint32 GetTypeHash(const TSharedPtr<FOctreeEdge>& Edge)
// {
// 	if (Edge.IsValid())
// 	{
// 		return GetTypeHash(*Edge.Get());
// 	}
// 	return 0;
// }
