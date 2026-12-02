
#pragma once
#include "Volume/NavGridInfo.h"
#include "Volume/NavNode.h"

namespace NavGridStatics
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
enum class ENavGridPathFindingSuccess : uint8
{
	Success,
	Failed
};

UENUM()
enum class EShowGridType : uint8
{
	None = 0,
	Blocking = 1<<0,
	Non_Blocking = 1<<1,
	Everything = Blocking + Non_Blocking,
	MAX
};
ENUM_CLASS_FLAGS(EShowGridType)