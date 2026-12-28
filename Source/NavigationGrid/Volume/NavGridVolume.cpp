// Fill out your copyright notice in the Description page of Project Settings.


#include "NavGridVolume.h"

#include "NavigationGrid/Subsystem/NavGridWorldSubsystem.h"


ANavGridVolume::ANavGridVolume(const FObjectInitializer& Initializer)
    : Super(Initializer)
{
    PrimaryActorTick.bCanEverTick = false;
}

void ANavGridVolume::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    
    UNavGridWorldSubsystem::RegisterVolume(this);
}

void ANavGridVolume::AddOverlappingStaticMeshesAsColliders()
{
    UNavGridWorldSubsystem* Subsystem = UNavGridWorldSubsystem::Get(this);
    if (!IsValid(Subsystem))
    {
        return;
    }
    
    TArray<AActor*> OverlappingActors;
    GetOverlappingActors(OverlappingActors);
    
    for (AActor* OverlappingActor : OverlappingActors)
    {
        if (!IsValid(OverlappingActor))
        {
            continue;
        }
        
        if (OverlappingActor->IsRootComponentMovable())
        {
            continue;
        }
        FVector Location;
        FVector Extent;
        OverlappingActor->GetActorBounds(true, Location, Extent, false);
        Subsystem->AddEntryToOctree(Location, Extent);
    }
}

void ANavGridVolume::BeginPlay()
{
    Super::BeginPlay();
    
    AddOverlappingStaticMeshesAsColliders();
}

FVector ANavGridVolume::GetExtents() const
{
    return (FVector(abs(GetActorScale().X), abs(GetActorScale().Y), abs(GetActorScale().Z)) * 100);
}
