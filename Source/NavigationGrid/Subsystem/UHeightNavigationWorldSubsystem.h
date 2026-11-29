// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NavigationGrid/AsyncAction/AAMoveToLocationOrActor3D.h"
#include "NavigationGrid/LatentAction/LAMoveToLocationOrActor3D.h"
#include "Subsystems/WorldSubsystem.h"
#include "UHeightNavigationWorldSubsystem.generated.h"


UCLASS()
class NAVIGATIONGRID_API UUHeightNavigationWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
protected:
	UPROPERTY()
	TMap<APawn*, UAAMoveToLocationOrActor3D*> CurrentMovingObjects{};
	
	UPROPERTY()
	TArray<TPair<APawn*, FLatentMoveToActorOrLocation3D*>> CurrentMovingPawns{};
	
	UPROPERTY()
	TMap<uint32, FLatentMoveToActorOrLocation3D*> CurrentMovingIds{};
};
