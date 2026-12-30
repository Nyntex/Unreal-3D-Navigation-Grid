// Copyright (c) 2026, Floyd Seiffert

#pragma once

namespace NavGridStatics
{
	static FVector DirectionToLocation(const FVector& StartLocation, const FVector& Location)
	{
		FVector Direction = Location - StartLocation;
		Direction.Normalize();
		return Direction;
	}
};