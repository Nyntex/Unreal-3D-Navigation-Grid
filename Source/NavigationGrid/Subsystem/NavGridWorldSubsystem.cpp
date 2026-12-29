// Fill out your copyright notice in the Description page of Project Settings.


#include "NavGridWorldSubsystem.h"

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
	
#if WITH_EDITOR
	if (!GetWorld()->IsGameWorld())
	{
		return;
	}
#endif
	
	OctreeThread = FAsyncPathfindingOctree::CreateAsyncPathfindingOctree(FBox(-FVector::OneVector, FVector::OneVector), UNavGridDeveloperSettings::GetNavGridNodeMinSize());
	
	RegisterHandlers();
}

void UNavGridWorldSubsystem::Deinitialize()
{
	if (OctreeThread.Thread.IsValid())
	{
		OctreeThread.Thread->Kill(true);
		OctreeThread.Thread = nullptr;
	}
	if (OctreeThread.AsyncOctree.IsValid())
	{
		OctreeThread.AsyncOctree = nullptr;
	}
	
	UnregisterHandlers();
	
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

void UNavGridWorldSubsystem::FindOctreePath(const FVector& StartPos, const FVector& GoalPos, TArray<FVector>& Path)
{
	if (!IsOctreeThreadValid())
	{
		return;
	}
	
	Path.Empty();
	Path = OctreeThread.AsyncOctree->FindPath(StartPos, GoalPos);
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

void UNavGridWorldSubsystem::OnPathfindRequestFinished(const TArray<FVector>& Path, uint32 RequestID)
{
#if WITH_EDITOR
	DrawVectorArray(this, Path);
#endif
	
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
	
	if (IsOctreeThreadValid())
	{
		OctreeThread.AsyncOctree->Resize(NewBounds);
		return;
	}
	
	OctreeThread = FAsyncPathfindingOctree::CreateAsyncPathfindingOctree(NewBounds, UNavGridDeveloperSettings::GetNavGridNodeMinSize());
}

FBox UNavGridWorldSubsystem::GetOctreeBounds() const
{
	if (RegisteredVolumes.IsEmpty())
	{
		return FBox();
	}
	
	FVector AveragePosition = FVector::ZeroVector;
	FVector Extents;
	
	float MaxPosition = -FLT_MAX;
	float MinPosition = FLT_MAX;
	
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
	MaxExtent *= 0.5f;
	
	return FBox(AveragePosition - MaxExtent, 
		AveragePosition + MaxExtent);
	//return FBox(FVector(MaxPosition), FVector(MinPosition));
}

void UNavGridWorldSubsystem::VisualizeOctree()
{
#if WITH_EDITOR
	UWorld* World = GetWorld();
	if (!IsOctreeThreadValid() ||
		!IsValid(World))
	{
		return;
	}
	
	OctreeThread.AsyncOctree->Draw(EOctreeDrawType::Nodes, World, FColor::Orange);
#endif
}

void UNavGridWorldSubsystem::VisualizeOctreeGraph()
{
#if WITH_EDITOR
	UWorld* World = GetWorld();
	if (!IsOctreeThreadValid() ||
		!IsValid(World))
	{
		return;
	}
	OctreeThread.AsyncOctree->Draw(EOctreeDrawType::Edges, World, FColor::Cyan);
#endif
}

void UNavGridWorldSubsystem::VisualizeBlockedOctree()
{
#if WITH_EDITOR
	UWorld* World = GetWorld();
	if (!IsOctreeThreadValid() ||
		!IsValid(World))
	{
		return;
	}
	
	OctreeThread.AsyncOctree->Draw(EOctreeDrawType::BlockedNodes, World, FColor::Orange);
#endif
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
		CreatedIDs.Add(Counter);
		Nodes.Add(MakeShared<FOctreeEntry>(Counter++, FBox(Positions[i]-Extents[i], Positions[i]+Extents[i]), OctreeThread.AsyncOctree->Octree.Get()));
	}
	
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

void UNavGridWorldSubsystem::RegisterHandlers()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}
	
	{
		//this event is called whenever an actor is loaded or spawned
		auto Handler = FOnPostRegisterAllActorComponents::FDelegate::CreateUObject(this, &UNavGridWorldSubsystem::OnPostRegisterAllActorComponents);
		PostRegisterAllActorComponentsHandle = World->AddOnPostRegisterAllActorComponentsHandler(Handler);
	}
}

void UNavGridWorldSubsystem::UnregisterHandlers()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}
	
	World->RemoveOnPostRegisterAllActorComponentsHandler(PostRegisterAllActorComponentsHandle);
	PostRegisterAllActorComponentsHandle.Reset();
}

void UNavGridWorldSubsystem::OnPostRegisterAllActorComponents(AActor* Actor)
{
	if (!IsValid(Actor) ||
		!IsValid(Actor->GetRootComponent()) ||
		!IsOctreeThreadValid())
	{
		return;
	}
	
	if (Actor->GetRootComponent()->CanEverAffectNavigation() && 
		!Actor->IsRootComponentMovable())
	{
		FVector Origin;
		FVector Extent;
		Actor->GetActorBounds(true, Origin, Extent);
		AddEntryToOctree(Origin, Extent);
		DrawDebugBox(GetWorld(), Origin, Extent, FColor::Red, true);
	}
}

bool UNavGridWorldSubsystem::IsOctreeThreadValid() const
{
	return OctreeThread.Thread.IsValid() && 
		OctreeThread.AsyncOctree.IsValid() && 
			OctreeThread.AsyncOctree->CheckIsValid();
}

