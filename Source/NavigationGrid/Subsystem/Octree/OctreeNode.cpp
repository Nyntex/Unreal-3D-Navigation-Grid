// Fill out your copyright notice in the Description page of Project Settings.


#include "OctreeNode.h"

#include "OctreeEntry.h"
#include "PathfindingOctree.h"
#include "Graph/OctreeEdge.h"

uint32 FOctreeNode::NextID = 0;

bool FOctreeNode::HasChildren() const
{
	return Children[0].IsValid();
}

void FOctreeNode::Insert(uint32 InsertID, const FVector& Position)
{
	Insert(MakeShared<FOctreeEntry>(InsertID, Position, OwningOctree));
}

void FOctreeNode::Insert(const TSharedPtr<FOctreeEntry>& Entry)
{
	if (!DoesEntryIntersectBounds(*Entry, Bounds))
	{
		return;
	}
	
	if (HasChildren())
	{
		if (Entry->UsesBounds())
		{
			for (int32 i = 0; i < 8; ++i)
			{
				Children[i]->Insert(Entry);
			}
		}
		else
		{
			const int32 Index = GetChildIndex(Entry->Position, Bounds);
			Children[Index]->Insert(Entry);
		}
		TryCollapse();
	}
	else
	{
		if (!IsBoundsSmallestPossible())
		{
			Subdivide();
			Insert(Entry);
		}
		else
		{
			Entries.Add(Entry);
		}
	}
}

bool FOctreeNode::Remove(uint32 RemoveID)
{
	bool RemovedAny = false;
	for (int32 i = Entries.Num() - 1; i >= 0; --i)
	{
		if (Entries[i]->EntryID == RemoveID)
		{
			Entries.RemoveAtSwap(i);
			RemovedAny = true;
		}
	}

	if (HasChildren())
	{
		for (int32 i = 0; i < 8; ++i)
		{
			RemovedAny |= Children[i]->Remove(RemoveID);
		}
		TryCollapse();
	}
	return RemovedAny;
}

void FOctreeNode::QueryRadius(const FVector& Center, float RadiusSq, const FBox& NodeBounds,
	TArray<uint32>& OutIDs) const
{
	if (!BoundsIntersectsSphere(NodeBounds, Center, RadiusSq))
	{
		return;
	}

	for (const TSharedPtr<FOctreeEntry>& Entry : Entries)
	{
		if (FVector::DistSquared(Entry->Position, Center) <= RadiusSq)
		{
			OutIDs.Add(Entry->EntryID);
		}
	}

	if (HasChildren())
	{
		for (int32 i = 0; i < 4; ++i)
		{
			Children[i]->QueryRadius(Center, RadiusSq, GetChildBounds(i, NodeBounds), OutIDs);
		}
	}
}

bool FOctreeNode::FindID(int32 FindID, TTuple<TSharedPtr<FOctreeNode>, TSharedPtr<FOctreeEntry>>& OutEntry)
{
	if (HasChildren())
	{
		for (const TSharedPtr<FOctreeNode>& Child : Children)
		{
			if (Child->FindID(FindID, OutEntry))
			{
				return true;
			}
		}
	}
	
	for (const TSharedPtr<FOctreeEntry>& Entry : Entries)
	{
		if (Entry->EntryID == FindID)
		{
			//OutEntry.Key = MakeShared<FOctreeNode>(this);
			OutEntry.Value = Entry;
			return true;
		}
	}
	
	return false;
}

TArray<TSharedPtr<FOctreeEntry>> FOctreeNode::GetAllEntries()
{
	if (!HasChildren())
	{
		return Entries;
	}
	
	TArray<TSharedPtr<FOctreeEntry>> GatheredEntries;
	for (const TSharedPtr<FOctreeNode>& Child : Children)
	{
		if (!Child.IsValid())
		{
			continue;
		}
		
		GatheredEntries.Append(Child->GetAllEntries());
	}
	
	return GatheredEntries;
}

TArray<TSharedPtr<FOctreeNode>> FOctreeNode::GetEmptyNodes()
{
	if (!HasChildren())
	{
		return {};
	}
	
	TArray<TSharedPtr<FOctreeNode>> RetVal{};
	for (const TSharedPtr<FOctreeNode>& Entry : Children)
	{
		if (!Entry.IsValid())
		{
			continue;
		}
		
		if (Entry->HasChildren())
		{
			RetVal.Append(Entry->GetEmptyNodes());
		}
		else
		{
			RetVal.Add(Entry);
		}
	}
	return RetVal;
}

