// Fill out your copyright notice in the Description page of Project Settings.


#include "PathfindingOctree.h"

FPathfindingOctree::FPathfindingOctree(const FBox& InBounds, float InBoxMinSize)
	: Bounds(InBounds)
{
	FVector Extent = Bounds.GetExtent();
	int32 NodeCount = static_cast<int32>(Extent.X / InBoxMinSize);
	++NodeCount;
	BoxMinSize = Extent.X / NodeCount;
	Root = MakeShared<FOctreeNode>();
	Root->Bounds = Bounds;
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Insert(int32 ID, const FVector& Position)
{
	Root->Insert(ID, Position, Bounds, BoxMinSize);
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Remove(int32 ID)
{
	Root->Remove(ID);
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Update(int32 ID, const FVector& NewPosition)
{
	Remove(ID);
	Insert(ID, NewPosition);
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::QueryRadius(const FVector& Center, float Radius, TArray<int32>& OutIDs) const
{
	const float RadiusSq = Radius * Radius;
	Root->QueryRadius(Center, RadiusSq, Bounds, OutIDs);
	GetTypeHash(Center);
}

FOctreeNode* FPathfindingOctree::GetNodeFromLocation(const FVector& Location) const
{
	return Root->GetNodeFromLocation(Location);
}

FVector FPathfindingOctree::FindID(int32 ID)
{
	TTuple<TSharedPtr<FOctreeNode>, FOctreeEntry> Entry;
	if (!Root->FindID(ID, Entry))
	{
		return FVector::ZeroVector;
	}
	
	return Entry.Value.Position;
}

void FPathfindingOctree::Clear()
{
	Root.Reset();
	Root = MakeShared<FOctreeNode>();
	Root->Bounds = Bounds;
	
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Resize(const FBox& NewBounds, float NewBoxMinSize)
{
	TArray<FOctreeEntry> AllEntries = GetAllEntries();
	
	Root.Reset();
	Root = MakeShared<FOctreeNode>();
	Root->Bounds = NewBounds;
	Bounds = NewBounds;
	BoxMinSize = NewBoxMinSize;
	
	for (const FOctreeEntry& Entry : AllEntries)
	{
		Root->Insert(Entry.ID, Entry.Position, Bounds, BoxMinSize);
	}
	
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::DrawAll(UWorld* World, const FOctreeNode& Node, const FColor& DrawColor)
{
	if (!IsValid(World))
	{
		return;
	}
	
	DrawGraph(World, DrawColor);
	DrawNodes(World, Node, DrawColor);
}

void FPathfindingOctree::DrawGraph(UWorld* World, const FColor& DrawColor)
{
	FLinearColor HSV = FLinearColor(DrawColor).LinearRGBToHSV();
	FColor NewDrawColor = DrawColor;
	for (const TSharedPtr<FOctreeGraphEdge>& Edge : Graph.Edges)
	{
		if (!Edge.IsValid())
		{
			continue;
		}
		
		DrawDebugLine(World, 
			Edge->NodeA->Origin.Bounds.GetCenter(), 
			Edge->NodeB->Origin.Bounds.GetCenter(), 
			NewDrawColor, true);
		
		HSV.R += 3;
		NewDrawColor = HSV.HSVToLinearRGB().ToFColor(true);
	}
}

void FPathfindingOctree::DrawNodes(UWorld* World, const FOctreeNode& Node, const FColor& DrawColor)
{
	if (!Node.HasChildren())
	{
		DrawDebugBox(World, Node.Bounds.GetCenter(), Node.Bounds.GetExtent() - FVector(1,1,1), 
			Node.Entries.IsEmpty() ? DrawColor : FColor::Red, 
			true);
		
		return;
	}
	
	FLinearColor HSV = FLinearColor(DrawColor).LinearRGBToHSV();
	HSV.R += 25;
	
	FColor NewDrawColor = HSV.HSVToLinearRGB().ToFColor(true);
	for (const TSharedPtr<FOctreeNode>& Child : Node.Children)
	{
		if (!Child.IsValid())
		{
			continue;
		}
		
		DrawNodes(World, *Child, NewDrawColor);
	}
}

void FPathfindingOctree::DrawBlockedNodes(UWorld* World, const FOctreeNode& Node, const FColor& DrawColor)
{
	if (!Node.HasChildren() && !Node.Entries.IsEmpty())
	{
		DrawDebugBox(World, Node.Bounds.GetCenter(), Node.Bounds.GetExtent() - FVector(6,6,6), 
			DrawColor, true);
		return;
	}
	
	for (const TSharedPtr<FOctreeNode>& Child : Node.Children)
	{
		if (!Child.IsValid())
		{
			continue;
		}
		
		DrawBlockedNodes(World, *Child, DrawColor);
	}
}

TArray<FOctreeEntry> FPathfindingOctree::GetAllEntries()
{
	return Root->GetAllEntries();
}

void FPathfindingOctree::UpdateEmptyNodesAndEdges(FOctreeNode& Node, bool Init)
{
	if (Init)
	{
		EmptyNodes.Empty();
		Graph = FOctreeGraph();
	}
	
	if (!Node.HasChildren() && Node.Entries.IsEmpty())
	{
		EmptyNodes.Add(&Node);
		Graph.AddNode(Node);
		return;
	}
	
	if (!Node.HasChildren())
	{
		BlockedNodes.Add(&Node);
		return;
	}
	
	for (int32 i = 0; i < 8; ++i)
	{
		UpdateEmptyNodesAndEdges(*Node.Children[i]);
	}
	
	for (int32 i = 0; i < 8; ++i)
	{
		for (int32 j = i+1; j < 8; ++j)
		{
			Graph.AddEdge(*Node.Children[i], *Node.Children[j]);
		}
	}
	
	if (Init)
	{
		for (const FOctreeNode* EmptyNode : EmptyNodes)
		{
			if (!EmptyNode)
			{
				continue;
			}
			
			for (const FOctreeNode* OtherEmptyNode : EmptyNodes)
			{
				if (!OtherEmptyNode ||
					EmptyNode->ID == OtherEmptyNode->ID)
				{
					continue;
				}
				
				if (EmptyNode->CollisionBounds.Intersect(OtherEmptyNode->CollisionBounds))
				{
					Graph.AddEdge(*EmptyNode, *OtherEmptyNode);
				}
			}
		}
	}
}
