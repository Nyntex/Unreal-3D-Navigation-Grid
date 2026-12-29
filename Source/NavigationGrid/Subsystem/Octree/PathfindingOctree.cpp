// Fill out your copyright notice in the Description page of Project Settings.


#include "PathfindingOctree.h"

#include <queue>

#include "OctreeEntry.h"
#include "Graph/OctreeEdge.h"
#include "NavigationGrid/NavigationGrid.h"
#include "NavigationGrid/Settings/NavGridDeveloperSettings.h"

FPathfindingOctree::FPathfindingOctree(const FBox& InBounds, float InBoxMinSize)
{
	FVector Extent = InBounds.GetExtent();
	Extent = FVector::OneVector * (FMath::Max3(Extent.X, Extent.Y, Extent.Z));
	Bounds = FBox(InBounds.GetCenter() - Extent, InBounds.GetCenter() + Extent);
	
	BoxMinSize = InBoxMinSize;
	Root = MakeShared<FOctreeNode>(Bounds, Bounds, this, BoxMinSize);
	NodesByID.Add(Root->ID, Root);
	RecalculateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::BatchInsert(const TArray<uint32>& InIDs, const TArray<FVector>& Positions)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::BatchInsert - Id and Position");
	if (InIDs.Num() != Positions.Num())
	{
		return;
	}
	
	for (int32 i = 0; i < InIDs.Num(); ++i)
	{
		TSharedPtr<FOctreeEntry> Entry = MakeShared<FOctreeEntry>(InIDs[i], Positions[i], this);
		Root->Insert(Entry);
		EntriesByID.Add(InIDs[i], Entry);
		
		if (NodesThatRequireEdgeUpdate.Num() >= UNavGridDeveloperSettings::GetEntryAddRecalcOptimizationCount())
		{
			MakeRequiredUpdates();
		}
	}
	
	MakeRequiredUpdates();
}

void FPathfindingOctree::BatchInsert(const TArray<TSharedPtr<FOctreeEntry>>& Entries)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::BatchInsert - Entry");
	
	for (const TSharedPtr<FOctreeEntry>& Entry : Entries)
	{
		if (!Entry.IsValid())
		{
			continue;
		}
		
		Root->Insert(Entry);
		EntriesByID.Add(Entry->EntryID, Entry);
		
		if (NodesThatRequireEdgeUpdate.Num() >= UNavGridDeveloperSettings::GetEntryAddRecalcOptimizationCount())
		{
			MakeRequiredUpdates();
		}
	}
	
	MakeRequiredUpdates();
}

void FPathfindingOctree::Insert(const uint32 ID, const FVector& Position)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Insert - Id and Position");
	TSharedPtr<FOctreeEntry> Entry = MakeShared<FOctreeEntry>(ID, Position, this);
	Root->Insert(Entry);
	EntriesByID.Add(ID, Entry);
	MakeRequiredUpdates();
}

void FPathfindingOctree::Insert(const TSharedPtr<FOctreeEntry>& Entry)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Insert - Entry");
	if (!Entry.IsValid())
	{
		return;
	}
	
	Root->Insert(Entry);
	EntriesByID.Add(Entry->EntryID, Entry);
	MakeRequiredUpdates();
}

void FPathfindingOctree::BatchRemove(const TArray<uint32>& IDs)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::BatchRemove");
	for (const uint32 ID : IDs)
	{
		Root->Remove(ID);
	}
	RecalculateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Remove(const uint32 ID)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Remove");
	Root->Remove(ID);
	RecalculateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::BatchUpdate(const TArray<TTuple<uint32, FVector>>& Updates)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::BatchUpdate");
	for (const TTuple<uint32, FVector>& Entry : Updates)
	{
		if (Root->Remove(Entry.Key))
		{
			Root->Insert(MakeShared<FOctreeEntry>(Entry.Key, Entry.Value, this));
		}
	}
	RecalculateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Update(const uint32 ID, const FVector& NewPosition)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Update");
	Root->Remove(ID);
	Root->Insert(ID, NewPosition);
	RecalculateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::QueryRadius(const FVector& Center, float Radius, TArray<uint32>& OutIDs) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::QueryRadius");
	const float RadiusSq = Radius * Radius;
	Root->QueryRadius(Center, RadiusSq, Bounds, OutIDs);
}

