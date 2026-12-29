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

float UNavGridDeveloperSettings::GetNavGridNodeMinSize()
{
	const UNavGridDeveloperSettings* Config = GetDefault<UNavGridDeveloperSettings>();
	return Config ? Config->NavGridMinSize : 100;
}

int32 UNavGridDeveloperSettings::GetEntryAddRecalcOptimizationCount()
{
	const UNavGridDeveloperSettings* Config = GetDefault<UNavGridDeveloperSettings>();
	return Config ? Config->EntryAddRecalcOptimizationCount : 30;
}

