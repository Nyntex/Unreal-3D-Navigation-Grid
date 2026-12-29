// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Engine/DeveloperSettings.h"
#include "NavGridDeveloperSettings.generated.h"


UCLASS(Config=Game, DefaultConfig)
class NAVIGATIONGRID_API UNavGridDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	virtual FName GetCategoryName() const;
#if WITH_EDITOR
	virtual FText GetSectionText() const override;
	virtual FText GetSectionDescription() const override;
#endif
	
	static float GetNavGridNodeMinSize();
	static int32 GetEntryAddRecalcOptimizationCount();
	
protected:
	/**
	 * The minimum node size for the octree
	 * lower values result in an exponential increase in ram usage and 
	 * potential lag spikes of multiple seconds
	 */
	UPROPERTY(Config, EditAnywhere, Category="Octree")
	float NavGridMinSize = 100;

	/**
	 * The octree recalculates only the nodes that changed whenever
	 * a new entry is added. 
	 * When adding entries in batches it may become a problem because
	 * the calculation is exponentially expensive.
	 * The higher this number the more entries are to be in the active changelist
	 * of the octree before it recalculates.
	 * 30 is default and usually a good middleground between expensive calculation
	 * and speed of adding new entries.
	 */
	UPROPERTY(Config, EditAnywhere, Category="Octree")
	int32 EntryAddRecalcOptimizationCount = 30;
};
