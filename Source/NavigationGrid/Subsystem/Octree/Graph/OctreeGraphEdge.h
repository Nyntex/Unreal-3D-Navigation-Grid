// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

struct FOctreeGraphNode;

struct FOctreeGraphEdge
{
	TSharedPtr<FOctreeGraphNode> NodeA;
	TSharedPtr<FOctreeGraphNode> NodeB;
	
	explicit FOctreeGraphEdge(TSharedPtr<FOctreeGraphNode>& InA, TSharedPtr<FOctreeGraphNode>& InB)
		: NodeA(InA), NodeB(InB) {};
	
	bool operator==(const FOctreeGraphEdge& Other) const;
};

uint32 GetTypeHash(const FOctreeGraphEdge& Edge);
