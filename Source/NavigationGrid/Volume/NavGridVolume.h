// Copyright (c) 2026, Floyd Seiffert

#pragma once

#include "GameFramework/Volume.h"
#include "NavGridVolume.generated.h"


UCLASS(HideCategories=(BrushSettings))
class NAVIGATIONGRID_API ANavGridVolume : public AVolume
{
	GENERATED_BODY()
	
public:
	ANavGridVolume(const FObjectInitializer& Initializer);
	
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
    FVector GetExtents() const;
	
	virtual void PostInitializeComponents() override;
	void AddOverlappingStaticMeshesAsColliders();
	
protected:
	virtual void BeginPlay() override;
};
