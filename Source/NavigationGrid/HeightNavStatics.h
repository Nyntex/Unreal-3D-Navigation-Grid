
#pragma once
#include "Volume/NavGridInfo.h"
#include "Volume/NavNode.h"

namespace HeightNavStatics
{
	static FVector DirectionToLocation(const FVector& StartLocation, const FVector& Location)
	{
		FVector Direction = Location - StartLocation;
		Direction.Normalize();
		return Direction;
	}
	
	static FVector GetWorldPositionFromNode(const FNavNode& Node, const FGridInfo& GridInfo)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE_STR("HeightNavStatics::GetWorldPositionFromNode")
    
		FVector x = GridInfo.GridTransform.TransformVectorNoScale(FVector::ForwardVector) * GridInfo.DistanceBetweenNodes * Node.X;
		FVector y = GridInfo.GridTransform.TransformVectorNoScale(FVector::RightVector) * GridInfo.DistanceBetweenNodes * Node.Y;
		FVector z = GridInfo.GridTransform.TransformVectorNoScale(FVector::UpVector) * GridInfo.DistanceBetweenNodes * Node.Z;

		return GridInfo.GridStartPosition + x + y + z;
	}
};

UENUM()
enum class NavGridPathFindingSuccess : uint8
{
	Success,
	Failed
};
