// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavigationGrid/HeightNavStatics.h"
#include "NavigationGrid/AsyncAction/AAMoveToLocationOrActor3D.h"
#include "NavigationGrid/LatentAction/LAMoveToLocationOrActor3D.h"
#include "NavigationGrid/Volume/NavGridInfo.h"
#include "NavigationGrid/Volume/NavNode.h"
#include "Subsystems/WorldSubsystem.h"
#include "HeightNavigationWorldSubsystem.generated.h"


class AHeightNavigationVolume;

UCLASS()
class NAVIGATIONGRID_API UHeightNavigationWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, meta=(WorldContext=WorldContext))
	static UHeightNavigationWorldSubsystem* Get(const UObject* WorldContext);
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintCallable, meta=(WorldContext=WorldContext))
	static void Cancel3DMovement(const UObject* WorldContext, APawn* Pawn);
	
	static void AddMovingPawn(APawn* Pawn, UAAMoveToLocationOrActor3D* AsyncAction);
	static void AddMovingPawn(APawn* Pawn, int32 LatentActionUUID);
	
	static void RegisterVolume(AHeightNavigationVolume* Volume);
	static void UnregisterVolume(AHeightNavigationVolume* Volume);
	
	static bool IsPawnBeingMoved(APawn* Pawn);
	
	UFUNCTION(BlueprintCallable, BlueprintPure, meta=(WorldContext=WorldContext))
	static AHeightNavigationVolume* GetNavGridVolumeForLocations(const UObject* WorldContext, const FVector& StartPosition, const FVector& EndPosition);
	
	UFUNCTION()
	void OnAsyncActionFinished(UAAMoveToLocationOrActor3D* AsyncAction);
	
	//Input either a world position or an actor
	//When putting in an Actor it is converted to the Actor Location
	//Actor is getting prioritized over the position so set one of them, not both
	//Returns: An Array of Vector3 where the first position is the first Node to move to
	//and the last position is the position you put in
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume", meta=(ExpandEnumAsExecs="ReturnValue"))
	void FindPath(const FVector& StartPos, AActor* StartActor, const FVector& GoalPos, AActor* GoalActor, NavGridPathFindingSuccess& ReturnValue, TArray<FVector>& Path);

protected:
	UFUNCTION(BlueprintCallable, BlueprintPure)
	AHeightNavigationVolume* GetNavGridVolumeForLocations_Internal(const FVector& StartPosition, const FVector& EndPosition) const;
	
	void CancelAsyncActionForPawn(APawn const* Pawn);
	void CancelLatentActionForPawn(APawn* Pawn);
	
	void ClearInvalidVolumes();
	
	TArray<FVector> BacktrackPath(const FNavNode& StartNode, const FNavNode& GoalNode, const TMap<FVector, FNavNode>& CheckedNodes, const FGridInfo& GridInfo) const;
	
	UPROPERTY()
	TArray<AHeightNavigationVolume*> RegisteredVolumes;
	
	UPROPERTY()
	TMap<APawn*, UAAMoveToLocationOrActor3D*> AsyncMovingPawns{};
	
	UPROPERTY()
	TMap<APawn*, int32> LatentMovingPawns{};
};
