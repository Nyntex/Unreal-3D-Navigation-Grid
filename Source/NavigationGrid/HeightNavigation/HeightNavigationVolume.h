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

	FNavNode& operator[](int i)
	{
		return zLayer[i];
	}

	const FNavNode& operator[](int i) const
	{
		return zLayer[i];
	}

	int Num() const
	{
		return zLayer.Num();
	}
};

USTRUCT(BlueprintType, Blueprintable)
struct F_YLayer
{
    GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly)
	TArray<F_ZLayer> yLayer = TArray<F_ZLayer>();

	F_ZLayer& operator[](int i)
	{
		return yLayer[i];
	}

	const F_ZLayer& operator[](int i) const
	{
		return yLayer[i];
	}

	int Num() const
	{
		return yLayer.Num();
	}
};

/**
 * 
 */
UCLASS()
class NAVIGATIONGRID_API AHeightNavigationVolume : public AVolume
{
	GENERATED_BODY()

	//Functions
public:
	void DrawBox(const FVector& Pos, const FColor& Color) const;

	//Grid Functions
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Height Navigation Volume")
	void GenerateNavNodeGrid();
	void SetupNeighbors();
	void GetNeighbors(const FNavNode& Node, const TArray<F_YLayer>& Grid, TArray<FNavNode>& Neighbors);
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
    FVector GetExtents() const;
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
	bool IsGridEmpty() const;
	void InitializeNodeCount();
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
	FVector GetRandomMovablePosition() const;

	//Input either a world position or an actor
	//When putting in an Actor it is converted to the Actor Location
	//Actor is getting prioritized over the position so set one of them, not both
	//Returns: An Array of Vector3 where the first position is the first Node to move to
	//and the last position is the position you put in
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume", meta=(ExpandEnumAsExecs="ReturnValue"))
	void GetPath(const FVector& StartPos, AActor* StartActor, const FVector& GoalPos, AActor* GoalActor, Get_Success& ReturnValue, TArray<FVector>& Path);
	TArray<FVector> TracePath(TArray<F_YLayer> Grid, FNavNode GoalNode);
	float CalculateH(float X, float Y, float Z, FNavNode Goal);
	UFUNCTION(BlueprintCallable, Category = "Height Navigation Volume")
	bool IsInsideVolume(FVector Position) const;

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Height Navigation Volume")
	void ClearGrid();
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Height Navigation Volume")
	void ShowGrid();

	//Is the position of the node inside the the boundaries or not
	bool IsNodeValid(const FNavNode& Node) const;
	bool IsNodeValid(int X, int Y, int Z) const ;

	//Is the position inside the grid unblocked and therefore able to be moved to
	bool IsUnblocked(FNavNode Node);
	bool IsUnblocked(int X, int Y, int Z);

	//Is the given node at the same position as the goal Node
	bool IsDestination(FNavNode Node, FNavNode Goal) const;
	bool IsDestination(int X, int Y, int Z, FNavNode Goal) const;

	//Takes the world position and sets it into context of the grid and
	//returns a Node that as closest to the given point
	FNavNode GetNodeFromPosition(FVector Position, TArray<F_YLayer> Grid);

	//Converts the position of a Node to world position
	FVector GetWorldPositionFromNode(FNavNode Node) const;

	FVector GetGridSize() const;

	//Checks which nav grid fits for both given positions, returns null if there is no valid nav Grid for the given position
	UFUNCTION(BlueprintCallable, meta=(WorldContext="WorldContext"), Category="Height Navigation Volume", BlueprintPure)
	static AHeightNavigationVolume* EvaluateNavGrid(UObject* WorldContext, FVector StartPosition, FVector EndPosition);
	
protected:
	void BeginPlay() override;
	
	
	//Member
public:
	UPROPERTY(EditAnywhere, Category="Height Navigation Volume", meta=(Units="cm"), BlueprintReadOnly)
	float DistanceBetweenNodes = 800;

protected:
	UPROPERTY(EditInstanceOnly, Category = "Height Navigation Volume")
	bool ShowDebugSettings = false;

	//UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "showDebugSettings==true", EditConditionHides))
	TArray<F_YLayer> NavNodeGrid = TArray<F_YLayer>();

	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	FVector StartPosition = FVector();
	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	FVector EndPosition = FVector();
	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	FVector EndNode = FVector();

	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	int xNodes{ 0 };
	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	int yNodes{ 0 };
	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
    int zNodes{ 0 };

	UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "ShowDebugSettings==true", EditConditionHides))
	TArray<AHeightNavigationVolume*> overlappingVolumes = TArray<AHeightNavigationVolume*>();

	//UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "showDebugSettings==true", EditConditionHides))
	//int steps = 0;

	/*
	//UPROPERTY(EditInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "showDebugSettings==true", EditConditionHides))
	//TArray<float> anglesToPoint = TArray<float>();
	//UPROPERTY(EditInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "showDebugSettings==true", EditConditionHides))
	//FVector testPosition = FVector();

	//UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "showDebugSettings==true", EditConditionHides))
	//TArray<FVector> debugPath = TArray<FVector>();
	//UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "showDebugSettings==true", EditConditionHides))
	//TArray<FNavNode> pathNodes = TArray<FNavNode>();
	//UPROPERTY(VisibleInstanceOnly, Category = "Height Navigation Volume", meta = (EditCondition = "showDebugSettings==true", EditConditionHides))
	//TArray<FNavNode> testedNodes = TArray<FNavNode>();
	*/
};
