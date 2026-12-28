// Fill out your copyright notice in the Description page of Project Settings.


#include "NavGridWorldSubsystem.h"

#include <queue>

#include "Kismet/KismetStringLibrary.h"
#include "NavigationGrid/NavGridStatics.h"
#include "NavigationGrid/NavigationGrid.h"
#include "NavigationGrid/LatentAction/LAMoveToLocationOrActor3D.h"
#include "NavigationGrid/Settings/NavGridDeveloperSettings.h"
#include "NavigationGrid/Volume/NavGridVolume.h"
#include "Octree/AsyncPathfindingOctree.h"
#include "Octree/OctreeEntry.h"

UNavGridWorldSubsystem* UNavGridWorldSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	if (IsValid(World))
	{
		return World->GetSubsystem<UNavGridWorldSubsystem>();
	}
	return nullptr;
}

void UNavGridWorldSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	//RegisterCommands();
}

void UNavGridWorldSubsystem::Deinitialize()
{
	for (IConsoleCommand* Command : RegisteredConsoleCommands)
	{
		if (!Command)
		{
			continue;
		}
		IConsoleManager::Get().UnregisterConsoleObject(Command);
	}
	RegisteredConsoleCommands.Empty();
	
	if (OctreeThread.Thread.IsValid())
	{
		OctreeThread.Thread->Kill(true);
		OctreeThread.Thread = nullptr;
	}
	if (OctreeThread.AsyncOctree.IsValid())
	{
		OctreeThread.AsyncOctree = nullptr;
	}
	
	Super::Deinitialize();
}

void UNavGridWorldSubsystem::Cancel3DMovement(const UObject* WorldContext, APawn* Pawn)
{
	UNavGridWorldSubsystem* Subsystem = Get(WorldContext);
	if (!IsValid(Pawn) ||
		!IsValid(Subsystem))
	{
		return;
	}
	
	Subsystem->CancelAsyncActionForPawn(Pawn);
	
	Subsystem->CancelLatentActionForPawn(Pawn);
}

void UNavGridWorldSubsystem::AddMovingPawn(APawn* Pawn, UAAMoveToLocationOrActor3D* AsyncAction)
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::AddMovingPawn")
	
	UNavGridWorldSubsystem* Subsystem = Get(Pawn);
	//specifically not checking the action as an attempt was made to add a new moving pawn
	if (!IsValid(Pawn) ||
		!IsValid(Subsystem))
	{
		return;
	}
	
	//so we cancel the active movement if there is one even if our next async action is invalid
	if (Subsystem->AsyncMovingPawns.Contains(Pawn) || 
		Subsystem->LatentMovingPawns.Contains(Pawn))
	{
		Subsystem->CancelAsyncActionForPawn(Pawn);
	
		Subsystem->CancelLatentActionForPawn(Pawn);
	}
	
	if (!IsValid(AsyncAction))
	{
		return;
	}
	
	Subsystem->AsyncMovingPawns.Add(Pawn, AsyncAction);
	AsyncAction->FinishedDelegate.AddDynamic(Subsystem, &UNavGridWorldSubsystem::OnAsyncActionFinished);
}

void UNavGridWorldSubsystem::AddMovingPawn(APawn* Pawn, int32 LatentActionUUID)
{
	UNavGridWorldSubsystem* Subsystem = Get(Pawn);
	//specifically not checking the action as an attempt was made to add a new moving pawn
	if (!IsValid(Pawn) ||
		!IsValid(Subsystem))
	{
		return;
	}
	
	//so we cancel the active movement if there is one even if our next async action is invalid
	if (Subsystem->AsyncMovingPawns.Contains(Pawn) || 
		Subsystem->LatentMovingPawns.Contains(Pawn))
	{
		Subsystem->CancelAsyncActionForPawn(Pawn);
	
		Subsystem->CancelLatentActionForPawn(Pawn);
	}
	
	Subsystem->LatentMovingPawns.Add(Pawn, LatentActionUUID);
}

