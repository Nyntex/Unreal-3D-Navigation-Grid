// Fill out your copyright notice in the Description page of Project Settings.


#include "PathfindingOctree.h"

#include <queue>

#include "NavigationGrid/NavigationGrid.h"

FPathfindingOctree::FPathfindingOctree(const FBox& InBounds, float InBoxMinSize)
{
	FVector Extent = InBounds.GetExtent();
	Extent = FVector::OneVector * (FMath::Max3(Extent.X, Extent.Y, Extent.Z));
	Bounds = FBox(InBounds.GetCenter() - Extent, InBounds.GetCenter() + Extent);
	
	int32 NodeCount = static_cast<int32>(Extent.X / InBoxMinSize);
	++NodeCount;
	BoxMinSize = Extent.X / NodeCount;
	Root = MakeShared<FOctreeNode>(Bounds, Bounds, BoxMinSize);
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Insert(const int32 ID, const FVector& Position)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Insert - Id and Position");
	Root->Insert(ID, Position);
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Insert(const FOctreeEntry& Entry)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Insert - Entry");
	Root->Insert(Entry);
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Remove(const int32 ID)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Remove");
	Root->Remove(ID);
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Update(const int32 ID, const FVector& NewPosition)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Update");
	Remove(ID);
	Insert(ID, NewPosition);
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::QueryRadius(const FVector& Center, float Radius, TArray<int32>& OutIDs) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::QueryRadius");
	const float RadiusSq = Radius * Radius;
	Root->QueryRadius(Center, RadiusSq, Bounds, OutIDs);
}

FOctreeNode* FPathfindingOctree::GetNodeFromLocation(const FVector& Location) const
{
	return Root->GetNodeFromLocation(Location);
}

FVector FPathfindingOctree::FindID(int32 ID)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::FindID");
	TTuple<TSharedPtr<FOctreeNode>, FOctreeEntry> Entry;
	if (!Root->FindID(ID, Entry))
	{
		return FVector::ZeroVector;
	}
	
	return Entry.Value.Position;
}

void FPathfindingOctree::Clear()
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Clear");
	Root.Reset();
	Root = MakeShared<FOctreeNode>(Bounds, Bounds, BoxMinSize);
	
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Resize(const FBox& NewBounds, float NewBoxMinSize)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Resize");
	TArray<FOctreeEntry> AllEntries = GetAllEntries();
	
	Root.Reset();
	
	FVector Extent = Bounds.GetExtent();
	Extent = FVector::OneVector * (FMath::Max3(Extent.X, Extent.Y, Extent.Z));
	Bounds = FBox(NewBounds.GetCenter() - Extent, NewBounds.GetCenter() + Extent);
	
	int32 NodeCount = static_cast<int32>(Extent.X / NewBoxMinSize);
	++NodeCount;
	BoxMinSize = Extent.X / NodeCount;
	Root = MakeShared<FOctreeNode>(Bounds, Bounds, BoxMinSize);
	
	for (const FOctreeEntry& Entry : AllEntries)
	{
		Root->Insert(Entry.EntryID, Entry.Position);
	}
	
	UpdateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::DrawAll(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::DrawAll");
	if (!IsValid(World))
	{
		return;
	}
	
	DrawGraph(World, DrawColor);
	DrawNodes(World, Node, DrawColor);
}

void FPathfindingOctree::DrawGraph(const UWorld* World, const FColor& DrawColor) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::DrawGraph");
	FLinearColor HSV = FLinearColor(DrawColor).LinearRGBToHSV();
	FColor NewDrawColor = DrawColor;
	for (const TSharedPtr<FOctreeGraphEdge>& Edge : Graph.Edges)
	{
		if (!Edge.IsValid() || !Edge->IsValid())
		{
			continue;
		}
		
		DrawDebugLine(World, 
			Edge->NodeA->Origin->Bounds.GetCenter(), 
			Edge->NodeB->Origin->Bounds.GetCenter(), 
			NewDrawColor, true);
		
		HSV.R += 3;
		NewDrawColor = HSV.HSVToLinearRGB().ToFColor(true);
	}
}

