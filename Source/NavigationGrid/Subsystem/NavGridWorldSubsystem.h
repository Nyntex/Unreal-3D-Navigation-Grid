// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavigationGrid/AsyncAction/AAMoveToLocationOrActor3D.h"
#include "NavigationGrid/Interfaces/NavGridPathfindRequester.h"
#include "Octree/AsyncPathfindingOctreeThread.h"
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
	
	UFUNCTION()
	void OnAsyncActionFinished(UAAMoveToLocationOrActor3D* AsyncAction);
	
	UFUNCTION()
	void RunPathfinder(TScriptInterface<INavGridPathfindRequester> Instigator, const FVector& StartPos, AActor* StartActor, const FVector& GoalPos, AActor* GoalActor);
	
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
	void FindOctreePath(const FVector& StartPos, const FVector& GoalPos, TArray<FVector>& Path);
	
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
	
protected:
	void RegisterHandlers();
	void UnregisterHandlers();
	
	//Add all spawned actors/components to the octree if relevant
	UFUNCTION()
	void OnPostRegisterAllActorComponents(AActor* Actor);
	
	void CancelAsyncActionForPawn(APawn const* Pawn);
	void CancelLatentActionForPawn(APawn* Pawn);
	
	void ClearInvalidVolumes();
	
	void OnPathfindRequestFinished(const TArray<FVector>& Path, uint32 RequestID);
	
#if WITH_EDITOR
	UFUNCTION(BlueprintCallable)
	static void DrawVectorArray(const UObject* WorldContext, const TArray<FVector>& Positions);
#endif
protected:
	UPROPERTY()
	TArray<ANavGridVolume*> RegisteredVolumes;
	
	UPROPERTY()
	TMap<APawn*, UAAMoveToLocationOrActor3D*> AsyncMovingPawns{};
	
	UPROPERTY()
	TMap<APawn*, int32> LatentMovingPawns{};
	
	uint32 NextRequestID = 0;
	TMap<uint32, TScriptInterface<INavGridPathfindRequester>> RequesterMap{};

	void ResizeOctree();
	FBox GetOctreeBounds() const;
	float MinSize = 100;
	
	int32 Counter;
	
	FAsyncPathfindingOctreeThread OctreeThread;
	
	FDelegateHandle PostRegisterAllActorComponentsHandle;
	
	bool IsOctreeThreadValid() const;
};