void UNavGridWorldSubsystem::RegisterVolume(ANavGridVolume* Volume)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::RegisterVolume")
	UNavGridWorldSubsystem* Subsystem = Get(Volume);
	if (!IsValid(Volume) ||
		!IsValid(Subsystem))
	{
		return;
	}
	
	Subsystem->RegisteredVolumes.Add(Volume);
	Subsystem->ResizeOctree();
}

void UNavGridWorldSubsystem::UnregisterVolume(ANavGridVolume* Volume)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::UnregisterVolume")
	UNavGridWorldSubsystem* Subsystem = Get(Volume);
	if (!IsValid(Volume) ||
		!IsValid(Subsystem))
	{
		return;
	}
	
	Subsystem->RegisteredVolumes.Remove(Volume);
	Subsystem->ClearInvalidVolumes();
}

bool UNavGridWorldSubsystem::IsPawnBeingMoved(APawn* Pawn)
{
	UNavGridWorldSubsystem* Subsystem = Get(Pawn);
	if (!IsValid(Pawn) ||
		!IsValid(Subsystem))
	{
		return false;
	}
	return Subsystem->AsyncMovingPawns.Contains(Pawn) ||
		Subsystem->LatentMovingPawns.Contains(Pawn);
}

ANavGridVolume* UNavGridWorldSubsystem::GetNavGridVolumeForLocations(const UObject* WorldContext,
                                                                                       const FVector& StartPosition, const FVector& EndPosition)
{
	UNavGridWorldSubsystem* Subsystem = Get(WorldContext);
	if (!IsValid(Subsystem))
	{
		return nullptr;
	}
	return Subsystem->GetNavGridVolumeForLocations_Internal(StartPosition, EndPosition);
}

void UNavGridWorldSubsystem::OnAsyncActionFinished(UAAMoveToLocationOrActor3D* AsyncAction)
{
	if (!IsValid(AsyncAction) ||
		!IsValid(AsyncAction->MovingTarget))
	{
		return;
	}
	
	AsyncAction->FinishedDelegate.RemoveAll(this);
	AsyncMovingPawns.Remove(AsyncAction->MovingTarget);
}

void UNavGridWorldSubsystem::RunPathfinder(TScriptInterface<INavGridPathfindRequester> Instigator, const FVector& StartPos, AActor* StartActor,
	const FVector& GoalPos, AActor* GoalActor)
{
	PathfindingLock.TryLock();
	++PathfindersRunning;
	uint32 RequestID = NextRequestID;
	
	RequesterMap.Add(RequestID, Instigator);
	
	++NextRequestID;
	
	FVector StartPosition = StartPos;
	if (IsValid(StartActor))
	{
		StartPosition = StartActor->GetActorLocation();
	}
		
	FVector GoalPosition = GoalPos;
	if (IsValid(GoalActor))
	{
		GoalPosition = GoalActor->GetActorLocation();
	}
	
	AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [this, RequestID, StartPosition, GoalPosition]()
	{
		TArray<FVector> Path;
		FindOctreePath(StartPosition, GoalPosition, Path);
		
		AsyncTask(ENamedThreads::GameThread, [this, RequestID, Path]() mutable
		{
			OnPathfindRequestFinished(Path, RequestID);
		});
	});
}

