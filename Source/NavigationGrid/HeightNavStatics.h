#pragma once

#include "NavigationGrid/AsyncAction/AAMoveToLocationOrActor3D.h"


namespace HeightNavStatics
{
	static FVector DirectionToLocation(const FVector& StartLocation, const FVector& Location)
	{
		FVector Direction = Location - StartLocation;
		Direction.Normalize();
		return Direction;
	}
};
