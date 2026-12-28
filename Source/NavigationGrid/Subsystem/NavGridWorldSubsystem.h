// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavigationGrid/NavGridStatics.h"
#include "NavigationGrid/AsyncAction/AAMoveToLocationOrActor3D.h"
#include "NavigationGrid/Interfaces/NavGridPathfindRequester.h"
#include "NavigationGrid/Volume/NavGridInfo.h"
#include "NavigationGrid/Volume/NavNode.h"
#include "Octree/AsyncPathfindingOctreeThread.h"
#include "Octree/PathfindingOctree.h"
#include "Subsystems/WorldSubsystem.h"
#include "NavGridWorldSubsystem.generated.h"


class ANavGridVolume;

UCLASS()
class NAVIGATIONGRID_API UNavGridWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, meta=(WorldContext=WorldContext))
	static UNavGridWorldSubsystem* Get(const UObject* WorldContext);
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintCallable, meta=(WorldContext=WorldContext))
	static void Cancel3DMovement(const UObject* WorldContext, APawn* Pawn);
	
	static void AddMovingPawn(APawn* Pawn, UAAMoveToLocationOrActor3D* AsyncAction);
	static void AddMovingPawn(APawn* Pawn, int32 LatentActionUUID);
	
	static void RegisterVolume(ANavGridVolume* Volume);
	static void UnregisterVolume(ANavGridVolume* Volume);
	
	static bool IsPawnBeingMoved(APawn* Pawn);
	
	UFUNCTION(BlueprintCallable, BlueprintPure, meta=(WorldContext=WorldContext))
	static ANavGridVolume* GetNavGridVolumeForLocations(const UObject* WorldContext, const FVector& StartPosition, const FVector& EndPosition);
	
	UFUNCTION()
	void OnAsyncActionFinished(UAAMoveToLocationOrActor3D* AsyncAction);
	
	UFUNCTION()
	void RunPathfinder(TScriptInterface<INavGridPathfindRequester> Instigator, const FVector& StartPos, AActor* StartActor, const FVector& GoalPos, AActor* GoalActor);
	
	//Input either a world position or an actor
	//When putting in an Actor it is converted to the Actor Location
	//Actor is getting prioritized over the position so set one of them, not both
	//Returns: An Array of Vector3 where the first position is the first Node to move to
	//and the last position is the position you put in
	// UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume", meta=(ExpandEnumAsExecs="ReturnValue"))
	// void FindPath(const FVector& StartPos, AActor* StartActor, const FVector& GoalPos, AActor* GoalActor, ENavGridPathFindingSuccess& ReturnValue, TArray<FVector>& Path);

	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
	void FindOctreePath(const FVector& StartPos, const FVector& GoalPos, TArray<FVector>& Path);
	
protected:
	// void RegisterCommands();
	// void Cmd_ShowRegisteredGrids(const TArray<FString>& Args);
	
	UFUNCTION(BlueprintCallable, BlueprintPure)
	ANavGridVolume* GetNavGridVolumeForLocations_Internal(const FVector& StartPosition, const FVector& EndPosition) const;
	
	void CancelAsyncActionForPawn(APawn const* Pawn);
	void CancelLatentActionForPawn(APawn* Pawn);
	
	void ClearInvalidVolumes();
	
	// TArray<FVector> BacktrackPath(const FNavNode& StartNode, const FNavNode& GoalNode, const TMap<FVector, FNavNode>& CheckedNodes, const FGridInfo& GridInfo) const;
	void OnPathfindRequestFinished(const TArray<FVector>& Path, uint32 RequestID);
	
	UFUNCTION(BlueprintCallable)
	static void DrawVectorArray(const UObject* WorldContext, const TArray<FVector>& Positions);
protected:
	UPROPERTY()
	TArray<ANavGridVolume*> RegisteredVolumes;
	
	UPROPERTY()
	TMap<APawn*, UAAMoveToLocationOrActor3D*> AsyncMovingPawns{};
	
	UPROPERTY()
	TMap<APawn*, int32> LatentMovingPawns{};
	
	TArray<IConsoleCommand*> RegisteredConsoleCommands;
	
	FCriticalSection PathfindingLock{};
	int32 PathfindersRunning = 0;
	uint32 NextRequestID = 0;
	TMap<uint32, TScriptInterface<INavGridPathfindRequester>> RequesterMap{};
	
	void ResizeOctree();
	FBox GetOctreeBounds() const;
	float MinSize = 125;
	
	UFUNCTION(BlueprintCallable)
	void VisualizeOctree();
	UFUNCTION(BlueprintCallable)
	void VisualizeOctreeGraph();
	UFUNCTION(BlueprintCallable)
	void VisualizeBlockedOctree();
	
	UFUNCTION(BlueprintCallable, meta=(AutoCreateRefTerm="Position"))
	int32 AddPositionToOctree(const FVector& Position);
	
	UFUNCTION(BlueprintCallable)
	int32 AddEntryToOctree(const FVector& Position, const FVector& Extent);
	UFUNCTION(BlueprintCallable)
	TArray<int32> AddEntriesToOctree(const TArray<FVector>& Positions, const TArray<FVector>& Extents);
	
	UFUNCTION(BlueprintCallable)
	void RemoveEntryFromOctree(int32 EntryID);
	UFUNCTION(BlueprintCallable)
	void RemoveEntriesFromOctree(const TArray<int32>& EntryIDs);
	
	UFUNCTION(BlueprintPure, BlueprintCallable)
	FVector GetRandomPositionInOctreeBounds() const;
	
	int32 Counter;
	TUniquePtr<FPathfindingOctree> Octree;
	
	FAsyncPathfindingOctreeThread OctreeThread;
	
	bool IsOctreeValid() const;
	bool IsOctreeThreadValid() const;
};