void FPathfindingOctree::DrawNodes(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const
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

void FPathfindingOctree::DrawBlockedNodes(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const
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

TArray<FVector> FPathfindingOctree::FindPath(const FVector& StartPosition, const FVector& GoalPosition)
{
	FOctreeNode* StartNode = GetNodeFromLocation(StartPosition);
	FOctreeNode* GoalNode = GetNodeFromLocation(GoalPosition);
	if (StartNode && GoalNode)
	{
		TArray<FVector> Path = {StartPosition};
		Path.Append(FindPath(*StartNode, *GoalNode));
		Path.Add(GoalPosition);
		return Path;
	}
	return {StartPosition, GoalPosition};
}

TArray<FVector> FPathfindingOctree::FindPath(const FOctreeNode& StartNode, const FOctreeNode& GoalNode)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::FindPath");
	
	TSharedPtr<FOctreeGraphNode>* GraphNodePtr = Graph.Nodes.Find(StartNode.ID);
	if (!GraphNodePtr || !GraphNodePtr->IsValid() || !GraphNodePtr->Get()->IsValid())
	{
		UE_LOG(LogNavigationGrid, Warning, TEXT("[%s] - No Graph Node for Node with id %i"), TEXT(__FUNCTION__), StartNode.ID);
		return {StartNode.Bounds.GetCenter(), GoalNode.Bounds.GetCenter()};
	}
	
	FOctreeGraphNode CurrentNode = *(*GraphNodePtr);
	CurrentNode.hCost = CalculateHeuristicDistance(StartNode, GoalNode);
	CurrentNode.fCost = CurrentNode.hCost;
	CurrentNode.ParentNode = &StartNode;
	TMap<uint32, FOctreeGraphNode> Checked;
	Checked.Add(CurrentNode.ID, CurrentNode);
	
	std::priority_queue<FOctreeGraphNode> OpenSet;
	OpenSet.push(CurrentNode);
	
	FOctreeGraphNode ClosestNode = CurrentNode;
	while (CurrentNode.ID != GoalNode.ID && !OpenSet.empty())
	{
		TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::FindPath - Pathfind Iteration");
		CurrentNode = OpenSet.top();
		OpenSet.pop();
		
		for (const TSharedPtr<FOctreeGraphEdge>& Edge : CurrentNode.Edges)
		{
			if (!Edge.IsValid() ||
				!Edge->IsValid())
			{
				continue;
			}
			
			const TSharedPtr<FOctreeGraphNode>& OtherNode = *(Edge->NodeA) == CurrentNode ? Edge->NodeB : Edge->NodeA;
			
			FOctreeGraphNode GraphNode = *OtherNode;
			
			GraphNode.ParentNode = CurrentNode.Origin;
			GraphNode.gCost = CurrentNode.gCost + CalculateHeuristicDistance(*GraphNode.Origin, *CurrentNode.Origin);
			GraphNode.hCost = CalculateHeuristicDistance(*GraphNode.Origin, GoalNode);
			GraphNode.fCost = GraphNode.hCost + GraphNode.gCost;
			
			FOctreeGraphNode* AlreadyCheckedNode = Checked.Find(GraphNode.ID);
			if (!AlreadyCheckedNode || *AlreadyCheckedNode < GraphNode)
			{
				OpenSet.push(GraphNode);
				Checked.Add(GraphNode.ID, GraphNode);
				
				if (GraphNode > ClosestNode)
				{
					ClosestNode = GraphNode;
				}
			}
		}
	}
	
	return BacktrackPath(Checked, *ClosestNode.Origin);
}

TArray<FVector> FPathfindingOctree::BacktrackPath(const TMap<uint32, FOctreeGraphNode>& NodeMap,
	const FOctreeNode& GoalNode)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::BacktrackPath");
	const FOctreeGraphNode* GraphNode = NodeMap.Find(GoalNode.ID); 
	if (!GraphNode || !GraphNode->IsValid() || !GraphNode->ParentNode)
	{
		return {};
	}
	
	TArray<FVector> Path;
	Path.Reserve(NodeMap.Num());
	Path.Add(GraphNode->Origin->Bounds.GetCenter());
	
	uint32 MaxTries = NodeMap.Num();
	while (GraphNode && GraphNode->ParentNode && GraphNode->gCost != 0 && MaxTries--)
	{
		GraphNode = NodeMap.Find(GraphNode->ParentNode->ID);
		
		if (!GraphNode || !GraphNode->ParentNode)
		{
			return Path;
		}
		
		Path.Add(GraphNode->Origin->Bounds.GetCenter());
	}
	
	Algo::Reverse(Path);
	return Path;
}

float FPathfindingOctree::CalculateHeuristicDistance(const FOctreeNode& StartNode, const FOctreeNode& GoalNode)
{
	return FVector::DistSquared(StartNode.Bounds.GetCenter(), GoalNode.Bounds.GetCenter());
}

TArray<FOctreeEntry> FPathfindingOctree::GetAllEntries()
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::GetAllEntries");
	return Root->GetAllEntries();
}

void FPathfindingOctree::UpdateEmptyNodesAndEdges(FOctreeNode& Node, bool Init)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::UpdateEmptyNodesAndEdges");
	if (Init)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::UpdateEmptyNodesAndEdges - Init");
		const int32 EmptyNodesSlack = EmptyNodes.Num();
		EmptyNodes.Empty(EmptyNodes.Num());
		//int32 EdgesSlack = Graph.Edges.Num();
		Graph.Edges.Empty(EmptyNodesSlack * 8);
		const int32 GraphNodesSlack = Graph.Nodes.Num();
		Graph.Nodes.Empty(GraphNodesSlack);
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
		UpdateEmptyNodeEdges();
	}
}

void FPathfindingOctree::UpdateEmptyNodeEdges()
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::UpdateEmptyNodeEdges");
	Graph.Edges.Reserve(Graph.Edges.Num() + EmptyNodes.Num()*EmptyNodes.Num());
	for (int32 i = 0; i < EmptyNodes.Num(); ++i)
	{
		if (!EmptyNodes[i])
		{
			continue;
		}
		
		for (int32 j = i+1; j < EmptyNodes.Num(); ++j)
		{
			if (!EmptyNodes[j])
			{
				continue;
			}
			
			if (EmptyNodes[i]->CollisionBounds.Intersect(EmptyNodes[j]->CollisionBounds))
			{
				Graph.AddEdge(*EmptyNodes[i], *EmptyNodes[j]);
			}
		}
	}
	// for (const FOctreeNode* EmptyNode : EmptyNodes)
	// {
	// 	if (!EmptyNode)
	// 	{
	// 		continue;
	// 	}
	// 		
	// 	for (const FOctreeNode* OtherEmptyNode : EmptyNodes)
	// 	{
	// 		if (!OtherEmptyNode ||
	// 			EmptyNode->ID == OtherEmptyNode->ID)
	// 		{
	// 			continue;
	// 		}
	// 			
	// 		if (EmptyNode->CollisionBounds.Intersect(OtherEmptyNode->CollisionBounds))
	// 		{
	// 			Graph.AddEdge(*EmptyNode, *OtherEmptyNode);
	// 		}
	// 	}
	// }
}
