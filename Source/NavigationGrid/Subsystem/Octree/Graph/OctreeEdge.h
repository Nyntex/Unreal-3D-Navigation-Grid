// Copyright (c) 2026, Floyd Seiffert

#pragma once

struct FOctreeNode;

struct FOctreeEdge
{
	TSharedPtr<FOctreeNode> NodeA;
	TSharedPtr<FOctreeNode> NodeB;
	
	bool IsValid() const;
	
	explicit FOctreeEdge(const TSharedPtr<FOctreeNode>& InA, const TSharedPtr<FOctreeNode>& InB)
		: NodeA(InA), NodeB(InB) {};
	
	bool operator==(const FOctreeEdge& Other) const;
};

uint32 GetTypeHash(const FOctreeEdge& Edge);
