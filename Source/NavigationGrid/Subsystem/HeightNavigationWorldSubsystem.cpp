// Fill out your copyright notice in the Description page of Project Settings.


#include "HeightNavigationWorldSubsystem.h"

#include "NavigationGrid/HeightNavStatics.h"
#include "NavigationGrid/HeightNavigation/HeightNavigationVolume.h"

UHeightNavigationWorldSubsystem* UHeightNavigationWorldSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = IsValid(WorldContextObject) ? WorldContextObject->GetWorld() : nullptr;
	if (IsValid(World))
	{
		return World->GetSubsystem<UHeightNavigationWorldSubsystem>();
	}
	return nullptr;
}

void UHeightNavigationWorldSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UHeightNavigationWorldSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UHeightNavigationWorldSubsystem::Cancel3DMovement(const UObject* WorldContext, APawn* Pawn)
{
	UHeightNavigationWorldSubsystem* Subsystem = Get(WorldContext);
	if (!IsValid(Pawn) ||
		!IsValid(Subsystem))
	{
		return;
	}
	
	Subsystem->CancelAsyncActionForPawn(Pawn);
	
	Subsystem->CancelLatentActionForPawn(Pawn);
}

void UHeightNavigationWorldSubsystem::AddMovingPawn(APawn* Pawn, UAAMoveToLocationOrActor3D* AsyncAction)
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::AddMovingPawn")
	
	UHeightNavigationWorldSubsystem* Subsystem = Get(Pawn);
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
	AsyncAction->FinishedDelegate.AddDynamic(Subsystem, &UHeightNavigationWorldSubsystem::OnAsyncActionFinished);
}

void UHeightNavigationWorldSubsystem::AddMovingPawn(APawn* Pawn, int32 LatentActionUUID)
{
	UHeightNavigationWorldSubsystem* Subsystem = Get(Pawn);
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

void UHeightNavigationWorldSubsystem::RegisterVolume(AHeightNavigationVolume* Volume)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::RegisterVolume")
	UHeightNavigationWorldSubsystem* Subsystem = Get(Volume);
	if (!IsValid(Volume) ||
		!IsValid(Subsystem))
	{
		return;
	}
	
	Subsystem->RegisteredVolumes.Add(Volume);
}

void UHeightNavigationWorldSubsystem::UnregisterVolume(AHeightNavigationVolume* Volume)
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::UnregisterVolume")
	UHeightNavigationWorldSubsystem* Subsystem = Get(Volume);
	if (!IsValid(Volume) ||
		!IsValid(Subsystem))
	{
		return;
	}
	
	Subsystem->RegisteredVolumes.Remove(Volume);
	Subsystem->ClearInvalidVolumes();
}

bool UHeightNavigationWorldSubsystem::IsPawnBeingMoved(APawn* Pawn)
{
	UHeightNavigationWorldSubsystem* Subsystem = Get(Pawn);
	if (!IsValid(Pawn) ||
		!IsValid(Subsystem))
	{
		return false;
	}
	return Subsystem->AsyncMovingPawns.Contains(Pawn) ||
		Subsystem->LatentMovingPawns.Contains(Pawn);
}

AHeightNavigationVolume* UHeightNavigationWorldSubsystem::GetNavGridVolumeForLocations(const UObject* WorldContext,
                                                                                       const FVector& StartPosition, const FVector& EndPosition)
{
	UHeightNavigationWorldSubsystem* Subsystem = Get(WorldContext);
	if (!IsValid(Subsystem))
	{
		return nullptr;
	}
	return Subsystem->GetNavGridVolumeForLocations_Internal(StartPosition, EndPosition);
}

void UHeightNavigationWorldSubsystem::OnAsyncActionFinished(UAAMoveToLocationOrActor3D* AsyncAction)
{
	if (!IsValid(AsyncAction) ||
		!IsValid(AsyncAction->MovingTarget))
	{
		return;
	}
	
	AsyncAction->FinishedDelegate.RemoveAll(this);
	AsyncMovingPawns.Remove(AsyncAction->MovingTarget);
}

AHeightNavigationVolume* UHeightNavigationWorldSubsystem::GetNavGridVolumeForLocations_Internal(const FVector& StartPosition,
                                                                                                const FVector& EndPosition) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE_STR("UHeightNavigationWorldSubsystem::GetNavGridVolumeForLocations")
	
	for(AHeightNavigationVolume* Volume : RegisteredVolumes)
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

void UHeightNavigationWorldSubsystem::CancelAsyncActionForPawn(APawn const* Pawn)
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

void UHeightNavigationWorldSubsystem::CancelLatentActionForPawn(APawn* Pawn)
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

void UHeightNavigationWorldSubsystem::ClearInvalidVolumes()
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

