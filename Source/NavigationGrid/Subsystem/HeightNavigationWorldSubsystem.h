// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavigationGrid/AsyncAction/AAMoveToLocationOrActor3D.h"
#include "NavigationGrid/LatentAction/LAMoveToLocationOrActor3D.h"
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
protected:
	UFUNCTION(BlueprintCallable, BlueprintPure)
	AHeightNavigationVolume* GetNavGridVolumeForLocations_Internal(const FVector& StartPosition, const FVector& EndPosition) const;
	
	void CancelAsyncActionForPawn(APawn const* Pawn);
	void CancelLatentActionForPawn(APawn* Pawn);
	
	void ClearInvalidVolumes();
	
	UPROPERTY()
	TArray<AHeightNavigationVolume*> RegisteredVolumes;
	
	UPROPERTY()
	TMap<APawn*, UAAMoveToLocationOrActor3D*> AsyncMovingPawns{};
	
	UPROPERTY()
	TMap<APawn*, int32> LatentMovingPawns{};
};