FOctreeNode* FPathfindingOctree::GetNodeFromLocation(const FVector& Location) const
{
	if (!IsOctreeValid())
	{
		return nullptr;
	}
	
	return Root->GetNodeFromLocation(Location);
}

FOctreeEntry* FPathfindingOctree::FindID(uint32 ID)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::FindID");
	TTuple<TSharedPtr<FOctreeNode>, TSharedPtr<FOctreeEntry>> Entry;
	if (!Root->FindID(ID, Entry))
	{
		return nullptr;
	}
	
	return Entry.Value.Get();
}

void FPathfindingOctree::Clear()
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Clear");
	Root.Reset();
	Root = MakeShared<FOctreeNode>(Bounds, Bounds, this, BoxMinSize);
	NodesByID.Add(Root->ID, Root);
	
	RecalculateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::Resize(const FBox& NewBounds, float NewBoxMinSize)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::Resize");
	TArray<TSharedPtr<FOctreeEntry>> AllEntries = GetAllEntries();
	
	Root.Reset();
	NodesByID.Empty(NodesByID.Num());
	
	FVector Extent = NewBounds.GetExtent();
	Extent = FVector::OneVector * (FMath::Max3(Extent.X, Extent.Y, Extent.Z));
	Bounds = FBox(NewBounds.GetCenter() - Extent, NewBounds.GetCenter() + Extent);
	
	// int32 NodeCount = static_cast<int32>(Extent.X / NewBoxMinSize);
	// ++NodeCount;
	// BoxMinSize = Extent.X / NodeCount;
	BoxMinSize = NewBoxMinSize;
	Root = MakeShared<FOctreeNode>(Bounds, Bounds, this, BoxMinSize);
	NodesByID.Add(Root->ID, Root);
	
	for (const TSharedPtr<FOctreeEntry>& Entry : AllEntries)
	{
		if (!Entry.IsValid())
		{
			continue;
		}
		
		Root->Insert(Entry);
	}
	
	RecalculateEmptyNodesAndEdges(*Root, true);
}

void FPathfindingOctree::DrawAll(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::DrawAll");
	if (!IsValid(World))
	{
		return;
	}
	
	DrawEdges(World, Node, DrawColor);
	DrawNodes(World, Node, DrawColor);
}

