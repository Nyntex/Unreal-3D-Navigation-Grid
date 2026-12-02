// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "UObject/Interface.h"
#include "NavGridPathfindRequester.generated.h"

UINTERFACE()
class UNavGridPathfindRequester : public UInterface
{
	GENERATED_BODY()
};

class NAVIGATIONGRID_API INavGridPathfindRequester
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Nav Grid")
	void OnPathfindRequestCompleted(const TArray<FVector>& Path);
};
