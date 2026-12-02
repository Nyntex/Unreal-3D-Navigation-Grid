// Fill out your copyright notice in the Description page of Project Settings.


#include "NavGridDeveloperSettings.h"

FName UNavGridDeveloperSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}

FText UNavGridDeveloperSettings::GetSectionText() const
{
	return NSLOCTEXT("Nav Grid", "Nav Grid Settings", "Nav Grid");
}

FText UNavGridDeveloperSettings::GetSectionDescription() const
{
	return NSLOCTEXT("Nav Grid", "Nav Grid Settings Description", "Settings to configure the behavior of the navigation grid's volumes and pathfinding as well as debugging.");
}

bool UNavGridDeveloperSettings::GetPathFindUseIncompletePath()
{
	const UNavGridDeveloperSettings* Config = GetDefault<UNavGridDeveloperSettings>();
	return Config ? Config->bPathFindUseIncompletePath : true;
}

bool UNavGridDeveloperSettings::GetVolumesAutoGenerateGrid()
{
	const UNavGridDeveloperSettings* Config = GetDefault<UNavGridDeveloperSettings>();
	return Config ? Config->bVolumesAutoGenerateGrid : true;
}
