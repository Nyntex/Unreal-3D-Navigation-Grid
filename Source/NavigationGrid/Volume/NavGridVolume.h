// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Grid.h"
#include "NavGridInfo.h"
#include "GameFramework/Volume.h"
#include "NavNode.h"
#include "NavigationGrid/NavGridStatics.h"
#include "NavGridVolume.generated.h"


UCLASS(HideCategories=(BrushSettings))
class NAVIGATIONGRID_API ANavGridVolume : public AVolume
{
	GENERATED_BODY()
	
	typedef TArray<F_YLayer> FGrid;
	//Functions
public:
	ANavGridVolume(const FObjectInitializer& Initializer);
	
	void DrawBox(const FVector& Pos, const FColor& Color, float Duration = 0.5f) const;

	virtual void Tick(float DeltaSeconds) override;
	void RenderGrid(float Duration = 0.4f);
	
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
	
	float CalculateHeuristicDistance(float X, float Y, float Z, const FNavNode& GoalNode);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Height Navigation Volume")
	static bool IsInsideVolume(const FVector& Position, const FGridInfo& GridInfo);

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Height Navigation Volume")
	void ClearGrid();
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Height Navigation Volume")
	void ShowGrid();
	void SetShowGridType(EShowGridType ShowType = EShowGridType::Everything);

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
	
	FVector GetWorldPositionFromNode(const FNavNode& Node) const;
	
	virtual void PostInitializeComponents() override;
	
#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
#endif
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

	UPROPERTY(BlueprintReadOnly)
	TArray<F_YLayer> NavNodeGrid = FGrid();
	FGridInfo GridInfo {};
	TArray<FVector> UnblockedNodes = {};
	EShowGridType ShowGridType = EShowGridType::None;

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
	TArray<ANavGridVolume*> OverlappingVolumes = TArray<ANavGridVolume*>();
	
	friend class UNavGridWorldSubsystem;
};