bool FOctreeNode::operator==(const FOctreeNode& Other) const
{
	return ID == Other.ID;
}

FOctreeNode* FOctreeNode::GetNodeFromLocation(const FVector& Position)
{
	if (!IsPositionInBounds(Position))
	{
		return nullptr;
	}
	
	if (!HasChildren())
	{
		return this;
	}
	
	for (TSharedPtr<FOctreeNode>& Child : Children)
	{
		if (FOctreeNode* RetVal = Child->GetNodeFromLocation(Position))
		{
			return RetVal;
		}
	}
	
	return nullptr;
}

bool FOctreeNode::Subdivide()
{
	static const FVector SmallVector = FVector(2,2,2);
	
	if (IsBoundsSmallestPossible() || 
		HasChildren())
	{
		return false;
	}
	
	for (int32 i = 0; i < 8; ++i)
	{
		FBox ChildBounds = GetChildBounds(i, Bounds);
		FBox ChildCollisionBounds = ChildBounds;
		ChildCollisionBounds.Min -= SmallVector; 
		ChildCollisionBounds.Max += SmallVector; 
	
		Children[i] = MakeShared<FOctreeNode>(ChildBounds, ChildCollisionBounds, OwningOctree, MinEdgeSize);
		OwningOctree->NodesByID.Add(Children[i]->ID, Children[i]);
		OwningOctree->NodesThatRequireEdgeUpdate.Add(Children[i]->ID);
	}
	
	TArray<TSharedPtr<FOctreeEntry>> OldEntries = MoveTemp(Entries);
	for (const TSharedPtr<FOctreeEntry>& Entry : OldEntries)
	{
		if (Entry->UsesBounds())
		{
			for (int32 i = 0; i < 8; ++i)
			{
				Children[i]->Insert(Entry);
			}
		}
		else
		{
			const int32 Index = GetChildIndex(Entry->Position, Bounds);
			Children[Index]->Insert(Entry);
		}
	}
	
	if (Edges.IsEmpty())
	{
		OwningOctree->NodesThatRequireEdgeUpdate.Remove(ID);
	}
	else
	{
		OwningOctree->NodesThatRequireEdgeUpdate.Add(ID);
	}
	return true;
}

bool FOctreeNode::TryCollapse()
{
	if (!HasChildren())
	{
		return false;
	}
	
	int32 ChildrenWithEntries = GetAmountOfChildrenWithEntries();
	if (ChildrenWithEntries != 8 &&
		ChildrenWithEntries != 0)
	{
		return false;
	}
	
	int32 TotalEntries = Entries.Num();
	for (int32 i = 0; i < 8; ++i)
	{
		if (Children[i]->HasChildren())
		{
			return false;
		}
		TotalEntries += Children[i]->Entries.Num();
	}
	
	Entries.Reserve(Entries.Num() + TotalEntries);
	for (int32 i = 0; i < 8; ++i)
	{
		Entries.Append(Children[i]->Entries);
		
		for (int32 j = Children[i]->Edges.Num()-1; j >= 0; --j)
		{
			TSharedPtr<FOctreeEdge>& Edge = Children[i]->Edges[j];
			if (!Edge.IsValid() || !Edge->IsValid())
			{
				Children[i]->Edges.RemoveAtSwap(j);
			}
		}
		
		OwningOctree->NodesByID.Remove(Children[i]->ID);
		//no need to update a node that doesn't exist anymore
		OwningOctree->NodesThatRequireEdgeUpdate.Remove(Children[i]->ID);
		Children[i].Reset();
	}
	
	OwningOctree->NodesThatRequireEdgeUpdate.Add(ID);
	return true;
}

int32 FOctreeNode::GetAmountOfChildrenWithEntries() const
{
	if (!HasChildren())
	{
		return 0;
	}
	int32 TotalCount = 0;
	for (const TSharedPtr<FOctreeNode>& Entry : Children)
	{
		if (Entry.IsValid() && !Entry->Entries.IsEmpty())
		{
			++TotalCount;
		}
	}
	return TotalCount;
}