// void UNavGridWorldSubsystem::FindPath(const FVector& StartPos, AActor* StartActor, const FVector& GoalPos, AActor* GoalActor, 
//                                       ENavGridPathFindingSuccess& ReturnValue, TArray<FVector>& Path)
// {
// 	TRACE_CPUPROFILER_EVENT_SCOPE_STR(__FUNCTION__)
// 	
// 	FVector StartPosition = StartPos;
// 	if (IsValid(StartActor))
// 	{
// 		StartPosition = StartActor->GetActorLocation();
// 	}
// 	
// 	FVector GoalPosition = GoalPos;
// 	if (IsValid(GoalActor))
// 	{
// 		GoalPosition = GoalActor->GetActorLocation();
// 	}
// 	
// 	ANavGridVolume* Volume = GetNavGridVolumeForLocations_Internal(StartPosition, GoalPosition);
// 	if (!IsValid(Volume))
// 	{
// 		ReturnValue = ENavGridPathFindingSuccess::Failed;
// 		return;
// 	}
// 	
// 	ReturnValue = ENavGridPathFindingSuccess::Failed;
// 	Path.Empty();
// 	if (Volume->IsGridEmpty())
// 	{
// 		return;
// 	}
//
// 	FNavNode StartNode = FNavNode();
// 	FNavNode GoalNode = FNavNode();
//
// 	const FGridInfo& GridInfo = Volume->GetGridInfo();
// 	const TArray<F_YLayer>& Grid = GridInfo.Grid();
//
// 	//Setup Start Node
// 	{
// 		if (StartActor != nullptr)
// 		{
// 			StartNode = Volume->GetNodeFromPosition(StartActor->GetActorLocation(), GridInfo);
// 		}
// 		else if (!StartPos.IsZero())
// 		{
// 			StartNode = Volume->GetNodeFromPosition(StartPos, GridInfo);
// 		}
// 		else
// 		{
// 			return;
// 		}
// 	}
// 	if (!Volume->IsNodeValid(StartNode, Grid) ||
// 		!Volume->IsUnblocked(StartNode, Grid))
// 	{
// 		return;
// 	}
//
// 	//Setup Goal Node
// 	{
// 		if (GoalActor != nullptr)
// 		{
// 			GoalNode = Volume->GetNodeFromPosition(GoalActor->GetActorLocation(), GridInfo);
// 		}
// 		else if (!GoalPos.IsZero())
// 		{
// 			GoalNode = Volume->GetNodeFromPosition(GoalPos, GridInfo);
// 		}
// 		else
// 		{
// 			return;
// 		}
// 	}
//     
// 	if (!Volume->IsNodeValid(GoalNode, Grid) ||
// 		!Volume->IsUnblocked(GoalNode, Grid))
// 	{
// 		return;
// 	}
//     
// 	if (Volume->IsDestination(StartNode, GoalNode))
// 	{
// 		Path.Add(GoalPos);
// 		ReturnValue = ENavGridPathFindingSuccess::Success;
// 		return;
// 	}
// 	
// 	std::priority_queue<FNavNode> OpenQueue = std::priority_queue<FNavNode>();
// 	
// 	TMap<FVector, FNavNode> CheckedNodes = {};
// 	CheckedNodes.Reserve((Grid.Num() * Grid[0].Num() * Grid[0][0].Num()) / 2.f);
// 	
//     int32 X = StartNode.X;
//     int32 Y = StartNode.Y;
//     int32 Z = StartNode.Z;
// 	
// 	StartNode.hCost = Volume->CalculateHeuristicDistance(X, Y, Z, GoalNode);
//     StartNode.fCost = StartNode.hCost;
//     StartNode.gCost = 0;
//     StartNode.ParentX = X;
//     StartNode.ParentY = Y;
//     StartNode.ParentZ = Z;
//
// 	CheckedNodes.Add(StartNode.Pos(), StartNode);
// 	
//     OpenQueue.push(StartNode);
// 	
// 	FNavNode ClosestNodeFound = StartNode;
// 	
// 	FNavNode CurrentNode = StartNode;
//     //steps = 0;
//     while (!OpenQueue.empty() && CurrentNode != GoalNode)
//     {
// 		TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::FindPath - Pathfind Iteration");
//         //steps++;
//         CurrentNode = OpenQueue.top();
//         OpenQueue.pop();
//
//         X = CurrentNode.X;
//         Y = CurrentNode.Y;
//         Z = CurrentNode.Z;
//
//     	if (CurrentNode.hCost < ClosestNodeFound.hCost)
//     	{
//     		ClosestNodeFound = CurrentNode;
//     	}
//     	
//         for(const FVector& Neighbor : CurrentNode.Neighbors)
//         {
//             if(Volume->IsNodeValid(Neighbor.X, Neighbor.Y, Neighbor.Z, Grid))
//             {
//             	FNavNode NeighborNode = Grid[Neighbor.X][Neighbor.Y][Neighbor.Z];
//             	
//                 if (Neighbor == GoalNode)
//                 {
//                 	NeighborNode.gCost = CurrentNode.gCost + 1.0f;
//                 	NeighborNode.hCost = 0;
//                 	NeighborNode.fCost = NeighborNode.gCost;
//                     NeighborNode.ParentX = CurrentNode.X;
//                     NeighborNode.ParentY = CurrentNode.Y;
//                     NeighborNode.ParentZ = CurrentNode.Z;
//                 	CurrentNode = NeighborNode;
//                 	break;
//                 }
//             	
//             	NeighborNode.gCost = CurrentNode.gCost + 1.0f;
//             	NeighborNode.hCost = Volume->CalculateHeuristicDistance(Neighbor.X, Neighbor.Y, Neighbor.Z, GoalNode);
//             	NeighborNode.fCost = NeighborNode.gCost + NeighborNode.hCost;
//             	
//             	FNavNode* CheckedNodePtr = CheckedNodes.Find(Neighbor);
//             	if ((CheckedNodePtr && CheckedNodePtr->fCost > NeighborNode.fCost) ||
//             		(!CheckedNodePtr))
//             	{
//             		NeighborNode.ParentX = CurrentNode.X;
//             		NeighborNode.ParentY = CurrentNode.Y;
//             		NeighborNode.ParentZ = CurrentNode.Z;
//             		
//             		CheckedNodes.Add(Neighbor, NeighborNode);
// 					OpenQueue.push(NeighborNode);
//             	}
//             }
//         }
//     }
// 	
// 	//check if goal is reached
// 	if (CurrentNode != GoalNode &&
// 		UNavGridDeveloperSettings::GetPathFindUseIncompletePath())
// 	{
// 		UE_LOG(LogNavigationGrid, Warning, TEXT("Pathfinding could not find a path to the goal. Using closest Node as goal"))
// 		CurrentNode = ClosestNodeFound;
// 	}
// 	
// 	ReturnValue = ENavGridPathFindingSuccess::Success;
// 	Path = BacktrackPath(StartNode, CurrentNode, CheckedNodes, GridInfo);
// }