void FPathfindingOctree::DrawEdges(const UWorld* World, const FOctreeNode& Node, const FColor& DrawColor) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::DrawGraph");
	FLinearColor HSV = FLinearColor(DrawColor).LinearRGBToHSV();
	FColor NewDrawColor = DrawColor;
	for (const TSharedPtr<FOctreeEdge>& Edge : Node.Edges)
	{
		if (!Edge.IsValid() || !Edge->IsValid())
		{
			continue;
		}
		
		DrawDebugLine(World, 
			Edge->NodeA->Bounds.GetCenter(), 
			Edge->NodeB->Bounds.GetCenter(), 
			NewDrawColor, true);
		
	}
	
	if (!Node.HasChildren())
	{
		return;
	}
	
	HSV.R += 10;
	NewDrawColor = HSV.HSVToLinearRGB().ToFColor(true);
	
	for (const TSharedPtr<FOctreeNode>& Child : Node.Children)
	{
		if (!Child.IsValid())
		{
			continue;
		}
		
		DrawEdges(World, *Child, NewDrawColor);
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
	if (!IsOctreeValid())
	{
		return{};
	}
	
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

bool FPathfindingOctree::IsOctreeValid() const
{
	return Root.IsValid();
}

TArray<FVector> FPathfindingOctree::FindPath(const FOctreeNode& StartNode, const FOctreeNode& GoalNode)
{
	if (!IsOctreeValid())
	{
		return {};
	}
	
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::FindPath");
	
	TSharedPtr<FOctreeNode>* GraphNodePtr = NodesByID.Find(StartNode.ID);
	if (!GraphNodePtr || !GraphNodePtr->IsValid())
	{
		UE_LOG(LogNavigationGrid, Warning, TEXT("[%s] - No Graph Node for Node with id %i"), TEXT(__FUNCTION__), StartNode.ID);
		return {StartNode.Bounds.GetCenter(), GoalNode.Bounds.GetCenter()};
	}
	
	FOctreeNode CurrentNode = *(*GraphNodePtr);
	CurrentNode.gCost = 0.f;
	CurrentNode.hCost = CalculateHeuristicDistance(StartNode, GoalNode);
	CurrentNode.fCost = CurrentNode.hCost;
	CurrentNode.ParentID = CurrentNode.ID;
	TMap<uint32, FOctreeNode> NodesInOpenSetOrChecked;
	NodesInOpenSetOrChecked.Add(CurrentNode.ID, CurrentNode);
	TMap<uint32, FOctreeNode> Checked;
	
	std::priority_queue<FOctreeNode> OpenSet;
	OpenSet.push(CurrentNode);
	
	FOctreeNode ClosestNode = CurrentNode;
	while (CurrentNode.ID != GoalNode.ID && !OpenSet.empty())
	{
		TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::FindPath - Pathfind Iteration");
		CurrentNode = OpenSet.top();
		OpenSet.pop();
		Checked.Add(CurrentNode.ID, CurrentNode);
		
		for (const TSharedPtr<FOctreeEdge>& Edge : CurrentNode.Edges)
		{
			if (!Edge.IsValid() ||
				!Edge->IsValid())
			{
				continue;
			}
			
			if (NodesInOpenSetOrChecked.Contains(Edge->NodeA->ID) &&
				NodesInOpenSetOrChecked.Contains(Edge->NodeB->ID))
			{
				continue;
			}
			
			const TSharedPtr<FOctreeNode>& OtherNodePtr = Edge->NodeA->ID == CurrentNode.ID ? Edge->NodeB : Edge->NodeA;
			
			FOctreeNode OtherNode = *OtherNodePtr;
			
			OtherNode.ParentID = CurrentNode.ID;
			OtherNode.gCost = CurrentNode.gCost + CalculateHeuristicDistance(OtherNode, CurrentNode);
			OtherNode.hCost = CalculateHeuristicDistance(OtherNode, GoalNode);
			OtherNode.fCost = OtherNode.hCost + OtherNode.gCost;
			
			//FOctreeNode* AlreadyCheckedNode = NodesInOpenSetOrChecked.Find(OtherNode.ID);
			if (!NodesInOpenSetOrChecked.Contains(OtherNode.ID))
			{
				OpenSet.push(OtherNode);
				NodesInOpenSetOrChecked.Add(OtherNode.ID, OtherNode);
				
				if (OtherNode.hCost < ClosestNode.hCost)
				{
					ClosestNode = OtherNode;
				}
			}
		}
	}
	
	return BacktrackPath(Checked, ClosestNode);
}

TArray<FVector> FPathfindingOctree::BacktrackPath(const TMap<uint32, FOctreeNode>& NodeMap,
	const FOctreeNode& GoalNode)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::BacktrackPath");
	const FOctreeNode* GraphNode = NodeMap.Find(GoalNode.ID); 
	if (!GraphNode)
	{
		return {};
	}
	
	TArray<FVector> Path;
	Path.Reserve(NodeMap.Num());
	Path.Add(GraphNode->Bounds.GetCenter());
	
	uint32 MaxTries = NodeMap.Num();
	while (GraphNode && 
		GraphNode->gCost != 0 && 
		GraphNode->ID != GraphNode->ParentID && 
		MaxTries--)
	{
		GraphNode = NodeMap.Find(GraphNode->ParentID);
		
		if (!GraphNode)
		{
			return Path;
		}
		
		Path.Add(GraphNode->Bounds.GetCenter());
	}
	
	Path.Shrink();
	Algo::Reverse(Path);
	return Path;
}

