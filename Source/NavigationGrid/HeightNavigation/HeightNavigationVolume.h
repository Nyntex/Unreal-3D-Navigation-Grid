// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "GameFramework/Volume.h"
#include "NavNode.h"
#include "HeightNavigationVolume.generated.h"

UENUM()
enum class Get_Success : uint8
{
    Success,
	Failed
};

USTRUCT(BlueprintType, Blueprintable)
struct F_ZLayer
{
    GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly)
	TArray<FNavNode> zLayer = TArray<FNavNode>();

	FNavNode& operator[](int32 i)
	{
		return zLayer[i];
	}

	const FNavNode& operator[](int32 i) const
	{
		return zLayer[i];
	}

	int Num() const
	{
		return zLayer.Num();
	}
	
	bool IsEmpty() const
	{
		return zLayer.IsEmpty();
	}
};


USTRUCT(BlueprintType, Blueprintable)
struct F_YLayer
{
    GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly)
	TArray<F_ZLayer> yLayer = TArray<F_ZLayer>();

	F_ZLayer& operator[](int32 i)
	{
		return yLayer[i];
	}

	const F_ZLayer& operator[](int32 i) const
	{
		return yLayer[i];
	}

	int Num() const
	{
		return yLayer.Num();
	}
	
	bool IsEmpty() const
	{
		return yLayer.IsEmpty();
	}
};


USTRUCT(BlueprintType)
struct FGridInfo
{
	GENERATED_BODY()
	
	FGridInfo(){}
	FGridInfo& operator=(const FGridInfo& Other)
	{
		Nodes = Other.Nodes;
		GridTransform = Other.GridTransform;
		Extents = Other.Extents;
		GridStartPosition = Other.GridStartPosition;
		GridEndPosition = Other.GridEndPosition;
		DistanceBetweenNodes = Other.DistanceBetweenNodes;
		GridPtr = Other.GridPtr;
		bValid = Other.bValid;
		
		return *this;
	}
	
	FGridInfo(const FGridInfo& Other)
		: Nodes(Other.Nodes), GridTransform(Other.GridTransform), Extents(Other.Extents), GridStartPosition(Other.GridStartPosition), 
		GridEndPosition(Other.GridEndPosition), DistanceBetweenNodes(Other.DistanceBetweenNodes), GridPtr(Other.GridPtr), bValid(Other.bValid)
	{}
	
	FGridInfo(const FVector& InNodes, const FTransform& InTransform, const FVector& InExtents, const FVector& InStartPosition, const FVector& InEndPosition, float InDistance, const TArray<F_YLayer>* InGrid)
		: Nodes(InNodes), GridTransform(InTransform), Extents(InExtents), GridStartPosition(InStartPosition), GridEndPosition(InEndPosition), DistanceBetweenNodes(InDistance), GridPtr(InGrid)
	{
		bValid = GridPtr ? true : false;
	}
	
	FVector Nodes = FVector::ZeroVector;
	
	FTransform GridTransform = FTransform::Identity;
	
	FVector Extents = FVector::ZeroVector;
	
	FVector GridStartPosition = FVector::ZeroVector;
	
	FVector GridEndPosition = FVector::ZeroVector;
	
	float DistanceBetweenNodes = 800.f;
	
	const TArray<F_YLayer>* GridPtr = nullptr;
	
	bool bValid = false;
	
	const TArray<F_YLayer>& Grid() const
	{
		ensure(GridPtr);
		
		return *GridPtr;
	}
	
	FVector GetForwardVector() const
	{
		return GridTransform.TransformVectorNoScale(FVector::ForwardVector);
	}
	
	FVector GetRightVector() const
	{
		return GridTransform.TransformVectorNoScale(FVector::RightVector);
	}
	
	FVector GetUpVector() const
	{
		return GridTransform.TransformVectorNoScale(FVector::UpVector);
	}
};


UCLASS(HideCategories=(BrushSettings))
class NAVIGATIONGRID_API AHeightNavigationVolume : public AVolume
{
	GENERATED_BODY()
	
	typedef TArray<F_YLayer> FGrid;
	//Functions
public:
	AHeightNavigationVolume(const FObjectInitializer& Initializer);
	