void UNavGridWorldSubsystem::FindOctreePath(const FVector& StartPos, const FVector& GoalPos, TArray<FVector>& Path)
{
	if (!IsOctreeThreadValid())
	{
		return;
	}
	
	Path.Empty();
	//Path = Octree->FindPath(StartPos, GoalPos);
	Path = OctreeThread.AsyncOctree->FindPath(StartPos, GoalPos);
	DrawVectorArray(this, Path);
}

// void UNavGridWorldSubsystem::Cmd_ShowRegisteredGrids(const TArray<FString>& Args)
// {
// 	int32 ShowType = 0;
// 	if (!Args.IsEmpty())
// 	{
// 		ShowType = UKismetStringLibrary::Conv_StringToInt(Args[0]);
// 	}
// 	
// 	if (ShowType >= static_cast<int>(EShowGridType::MAX))
// 	{
// 		return;
// 	}
// 	
// 	for (ANavGridVolume* Volume : RegisteredVolumes)
// 	{
// 		if (!IsValid(Volume))
// 		{
// 			continue;
// 		}
// 		
// 		Volume->SetShowGridType(static_cast<EShowGridType>(ShowType));
// 	}
// }

// void UNavGridWorldSubsystem::RegisterCommands()
// {
// 	IConsoleManager::Get().RegisterConsoleCommand(
// 	TEXT("r.NavGrid.ShowGrids"),
// 	TEXT("Set the value corresponding to what kind of things you want to see:\n")
// 	TEXT("	0 = Everything, \n")
// 	TEXT("	1 = Only Blocking, \n")
// 	TEXT("	2 = Only Non-Blocking, \n"),
// 	FConsoleCommandWithArgsDelegate::CreateUObject(this, &UNavGridWorldSubsystem::Cmd_ShowRegisteredGrids)
// 	);
// }