bool FOctreeNode::AllChildrenHaveEntries() const
{
	if (!HasChildren())
	{
		return false;
	}
	
	for (const TSharedPtr<FOctreeNode>& Entry : Children)
	{
		if (!Entry.IsValid() || Entry->Entries.IsEmpty())
		{
			return false;
		}
	}
	return true;
}

bool FOctreeNode::IsPositionInBounds(const FVector& Position) const
{
	return Bounds.Min.X <= Position.X && Position.X <= Bounds.Max.X &&
			Bounds.Min.Y <= Position.Y && Position.Y <= Bounds.Max.Y &&
			Bounds.Min.Z <= Position.Z && Position.Z <= Bounds.Max.Z;
}

bool FOctreeNode::IsBoundsSmallestPossible() const
{
	float Extent = Bounds.GetExtent().X;
	return Extent <= MinEdgeSize &&
		Extent / 2.f <= MinEdgeSize;
}

int32 FOctreeNode::GetChildIndex(const FVector& Position, const FBox& NodeBounds)
{
	const FVector Center = NodeBounds.GetCenter();
	const bool bRight = Position.X >= Center.X;
	const bool bFront = Position.Y >= Center.Y;
	const bool bTop = Position.Z >= Center.Z;
	return (bRight ? 1 : 0) + (bFront ? 2 : 0) + (bTop ? 4 : 0);
}

bool FOctreeNode::DoesEntryIntersectBounds(const FOctreeEntry& Entry, const FBox& NodeBounds)
{
	if (Entry.UsesBounds())
	{
		if (IsValid(Entry.Actor))
		{
			FVector Position;
			FVector Extent;
			Entry.Actor->GetActorBounds(true, Position, Extent);
			FBox Bounds = FBox(Position-Extent, Position+Extent);
			return NodeBounds.Intersect(Bounds);
		}
		
		return NodeBounds.Intersect(Entry.Bounds);
	}
	
	return NodeBounds.Min.X < Entry.Position.X && 
		NodeBounds.Max.X > Entry.Position.X &&
		NodeBounds.Min.Y < Entry.Position.Y &&
		NodeBounds.Max.Y > Entry.Position.Y &&
		NodeBounds.Min.Z < Entry.Position.Z &&
		NodeBounds.Max.Z > Entry.Position.Z;
}

FBox FOctreeNode::GetChildBounds(int32 Quadrant, const FBox& NodeBounds)
{
	const FVector Center = NodeBounds.GetCenter();
	const FVector& Min = NodeBounds.Min;
	const FVector& Max = NodeBounds.Max;
	
	switch (Quadrant)
	{
	case 0: return FBox(FVector(Min.X, Min.Y, Min.Z), FVector(Center.X, Center.Y, Center.Z));
	case 1: return FBox(FVector(Center.X, Min.Y, Min.Z), FVector(Max.X, Center.Y, Center.Z));
	case 2: return FBox(FVector(Min.X, Center.Y, Min.Z), FVector(Center.X, Max.Y, Center.Z));
	case 3: return FBox(FVector(Center.X, Center.Y, Min.Z), FVector(Max.X, Max.Y, Center.Z));
	case 4: return FBox(FVector(Min.X, Min.Y, Center.Z), FVector(Center.X, Center.Y, Max.Z));
	case 5: return FBox(FVector(Center.X, Min.Y, Center.Z), FVector(Max.X, Center.Y, Max.Z));
	case 6: return FBox(FVector(Min.X, Center.Y, Center.Z), FVector(Center.X, Max.Y, Max.Z));
	case 7: return FBox(FVector(Center.X, Center.Y, Center.Z), FVector(Max.X, Max.Y, Max.Z));
	default: return NodeBounds;
	}
}

bool FOctreeNode::BoundsIntersectsSphere(const FBox& Box, const FVector& Center, float RadiusSq)
{
	const float ClosestX = FMath::Clamp(Center.X, Box.Min.X, Box.Max.X);
	const float ClosestY = FMath::Clamp(Center.Y, Box.Min.Y, Box.Max.Y);
	const float ClosestZ = FMath::Clamp(Center.Z, Box.Min.Z, Box.Max.Z);
	const float DX = Center.X - ClosestX;
	const float DY = Center.Y - ClosestY;
	const float DZ = Center.Z - ClosestZ;
	return (DX * DX + DY * DY + DZ * DZ) <= RadiusSq;
}

uint32 GetTypeHash(const FOctreeNode& Node)
{
	return Node.ID;
}