float FPathfindingOctree::CalculateHeuristicDistance(const FOctreeNode& StartNode, const FOctreeNode& GoalNode)
{
	return FVector::DistSquared(StartNode.Bounds.GetCenter(), GoalNode.Bounds.GetCenter());
}

void FPathfindingOctree::AddEdge(const FOctreeNode& InNodeA, const FOctreeNode& InNodeB)
{
	TSharedPtr<FOctreeNode>* FoundNodeA = NodesByID.Find(InNodeA.ID);
	TSharedPtr<FOctreeNode>* FoundNodeB = NodesByID.Find(InNodeB.ID);;
	
	if (!FoundNodeA || !FoundNodeB ||
		!FoundNodeA->IsValid() || !FoundNodeB->IsValid())
	{
		return;
	}
	
	TSharedPtr<FOctreeEdge> NewEdge = MakeShared<FOctreeEdge>(*FoundNodeA, *FoundNodeB);
	
	if (!Edges.Contains(NewEdge))
	{
		Edges.Add(NewEdge);
		(*FoundNodeA)->Edges.Add(NewEdge);
		(*FoundNodeB)->Edges.Add(NewEdge);
	}
}

TArray<TSharedPtr<FOctreeEntry>> FPathfindingOctree::GetAllEntries()
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::GetAllEntries");
	TArray<TSharedPtr<FOctreeEntry>> Array;
	Array.Reserve(EntriesByID.Num());
	
	TArray<uint32> InvalidIDs;
	InvalidIDs.Reserve(EntriesByID.Num());
	
	for (const TPair<uint32, TSharedPtr<FOctreeEntry>>& EntryPair : EntriesByID)
	{
		if (!EntryPair.Value.IsValid())
		{
			InvalidIDs.Add(EntryPair.Key);
		}
		else
		{
			Array.Add(EntryPair.Value);
		}
	}
	
	for (uint32 InvalidID : InvalidIDs)
	{
		EntriesByID.Remove(InvalidID);
	}
	
	return Array;
}