ANavGridVolume* UNavGridWorldSubsystem::GetNavGridVolumeForLocations_Internal(const FVector& StartPosition,
                                                                              const FVector& EndPosition) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::GetNavGridVolumeForLocations")
	
	for(ANavGridVolume* Volume : RegisteredVolumes)
	{
		if (!IsValid(Volume))
		{
			continue;
		}
		
		const FGridInfo& GridInfo = Volume->GetGridInfo();
		if(Volume->IsInsideVolume(StartPosition, GridInfo) && 
			Volume->IsInsideVolume(EndPosition, GridInfo))
		{
			return Volume;
		}
	}

	return nullptr;
}

void UNavGridWorldSubsystem::CancelAsyncActionForPawn(APawn const* Pawn)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::CancelAsyncActionForPawn")
	
	if (!IsValid(Pawn))
	{
		return;
	}
	
	if (UAAMoveToLocationOrActor3D** AsyncActionPtr = AsyncMovingPawns.Find(Pawn))
	{
		UAAMoveToLocationOrActor3D* AsyncAction = *AsyncActionPtr;
		if (IsValid(AsyncAction))
		{
			AsyncAction->CancelMovement();
		}
	}
}

void UNavGridWorldSubsystem::CancelLatentActionForPawn(APawn* Pawn)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::CancelLatentActionForPawn")
	
	if (!IsValid(Pawn))
	{
		return;
	}
	
	if (int32* LatentActionUUIDPtr = LatentMovingPawns.Find(Pawn))
	{
		int32 LatentActionUUID = *LatentActionUUIDPtr;
		
		FLatentActionManager& LatentActionManager = GetWorld()->GetLatentActionManager();
		FLatentMoveToActorOrLocation3D* LatentAction = LatentActionManager.FindExistingAction<FLatentMoveToActorOrLocation3D>(Pawn, LatentActionUUID);
		if (LatentAction != nullptr)
		{
			LatentAction->CurrentMoveDirection = LatentAction->CurrentMoveDirection;
			LatentAction->Output = EMoveOutputPins::OnCanceled;
		}
	}
}

void UNavGridWorldSubsystem::ClearInvalidVolumes()
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::ClearInvalidVolumes")
	for (int32 i = RegisteredVolumes.Num()-1; i >= 0; --i)
	{
		if (!IsValid(RegisteredVolumes[i]))
		{
			RegisteredVolumes.RemoveAt(i, EAllowShrinking::No);
		}
	}
}

// TArray<FVector> UNavGridWorldSubsystem::BacktrackPath(const FNavNode& StartNode, const FNavNode& GoalNode,
// 	const TMap<FVector, FNavNode>& CheckedNodes, const FGridInfo& GridInfo) const
// {
// 	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::BacktrackPath")
// 	//expects the CheckedNodes to have all required nodes
// 	TArray<FVector> Path;
// 	Path.Reserve(GoalNode.gCost);
// 	
// 	const FNavNode* CurrentNode = &GoalNode;
// 	Path.Add(NavGridStatics::GetWorldPositionFromNode(*CurrentNode, GridInfo));
// 	
// 	while (CurrentNode && *CurrentNode != StartNode)
// 	{
// 		const FNavNode* FoundNode = CheckedNodes.Find(CurrentNode->ParentPos());
// 		if (!FoundNode)
// 		{
// 			UE_LOG(LogNavigationGrid, Error, TEXT("Tracing path resulted in invalid node. Aborting."))
// 			return {};
// 		}
// 		CurrentNode = FoundNode;
// 		Path.Add(NavGridStatics::GetWorldPositionFromNode(*CurrentNode, GridInfo));
// 	}
// 	
// 	{
// 		TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::BacktrackPath - Reversing Path")
// 		Algo::Reverse(Path);
// 	}
// 	return Path;
// }

