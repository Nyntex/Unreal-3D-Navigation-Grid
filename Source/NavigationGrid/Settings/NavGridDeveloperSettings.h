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
	
	static bool GetPathFindUseIncompletePath();
	static bool GetVolumesAutoGenerateGrid();
	
protected:
	/**
	 * Should incomplete Paths be used or should pathfinding be aborted when no path has been found. Default = true 
	 */
	UPROPERTY(Config, EditAnywhere, Category="Pathfinding")
	bool bPathFindUseIncompletePath = true;
	
	/** 
	 * Whether nav grid volumes will generate the nav grid automatically
	 * when package gets dirty.
	 */
	UPROPERTY(Config, EditAnywhere, Category="Volume")
	bool bVolumesAutoGenerateGrid = true;
};
