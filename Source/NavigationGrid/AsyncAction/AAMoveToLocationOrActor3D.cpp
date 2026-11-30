// Fill out your copyright notice in the Description page of Project Settings.


#include "AAMoveToLocationOrActor3D.h"

#include "NavigationGrid/NavigationGrid.h"
#include "NavigationGrid/Subsystem/HeightNavigationWorldSubsystem.h"

UAAMoveToLocationOrActor3D* UAAMoveToLocationOrActor3D::MoveToLocationOrActor3D(const UObject* WorldContext, APawn* Pawn, FVector Location)
{
	UAAMoveToLocationOrActor3D* Action = NewObject<UAAMoveToLocationOrActor3D>();
	Action->MovingTarget = Pawn;
	Action->LocationToMoveTo = Location;

	if (UHeightNavigationWorldSubsystem::IsPawnBeingMoved(Pawn))
	{
		UHeightNavigationWorldSubsystem::Cancel3DMovement(WorldContext, Pawn);
	}
	
	UHeightNavigationWorldSubsystem::AddMovingPawn(Pawn, Action);

	return Action;
}

void UAAMoveToLocationOrActor3D::Activate()
{
	if (!IsValid(MovingTarget))
	{
		OnFailed.Broadcast();
		FinishMovement();
		return;
	}
	
	Super::Activate();
}

void UAAMoveToLocationOrActor3D::CancelMovement()
{
	OnCanceled.Broadcast();
	FinishMovement();
}

void UAAMoveToLocationOrActor3D::Tick(float DeltaTime)
{
	if (!IsValid(MovingTarget))
	{
		return;
	}
	
	UpdateMove(DeltaTime);
	OnMove.Broadcast();
}

void UAAMoveToLocationOrActor3D::UpdateMove(float DeltaTime)
{
	UE_LOG(LogNavigationGrid, VeryVerbose, TEXT("[UAAMoveToLocationOrActor3D::UpdateMove] - Still todo"));
}

void UAAMoveToLocationOrActor3D::FinishMovement()
{
	FinishedDelegate.Broadcast(this);
	MovingTarget = nullptr;
	SetReadyToDestroy();
}