	void DrawBox(const FVector& Pos, const FColor& Color) const;

	//Grid Functions
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Height Navigation Volume")
	void GenerateNavNodeGrid();
	void SetupNeighbors();
	void GetNeighbors(const FNavNode& Node, const FGrid& Grid, TArray<FNavNode>& Neighbors);
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
    FVector GetExtents() const;
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
	bool IsGridEmpty() const;
	void InitializeNodeCount();
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
	FVector GetRandomMovablePosition();

	//Input either a world position or an actor
	//When putting in an Actor it is converted to the Actor Location
	//Actor is getting prioritized over the position so set one of them, not both
	//Returns: An Array of Vector3 where the first position is the first Node to move to
	//and the last position is the position you put in
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume", meta=(ExpandEnumAsExecs="ReturnValue"))
	void GetPath(const FVector& StartPos, AActor* StartActor, const FVector& GoalPos, AActor* GoalActor, Get_Success& ReturnValue, TArray<FVector>& Path);
	TArray<FVector> TracePath(const FGrid& Grid, const FNavNode& GoalNode);
	float CalculateHeuristicDistance(float X, float Y, float Z, const FNavNode& GoalNode);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Height Navigation Volume")
	static bool IsInsideVolume(const FVector& Position, const FGridInfo& GridInfo);

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Height Navigation Volume")
	void ClearGrid();
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Height Navigation Volume")
	void ShowGrid();

	//Is the position of the node inside the the boundaries or not
	static bool IsNodeValid(const FNavNode& Node, const FGrid& Grid);
	static bool IsNodeValid(int32 X, int32 Y, int32 Z, const FGrid& Grid);

	//Is the position inside the grid unblocked and therefore able to be moved to
	static bool IsUnblocked(const FNavNode& Node, const FGrid& Grid);
	static bool IsUnblocked(int32 X, int32 Y, int32 Z, const FGrid& Grid);

	//Is the given node at the same position as the goal Node
	static bool IsDestination(const FNavNode& Node, const FNavNode& Goal);
	static bool IsDestination(int32 X, int32 Y, int32 Z, const FNavNode& Goal);

	static bool IsGridValid(const FGrid& Grid);
	
	FNavNode& GetNavNode(const FVector& GridPosition);
	
	static int32 GetGridWidth(const FGrid& Grid);
	static int32 GetGridDepth(const FGrid& Grid);
	static int32 GetGridHeight(const FGrid& Grid);
	static FVector GetGridSize(const FGrid& Grid);
	
	const FGridInfo& GetGridInfo();
	
	//Takes the world position and sets it into context of the grid and
	//returns a Node that as closest to the given point
	static FNavNode GetNodeFromPosition(const FVector& Position, const FGridInfo& GridInfo);

	//Converts the position of a Node to world position
	
	static FVector GetWorldPositionFromNode(const FNavNode& Node, const FGridInfo& GridInfo);
	FVector GetWorldPositionFromNode(const FNavNode& Node) const;
	
	virtual void PostInitializeComponents() override;
protected:
	virtual void BeginPlay() override;
	
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Height Navigation Volume")
	FGridInfo MakeGridInfo() const;
	void EnsureGridInfoIsSet();
	//updates the grid info for when data gets invalidated (Later when using dynamic colliders)
	void UpdateGridInfo();
	
	//Member
public:
	UPROPERTY(EditAnywhere, Category="Height Navigation Volume", meta=(Units="cm"), BlueprintReadOnly)
	float DistanceBetweenNodes = 800;

protected:
	UPROPERTY(EditInstanceOnly, Category = "Height Navigation Volume")
	bool ShowDebugSettings = false;

	//UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "showDebugSettings==true", EditConditionHides))
	FGrid NavNodeGrid = FGrid();
	FGridInfo GridInfo {};
	TArray<FVector> UnblockedNodes = {};

	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	FVector StartPosition = FVector();
	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	FVector EndPosition = FVector();
	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	FVector EndNode = FVector();

	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	int32 xNodes{ 0 };
	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	int32 yNodes{ 0 };
	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
    int32 zNodes{ 0 };

	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	TArray<AHeightNavigationVolume*> OverlappingVolumes = TArray<AHeightNavigationVolume*>();
};