void UNavGridWorldSubsystem::OnPathfindRequestFinished(const TArray<FVector>& Path, uint32 RequestID)
{
	--PathfindersRunning;
	if (PathfindersRunning == 0)
	{
		PathfindingLock.Unlock();
	}
	
	TScriptInterface<INavGridPathfindRequester> Requester;
	if (!RequesterMap.RemoveAndCopyValue(RequestID, Requester))
	{
		return;
	}
	
	if (!Requester.GetInterface())
	{
		return;
	}
	
	Requester.GetInterface()->OnPathfindRequestCompleted_Implementation(Path);
}

void UNavGridWorldSubsystem::DrawVectorArray(const UObject* WorldContext, const TArray<FVector>& Positions)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("NavGridStatics::DrawVectorArray")
		
	if (!IsValid(WorldContext) ||
		Positions.IsEmpty())
	{
		return;
	}
	
	UWorld* World = WorldContext->GetWorld();
	int32 j = 0;
	for (int32 i = 0; i < Positions.Num()-1; ++i)
	{
		++j;
			
		DrawDebugSphere(World, Positions[i], 100.f, 4, FColor::Blue, true);
		DrawDebugLine(World, Positions[i], Positions[j], FColor::Green, true, -1, 0, 50.f);
		DrawDebugSphere(World, Positions[j], 100.f, 4, FColor::Blue, true);
	}
	DrawDebugSphere(World, Positions[0], 150.f, 4, FColor::Green, true);
	DrawDebugSphere(World, Positions.Last(), 150.f, 4, FColor::Red, true);
	
}

void UNavGridWorldSubsystem::ResizeOctree()
{
	ClearInvalidVolumes();
	FBox NewBounds = GetOctreeBounds();
	// if (!IsOctreeValid())
	// {
	// 	Octree = MakeUnique<FPathfindingOctree>(NewBounds, MinSize);
	// 	OctreeThread = FAsyncPathfindingOctree::CreateAsyncPathfindingOctree(NewBounds, MinSize);
	// 	return;
	// }
	//
	// Octree->Resize(NewBounds, MinSize);
	
	//New Async Octree
	if (IsOctreeThreadValid())
	{
		OctreeThread.AsyncOctree->Stop();
		OctreeThread.Thread->WaitForCompletion();
	}
	OctreeThread = FAsyncPathfindingOctree::CreateAsyncPathfindingOctree(NewBounds, MinSize);
}

FBox UNavGridWorldSubsystem::GetOctreeBounds() const
{
	if (RegisteredVolumes.IsEmpty())
	{
		return FBox();
	}
	
	FVector AveragePosition = FVector::ZeroVector;
	FVector Extents;
	
	float MaxPosition = 0.f;
	float MinPosition = 0.f;
	
	for (ANavGridVolume* Volume : RegisteredVolumes)
	{
		if (!IsValid(Volume))
		{
			continue;
		}
		
		FVector VolumeLocation;
		FBoxSphereBounds Bounds = Volume->GetBounds();
		Volume->GetActorBounds(false, VolumeLocation, Extents);
		const float ThisVolumeMax = (Bounds.Origin + Bounds.BoxExtent).GetMax();
		const float ThisVolumeMin = (Bounds.Origin - Bounds.BoxExtent).GetMin();
		AveragePosition += VolumeLocation;
		if (ThisVolumeMax > MaxPosition)
		{
			MaxPosition = ThisVolumeMax;
		}
		if (ThisVolumeMin < MinPosition)
		{
			MinPosition = ThisVolumeMin;
		}
	}
	
	AveragePosition = (AveragePosition / RegisteredVolumes.Num());
	
	FVector MaxExtent = FVector(FMath::Max(abs(MinPosition), abs(MaxPosition)));
	
	return FBox(AveragePosition - MaxExtent, 
		AveragePosition + MaxExtent);
}

void UNavGridWorldSubsystem::VisualizeOctree()
{
	UWorld* World = GetWorld();
	if (!IsOctreeThreadValid() ||
		!IsValid(World))
	{
		return;
	}
	
	OctreeThread.AsyncOctree->Draw(EOctreeDrawType::Nodes, World, FColor::Orange);
	
	//Octree->DrawNodes(World, *Octree->Root, FColor::Orange);
}