void FPathfindingOctree::RecalculateEmptyNodesAndEdges(FOctreeNode& Node, bool Init)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::UpdateEmptyNodesAndEdges");
	if (Init)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::UpdateEmptyNodesAndEdges - Init");
		const int32 EmptyNodesSlack = EmptyNodes.Num();
		EmptyNodes.Empty(EmptyNodesSlack);
		NodesThatRequireEdgeUpdate.Empty();
	}
	
	if (!Node.HasChildren() && Node.Entries.IsEmpty())
	{
		EmptyNodes.Add(&Node);
		return;
	}
	
	if (!Node.HasChildren())
	{
		BlockedNodes.Add(&Node);
		return;
	}
	
	for (int32 i = 0; i < 8; ++i)
	{
		RecalculateEmptyNodesAndEdges(*Node.Children[i]);
	}
	
	for (int32 i = 0; i < 8; ++i)
	{
		for (int32 j = i+1; j < 8; ++j)
		{
			AddEdge(*Node.Children[i], *Node.Children[j]);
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
	Edges.Reserve(EmptyNodes.Num()+EmptyNodes.Num());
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
				AddEdge(*EmptyNodes[i], *EmptyNodes[j]);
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

void FPathfindingOctree::MakeRequiredUpdates()
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::MakeRequiredUpdates");
	TArray<TSharedPtr<FOctreeNode>> RequiredEdgeUpdates = ConvertIDsToNodes(NodesByID, NodesThatRequireEdgeUpdate);
	RequiredEdgeUpdates = AddEdgesOfNodes(RequiredEdgeUpdates);
	NodesThatRequireEdgeUpdate.Empty();
	
	RemoveNodesWithEntriesAndChildren(RequiredEdgeUpdates);
	
	{
		TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::ConvertIDsToNodes - Updating");
		for (int32 i = 0; i < RequiredEdgeUpdates.Num(); ++i)
		{
			if (!RequiredEdgeUpdates[i].IsValid() ||
				RequiredEdgeUpdates[i]->HasChildren() ||
				!RequiredEdgeUpdates[i]->Entries.IsEmpty())
			{
				continue;
			}
			
			for (int32 j = RequiredEdgeUpdates[i]->Edges.Num()-1; j >= 0; --j)
			{
				if (!RequiredEdgeUpdates[i]->Edges[j]->IsValid())
				{
					RequiredEdgeUpdates[i]->Edges.RemoveAtSwap(j);
				}
			}
			
			for (int32 j = i+1; j < RequiredEdgeUpdates.Num(); ++j)
			{
				if (!RequiredEdgeUpdates[j].IsValid() ||
					RequiredEdgeUpdates[j]->HasChildren() ||
					!RequiredEdgeUpdates[j]->Entries.IsEmpty())
				{
					continue;
				}
				
				if (RequiredEdgeUpdates[i]->Bounds.Intersect(RequiredEdgeUpdates[j]->Bounds))
				{
					AddEdge(*RequiredEdgeUpdates[i], *RequiredEdgeUpdates[j]);
				}
			}
		}
	}
	
}

void FPathfindingOctree::RemoveNodesWithEntriesAndChildren(
	TArray<TSharedPtr<FOctreeNode>>& RequiredEdgeUpdates)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::RemoveNodesWithEntriesAndChildren");
	for (int32 i = RequiredEdgeUpdates.Num()-1; i >= 0; --i)
	{
		if (!RequiredEdgeUpdates[i].IsValid())
		{
			RequiredEdgeUpdates.RemoveAtSwap(i);
			continue;
		}
		
		if (RequiredEdgeUpdates[i]->HasChildren() ||
			!RequiredEdgeUpdates[i]->Entries.IsEmpty())
		{
			RequiredEdgeUpdates[i]->Edges.Empty();
			RequiredEdgeUpdates.RemoveAtSwap(i);
		}
	}
}

TArray<TSharedPtr<FOctreeNode>> FPathfindingOctree::ConvertIDsToNodes(
	const TMap<uint32, TSharedPtr<FOctreeNode>>& NodesByID, const TSet<uint32>& IDs)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::ConvertIDsToNodes");
	TArray<TSharedPtr<FOctreeNode>> RetVal;
	for (const uint32 ID : IDs)
	{
		if (const TSharedPtr<FOctreeNode>* FoundNode = NodesByID.Find(ID))
		{
			if (FoundNode->IsValid())
			{
				RetVal.Add(*FoundNode);
			}
		}
	}
	return RetVal;
}

TArray<TSharedPtr<FOctreeNode>> FPathfindingOctree::AddEdgesOfNodes(const TArray<TSharedPtr<FOctreeNode>>& Nodes)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("FPathfindingOctree::ConvertIDsToNodes");
	TMap<uint32, TSharedPtr<FOctreeNode>> NodeMap;
	NodeMap.Reserve(Nodes.Num()*4); //reserve some slack
	
	for (const TSharedPtr<FOctreeNode>& Node : Nodes)
	{
		if (!Node.IsValid())
		{
			continue;
		}
		NodeMap.Add(Node->ID, Node);
		
		for (const TSharedPtr<FOctreeEdge>& Edge : Node->Edges)
		{
			if (!Edge.IsValid() || 
				!Edge->IsValid())
			{
				continue;
			}

			const TSharedPtr<FOctreeNode>& ChosenNode = Edge->NodeA->ID == Node->ID ? Edge->NodeB : Edge->NodeA;
			NodeMap.Add(ChosenNode->ID, ChosenNode);
		}
	}
	
	TArray<TSharedPtr<FOctreeNode>> RetVal;
	NodeMap.GenerateValueArray(RetVal);
	return RetVal;
}