void UNavGridWorldSubsystem::VisualizeOctreeGraph()
{
	UWorld* World = GetWorld();
	if (!IsOctreeThreadValid() ||
		!IsValid(World))
	{
		return;
	}
	OctreeThread.AsyncOctree->Draw(EOctreeDrawType::Edges, World, FColor::Orange);
	//Octree->DrawEdges(World, *Octree->Root, FColor::Cyan);
}

void UNavGridWorldSubsystem::VisualizeBlockedOctree()
{
	UWorld* World = GetWorld();
	if (!IsOctreeThreadValid() ||
		!IsValid(World))
	{
		return;
	}
	OctreeThread.AsyncOctree->Draw(EOctreeDrawType::BlockedNodes, World, FColor::Orange);
	//Octree->DrawBlockedNodes(World, *Octree->Root, FColor::Orange);
}


int32 UNavGridWorldSubsystem::AddPositionToOctree(const FVector& Position)
{
	return AddEntryToOctree(Position, FVector::ZeroVector);
}

int32 UNavGridWorldSubsystem::AddEntryToOctree(const FVector& Position, const FVector& Extent)
{
	TArray<int32> Entry = AddEntriesToOctree({Position}, {Extent});
	if (Entry.IsEmpty())
	{
		return -1;
	}
	return Entry[0];
}

TArray<int32> UNavGridWorldSubsystem::AddEntriesToOctree(const TArray<FVector>& Positions, const TArray<FVector>& Extents)
{
	if (Positions.Num() != Extents.Num())
	{
		return {};
	}
	
	TArray<int32> CreatedIDs;
	CreatedIDs.Reserve(Positions.Num());
	
	TArray<TSharedPtr<FOctreeEntry>> Nodes;
	Nodes.Reserve(Positions.Num());
	
	for (int32 i = 0; i < Positions.Num(); ++i)
	{
		Nodes.Add(MakeShared<FOctreeEntry>(Counter++, FBox(Positions[i]-Extents[i], Positions[i]+Extents[i]), Octree.Get()));
		CreatedIDs.Add(Counter);
	}
	
	//Octree->BatchInsert(Nodes);
	OctreeThread.AsyncOctree->AddEntries(Nodes);
	
	return CreatedIDs;
}

void UNavGridWorldSubsystem::RemoveEntryFromOctree(int32 EntryID)
{
	RemoveEntriesFromOctree({EntryID});
}

void UNavGridWorldSubsystem::RemoveEntriesFromOctree(const TArray<int32>& EntryIDs)
{
	TArray<uint32> IDs;
	IDs.Append(EntryIDs);
	
	//Octree->BatchRemove(IDs);
	OctreeThread.AsyncOctree->RemoveEntries(IDs);
}

FVector UNavGridWorldSubsystem::GetRandomPositionInOctreeBounds() const
{
	if (!IsOctreeThreadValid())
	{
		return FVector::ZeroVector;
	}
	
	const FBox& OctreeBounds = GetOctreeBounds();
	
	float RandomX = FMath::RandRange(OctreeBounds.Min.X, OctreeBounds.Max.X);
	float RandomY = FMath::RandRange(OctreeBounds.Min.Y, OctreeBounds.Max.Y);
	float RandomZ = FMath::RandRange(OctreeBounds.Min.Z, OctreeBounds.Max.Z);
	
	return FVector(RandomX, RandomY, RandomZ);
}

bool UNavGridWorldSubsystem::IsOctreeValid() const
{
	return Octree.IsValid() && Octree->Root.IsValid();
}

bool UNavGridWorldSubsystem::IsOctreeThreadValid() const
{
	return OctreeThread.Thread.IsValid() && 
		OctreeThread.AsyncOctree.IsValid() && 
			OctreeThread.AsyncOctree->CheckIsValid();
}

