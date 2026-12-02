// Fill out your copyright notice in the Description page of Project Settings.


#include "NavGridVolume.h"

#include "Kismet/KismetSystemLibrary.h"
#include "NavigationGrid/NavigationGrid.h"
#include "NavigationGrid/Settings/NavGridDeveloperSettings.h"
#include "NavigationGrid/Subsystem/NavGridWorldSubsystem.h"


ANavGridVolume::ANavGridVolume(const FObjectInitializer& Initializer)
    : Super(Initializer)
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.4f;
}

void ANavGridVolume::DrawBox(const FVector& Pos, const FColor& Color, float Duration) const
{
#if !UE_BUILD_SHIPPING
    static FVector Size = FVector(25, 25, 25);
    DrawDebugBox(GetWorld(), Pos, Size, Color, false, Duration, 0, 15);
#endif
}

void ANavGridVolume::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    
    RenderGrid();
}

void ANavGridVolume::RenderGrid(float Duration)
{
    EnsureGridInfoIsSet();
    for(int32 X = 0; X < xNodes; X++)
    {
        for(int32 Y = 0; Y < yNodes; Y++)
        {
            for(int32 Z = 0; Z < zNodes; Z++)
            {
                const FNavNode& CurrentNode = NavNodeGrid[X][Y][Z];
                FVector WorldPosition = GetWorldPositionFromNode(CurrentNode);
                
                if ((ShowGridType & EShowGridType::Everything) == EShowGridType::Everything ||
                    (CurrentNode.bBlocked && (ShowGridType & EShowGridType::Blocking) == EShowGridType::Blocking) ||
                    (!CurrentNode.bBlocked && (ShowGridType & EShowGridType::Non_Blocking) == EShowGridType::Non_Blocking))
                {
                    DrawBox(WorldPosition, CurrentNode.bBlocked == true ? FColor::Red : FColor::Green, Duration);
                }
            }
        }
    }
}

void ANavGridVolume::GenerateNavNodeGrid()
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::GenerateNavNodeGrid")
    ClearGrid();

    InitializeNodeCount();
    
    StartPosition = GetActorLocation() + GetTransform().TransformVectorNoScale(-GetExtents());
    EndPosition =  GetActorLocation() + GetTransform().TransformVectorNoScale(GetExtents());

    //Reserving space for less resizing, since we already know the size of all 3 arrays
    EnsureGridInfoIsSet();
    NavNodeGrid.Reserve(xNodes);
    for (int32 X = 0; X < xNodes; ++X)
    {
        NavNodeGrid.Add(F_YLayer());
        NavNodeGrid[X].yLayer.Reserve(yNodes);
        for (int32 Y = 0; Y < yNodes; ++Y)
        {
            NavNodeGrid[X].yLayer.Add(F_ZLayer());
            NavNodeGrid[X][Y].zLayer.Reserve(zNodes);
            for (int32 Z = 0; Z < zNodes; ++Z)
            {
                FNavNode Node{};
                Node.X = X;
                Node.Y = Y;
                Node.Z = Z;

                TArray<AActor*> CollidingActors;
                FVector NodeWorldPosition = GetWorldPositionFromNode(Node);
                if (UKismetSystemLibrary::BoxOverlapActors(this, NodeWorldPosition, FVector(DistanceBetweenNodes / 4), { ObjectTypeQuery1, ObjectTypeQuery2 }, nullptr, { this }, CollidingActors))
                {
                    Node.bBlocked = true;
#if WITH_EDITOR
                    DrawDebugBox(GetWorld(), NodeWorldPosition, FVector(DistanceBetweenNodes / 4), FColor::Red, false, 5);
#endif
                }

                NavNodeGrid[X][Y].zLayer.Add(Node);

            }
        }
    }
    if (NavNodeGrid.IsEmpty())
    {
        return;
    }
    DrawBox(StartPosition, FColor::Green);
    DrawBox(EndPosition, FColor::Cyan);
    //StartPosition = GetWorldPositionFromNode(NavNodeGrid[0][0][0]);
    //EndPosition = GetActorForwardVector() * GetExtents().X + GetActorRightVector() * GetExtents().Y + GetActorUpVector() * GetExtents().Z + GetActorLocation();

    SetupNeighbors();
    //ShowGrid();
    
#if WITH_EDITOR
    UWorld* World = GetWorld();
    if (World->IsEditorWorld())
    {
        Modify();
    }
#endif
}

void ANavGridVolume::SetupNeighbors()
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::SetupNeighbors")
    if (IsGridEmpty())
    {
        return;
    }

    TArray<FNavNode> Neighbors = TArray<FNavNode>();

    EnsureGridInfoIsSet();
    for (int32 X = 0; X < xNodes; ++X)
    {
        for (int32 Y = 0; Y < yNodes; ++Y)
        {
            for (int32 Z = 0; Z < zNodes; ++Z)
            {
                Neighbors.Empty();
                GetNeighbors(NavNodeGrid[X][Y][Z], NavNodeGrid, Neighbors);

                FVector Start = GetWorldPositionFromNode(NavNodeGrid[X][Y][Z]);
                for(const FNavNode& Neighbor : Neighbors)
                {
                    
                    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::SetupNeighbors - Neighbor Step")
                    
                    FVector End = GetWorldPositionFromNode(Neighbor);

                    FCollisionQueryParams TraceParams = FCollisionQueryParams(FName(TEXT("trace")), true, this);
                    TraceParams.bTraceComplex = true;
                    TraceParams.bReturnPhysicalMaterial = false;
                    TraceParams.bFindInitialOverlaps = false;
                    FHitResult Result(ForceInit);
                    FHitResult ResultReversed(ForceInit);

                    GetWorld()->LineTraceSingleByChannel(Result, Start, End, ECC_WorldStatic, TraceParams);
                    GetWorld()->LineTraceSingleByChannel(ResultReversed, End, Start, ECC_WorldStatic, TraceParams);

#if WITH_EDITOR
                    DrawDebugLine(GetWorld(), Start, End, Result.bBlockingHit || ResultReversed.bBlockingHit ? FColor::Red : FColor::Green, false, 5);
#endif

                    if(!Result.bBlockingHit && !ResultReversed.bBlockingHit && !Neighbor.bBlocked)
                    {
                        NavNodeGrid[X][Y][Z].Neighbors.Add(FVector(Neighbor.X, Neighbor.Y, Neighbor.Z));
                    }
                }

                if (NavNodeGrid[X][Y][Z].Neighbors.IsEmpty())
                {
                    NavNodeGrid[X][Y][Z].bBlocked = true;
                }
            }
        }
    }
}

void ANavGridVolume::ClearGrid()
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::ClearGrid")
    if (IsGridEmpty())
    {
        return;
    }

    for(int32 X = NavNodeGrid.Num() - 1; X >= 0; X--)
    {
        for (int32 Y = NavNodeGrid[0].yLayer.Num() - 1; Y >= 0; Y--)
        {
            NavNodeGrid[X].yLayer[Y].zLayer.Empty();
        }
        NavNodeGrid[X].yLayer.Empty();
    }
    NavNodeGrid.Empty();
}

void ANavGridVolume::ShowGrid()
{
    EShowGridType ShowType = ShowGridType;
    ShowGridType = EShowGridType::Everything;
    RenderGrid(5.f);
    ShowGridType = ShowType;
}

void ANavGridVolume::SetShowGridType(EShowGridType ShowType)
{
#if WITH_EDITOR
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::ShowGrid")
    if (NavNodeGrid.IsEmpty())
    {
        return;
    }
    ShowGridType = ShowType;
    // EnsureGridInfoIsSet();
    // for(int32 X = 0; X < xNodes; X++)
    // {
    //     for(int32 Y = 0; Y < yNodes; Y++)
    //     {
    //         for(int32 Z = 0; Z < zNodes; Z++)
    //         {
    //             const FNavNode& CurrentNode = NavNodeGrid[X][Y][Z];
    //             FVector WorldPosition = GetWorldPositionFromNode(CurrentNode);
    //             
    //             if (ShowType == EShowGridType::Everything ||
    //                 (CurrentNode.bBlocked && ShowType == EShowGridType::Blocking) ||
    //                 (!CurrentNode.bBlocked && ShowType == EShowGridType::Non_Blocking))
    //             {
    //                 DrawBox(WorldPosition, CurrentNode.bBlocked == true ? FColor::Red : FColor::Green);
    //             }
    //         }
    //     }
    // }
#endif
}

bool ANavGridVolume::IsNodeValid(const FNavNode& Node, const FGrid& Grid)
{
    return IsNodeValid(Node.X, Node.Y, Node.Z, Grid);
}

bool ANavGridVolume::IsNodeValid(int32 X, int32 Y, int32 Z, const FGrid& Grid)
{
    if (!IsGridValid(Grid))
    {
        return false;
    }
    
    FVector GridSize = GetGridSize(Grid);
    return (X >= 0 && Y >= 0 && Z >= 0 &&
        X < GridSize.X && Y < GridSize.Y && Z < GridSize.Z);
}


void ANavGridVolume::GetNeighbors(const FNavNode& Node, const FGrid& Grid, TArray<FNavNode>& Neighbors)
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::GetNeighbors")
    if (IsGridEmpty())
    {
        return;
    }

    Neighbors.Empty();
    Neighbors.Reserve(6);

    const bool bForward = Node.X + 1 < xNodes;
    const bool bBack = Node.X - 1 >= 0;
    const bool bRight = Node.Y + 1 < yNodes;
    const bool bLeft = Node.Y - 1 >= 0;
    const bool bUP = Node.Z + 1 < zNodes;
    const bool bDown = Node.Z - 1 >= 0;

    if (bForward) Neighbors.Add(Grid[Node.X + 1][Node.Y][Node.Z]);
    if (bBack) Neighbors.Add(Grid[Node.X - 1][Node.Y][Node.Z]);

    if (bRight) Neighbors.Add(Grid[Node.X][Node.Y + 1][Node.Z]);
    if (bLeft) Neighbors.Add(Grid[Node.X][Node.Y - 1][Node.Z]);

    if (bUP) Neighbors.Add(Grid[Node.X][Node.Y][Node.Z + 1]);
    if (bDown) Neighbors.Add(Grid[Node.X][Node.Y][Node.Z - 1]);
}

bool ANavGridVolume::IsUnblocked(const FNavNode& Node, const FGrid& Grid)
{
    return IsUnblocked(Node.X, Node.Y, Node.Z, Grid);
}

bool ANavGridVolume::IsUnblocked(int32 X, int32 Y, int32 Z, const FGrid& Grid)
{
    if (!IsGridValid(Grid))
    {
        return false;
    }
    
    if (!IsNodeValid(X, Y, Z, Grid))
    {
        return false;
    }
    
    return !Grid[X][Y][Z].bBlocked;
}

bool ANavGridVolume::IsDestination(const FNavNode& Node, const FNavNode& Goal)
{
    return (Node == Goal);
}

bool ANavGridVolume::IsDestination(int32 X, int32 Y, int32 Z, const FNavNode& Goal)
{
    return (X == Goal.X && Y == Goal.Y && Z == Goal.Z);
}

bool ANavGridVolume::IsGridValid(const FGrid& Grid)
{
    if (Grid.IsEmpty() || 
       Grid[0].IsEmpty() ||
       Grid[0][0].IsEmpty())
    {
        return false;
    }
    
    return true;
}

FNavNode& ANavGridVolume::GetNavNode(const FVector& GridPosition)
{
    return NavNodeGrid[GridPosition.X][GridPosition.Y][GridPosition.Z];
}

int32 ANavGridVolume::GetGridWidth(const FGrid& Grid)
{
    if (!IsGridValid(Grid))
    {
        return INDEX_NONE;
    }
    return Grid.Num();
}

int32 ANavGridVolume::GetGridDepth(const FGrid& Grid)
{
    if (!IsGridValid(Grid))
    {
        return INDEX_NONE;
    }
    return Grid[0].Num();
}

int32 ANavGridVolume::GetGridHeight(const FGrid& Grid)
{
    if (!IsGridValid(Grid))
    {
        return INDEX_NONE;
    }
    return Grid[0][0].Num();
}

FVector ANavGridVolume::GetGridSize(const FGrid& Grid)
{
    if (!IsGridValid(Grid))
    {
        return FVector(-1, -1, -1);
    }
    
    return FVector(Grid.Num(), Grid[0].Num(), Grid[0][0].Num());
}

const FGridInfo& ANavGridVolume::GetGridInfo()
{
    EnsureGridInfoIsSet();
    return GridInfo;
}

FNavNode ANavGridVolume::GetNodeFromPosition(const FVector& Position, const FGridInfo& GridInfo)
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::GetNodeFromPosition");
    
    FNavNode BadNode = FNavNode();
    BadNode.X = -1;
    BadNode.Y = -1;
    BadNode.Z = -1;
    BadNode.bBlocked = true;

    if (!GridInfo.bValid ||
        !IsInsideVolume(Position, GridInfo))
    {
        return BadNode;
    }

    //Calculate a close node near the input positions
    int X = -1;
    for(int32 i = 1; i <= GridInfo.Nodes.X; i++)
    {
        X++;
        if (!IsInsideVolume(Position - GridInfo.GetForwardVector() * (GridInfo.DistanceBetweenNodes * i), GridInfo))
        {
            break;
        }
    }

    int Y = -1;
    for (int i = 1; i <= GridInfo.Nodes.X; i++)
    {
        Y++;
        if (!IsInsideVolume(Position - GridInfo.GetRightVector() * (GridInfo.DistanceBetweenNodes * i), GridInfo))
        {
            break;
        }
    }

    int Z = -1;
    for (int i = 1; i <= GridInfo.Nodes.X; i++)
    {
        Z++;
        if (!IsInsideVolume(Position - GridInfo.GetUpVector() * (GridInfo.DistanceBetweenNodes * i), GridInfo))
        {
            break;
        }
    }

    //ensure this node is not outside the array (it can't be 0 at this time)
    if(X >= GridInfo.Nodes.X)
    {
        X = GridInfo.Nodes.X - 1;
    }

    if (Y >= GridInfo.Nodes.Y)
    {
        Y = GridInfo.Nodes.Y - 1;
    }

    if (Z >= GridInfo.Nodes.Z)
    {
        Z = GridInfo.Nodes.Z - 1;
    }
    
    if (!IsNodeValid(X, Y, Z, GridInfo.Grid()))
    {
        return BadNode;
    }

    //FVector tempPos = Position;
    FVector NodePos = NavGridStatics::GetWorldPositionFromNode(GridInfo.Grid()[X][Y][Z], GridInfo);
    float ClosestDistance = FVector::Distance(NodePos, Position);
    if (ClosestDistance < GridInfo.DistanceBetweenNodes / 2)
    {
        return GridInfo.Grid()[X][Y][Z];
    }

    int32 ClosestX = X;
    int32 ClosestY = Y;
    int32 ClosestZ = Z;
    
    const FVector DirectionChecks[] = {
        FVector(1,1,1),
        FVector(1,0,0),
        FVector(0,1,0),
        FVector(0,0,1),
        FVector(1,1,0),
        FVector(1,0,1),
        FVector(0,1,1)
    };
    
    float Distance = 0.0f;
    for (const FVector& Direction : DirectionChecks)
    {
        TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::GetNodeFromPosition - Position Check")
        FVector ToCheck = FVector(X + Direction.X, Y + Direction.Y, Z + Direction.Z);
        if (IsNodeValid(ToCheck.X, ToCheck.Y, ToCheck.Z, GridInfo.Grid()))
        {
            Distance = FVector::Distance(Position, NavGridStatics::GetWorldPositionFromNode(GridInfo.Grid()[ToCheck.X][ToCheck.Y][ToCheck.Z], GridInfo));
            if(ClosestDistance > Distance)
            {
                ClosestDistance = Distance;
                ClosestX = ToCheck.X;
                ClosestY = ToCheck.Y;
                ClosestZ = ToCheck.Z;
            }
            if (ClosestDistance < GridInfo.DistanceBetweenNodes / 2)
            {
                return GridInfo.Grid()[ClosestX][ClosestY][ClosestZ];
            }
        }
    }

	if (!GridInfo.Grid()[ClosestX][ClosestY][ClosestZ].bBlocked)
	{
	    return GridInfo.Grid()[ClosestX][ClosestY][ClosestZ];
	}

#if WITH_EDITOR
    GEditor->AddOnScreenDebugMessage(INDEX_NONE, 5, FColor::Red,
        TEXT("NavGrid GetNodeFromPosition - Nearest node is not actually valid!"));
#endif
    UE_LOG(LogNavigationGrid, Error, TEXT("NavGrid GetNodeFromPosition - Nearest node is not actually valid!"));

    //This shouldn't happen too often, usually the target should be on a valid position
    //This just confirms, that we receive a valid position
    //int index = 0;
    TArray<FNavNode> CheckedNodes;
    TArray<FNavNode> NodesToCheck;
    NodesToCheck.Add(GridInfo.Grid()[ClosestX][ClosestY][ClosestZ]);
    FNavNode ClosestNode;
    ClosestDistance = FLT_MAX;

    const FVector CheckingValues[] = { //To check all possible neighboring positions
        //top
        FVector(0,0,1),
        FVector(1,0,1),
        FVector(0,1,1),
        FVector(1,1,1),
        FVector(-1,0,1),
        FVector(0,-1,1),
        FVector(-1,-1,1),
        FVector(1,-1,1),
        FVector(-1,1,1),
        //mid
        FVector(1,0,0),
        FVector(0,1,0),
        FVector(1,1,0),
        FVector(-1,0,0),
        FVector(0,-1,0),
        FVector(-1,-1,0),
        FVector(1,-1,0),
        FVector(-1,1,0),
        //bot
        FVector(0,0,-1),
        FVector(1,0,-1),
        FVector(0,1,-1),
        FVector(1,1,-1),
        FVector(-1,0,-1),
        FVector(0,-1,-1),
        FVector(-1,-1,-1),
        FVector(1,-1,-1),
        FVector(-1,1,-1),
    };
    
    while (CheckedNodes.Num() < (GridInfo.Nodes.X*GridInfo.Nodes.Y*GridInfo.Nodes.Z) && ClosestDistance == FLT_MAX)
    {
        TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::GetNodeFromPosition - While Loop Iteration")

        for(int i = NodesToCheck.Num() - 1; i >= 0; --i)
        {
            if(!NodesToCheck[i].bBlocked)
            {
                Distance = FVector::Distance(NavGridStatics::GetWorldPositionFromNode(NodesToCheck[i], GridInfo), Position);
                if(Distance < ClosestDistance)
                {
                    ClosestDistance = Distance;
                    ClosestNode = NodesToCheck[i];
                }
            }
	        for(int j = 0; j < CheckingValues->Length(); j++)
	        {
                int CheckX = NodesToCheck[i].X + CheckingValues[j].X;
                int CheckY = NodesToCheck[i].Y + CheckingValues[j].Y;
                int CheckZ = NodesToCheck[i].Z + CheckingValues[j].Z;


		        if(IsNodeValid(CheckX, CheckY, CheckZ, GridInfo.Grid()))
		        {
                    if(!CheckedNodes.Contains(GridInfo.Grid()[CheckX][CheckY][CheckZ]))
                    {
                        NodesToCheck.Add(GridInfo.Grid()[CheckX][CheckY][CheckZ]);
                    }
		        }
	        }

            CheckedNodes.Add(NodesToCheck[i]);
            NodesToCheck.RemoveAt(i);
        }
    }

#if WITH_EDITOR
    if(ClosestNode.bBlocked)
    {
		GEditor->AddOnScreenDebugMessage(INDEX_NONE, 5, FColor::Red,
        TEXT("NavGrid GetNodeFromPosition - Node is still blocked"));
    }
#endif
    if (ClosestNode.bBlocked)
    {
        UE_LOG(LogNavigationGrid, Error, TEXT("NavGrid GetNodeFromPosition - Node is still blocked"));
    }

    return ClosestNode;
}

FVector ANavGridVolume::GetWorldPositionFromNode(const FNavNode& Node) const
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::GetWorldPositionFromNode")
    
    const FVector Extents = GetExtents();
    FVector x = GetActorForwardVector() * Extents.X;
    FVector y = GetActorRightVector() * Extents.Y;
    FVector z = GetActorUpVector() * Extents.Z;
    
    const FVector StartPos = -(x + y + z);
    
    x = GetActorForwardVector() * DistanceBetweenNodes * Node.X;
    y = GetActorRightVector() * DistanceBetweenNodes * Node.Y;
    z = GetActorUpVector() * DistanceBetweenNodes * Node.Z;
    
    return StartPos + x + y + z + GetActorLocation();
}

void ANavGridVolume::BeginPlay()
{
    Super::BeginPlay();
}

FGridInfo ANavGridVolume::MakeGridInfo() const
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::MakeGridInfo")
    return FGridInfo(FVector(xNodes, yNodes, zNodes), GetTransform(), GetExtents(), StartPosition, EndPosition, DistanceBetweenNodes, &NavNodeGrid);
}

void ANavGridVolume::EnsureGridInfoIsSet()
{
    if (!GridInfo.bValid)
    {
        UpdateGridInfo();
        if (!GridInfo.bValid)
        {
            UE_LOG(LogNavigationGrid, Error, TEXT("[AHeightNavigationVolume::EnsureGridInfoIsSet] - Grid info is still invalid after receiving new info. Next errors are probably related to this issue!"))
        }
    }
}

void ANavGridVolume::UpdateGridInfo()
{
    GridInfo = MakeGridInfo();
}

void ANavGridVolume::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    GenerateNavNodeGrid();
    
    UNavGridWorldSubsystem::RegisterVolume(this);
}

void ANavGridVolume::PostEditMove(bool bFinished)
{
    if (bFinished &&
        UNavGridDeveloperSettings::GetVolumesAutoGenerateGrid())
    {
        GenerateNavNodeGrid();
    }
    
    Super::PostEditMove(bFinished);
}

FVector ANavGridVolume::GetExtents() const
{
    return (FVector(abs(GetActorScale().X), abs(GetActorScale().Y), abs(GetActorScale().Z)) * 100);
}

bool ANavGridVolume::IsGridEmpty() const
{
    if (NavNodeGrid.IsEmpty() ||
        NavNodeGrid[0].yLayer.IsEmpty() ||
        NavNodeGrid[0].yLayer[0].zLayer.IsEmpty())
    {
        return true;
    }
    
    return false;
}

void ANavGridVolume::InitializeNodeCount()
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::InitializeNodeCount")
    xNodes = ((GetExtents().X * 2) / DistanceBetweenNodes) + 1;
    yNodes = ((GetExtents().Y * 2) / DistanceBetweenNodes) + 1;
    zNodes = ((GetExtents().Z * 2) / DistanceBetweenNodes) + 1;
}

FVector ANavGridVolume::GetRandomMovablePosition()
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::GetRandomMovablePosition")
    
    EnsureGridInfoIsSet();
    if (UnblockedNodes.IsEmpty())
    {
        UnblockedNodes.Reserve(xNodes * yNodes * zNodes);

        for(int32 x = 0; x < xNodes; x++)
        {
            for(int32 y = 0; y < yNodes; y++)
            {
                for(int32 z = 0; z < zNodes; z++)
                {
                    if(!NavNodeGrid[x][y][z].bBlocked)
                    {
                        UnblockedNodes.Add(FVector(x,y,z));
                    }
                }
            }
        }
    }
    
    int32 Index = FMath::RandRange(0, UnblockedNodes.Num()-1);
    return GetWorldPositionFromNode(GetNavNode(UnblockedNodes[Index]));
}

float ANavGridVolume::CalculateHeuristicDistance(float X, float Y, float Z, const FNavNode& GoalNode)
{
    float h = abs(X - GoalNode.X) + abs(Y - GoalNode.Y) + abs(Z - GoalNode.Z);
    return h;
}

bool ANavGridVolume::IsInsideVolume(const FVector& Position, const FGridInfo& GridInfo)
{
    TRACE_CPUPROFILER_EVENT_SCOPE_STR("AHeightNavigationVolume::IsInsideVolume")
    
    FVector TransformedTarget = Position - GridInfo.GridTransform.GetLocation();
    FVector TransformedStart =  GridInfo.GridStartPosition - GridInfo.GridTransform.GetLocation();
    FVector TransformedEnd = GridInfo.GridEndPosition - GridInfo.GridTransform.GetLocation();
    
    TransformedTarget = GridInfo.GridTransform.Rotator().GetInverse().RotateVector(TransformedTarget);
    TransformedStart = GridInfo.GridTransform.Rotator().GetInverse().RotateVector(TransformedStart);
    TransformedEnd = GridInfo.GridTransform.Rotator().GetInverse().RotateVector(TransformedEnd);
    
    return TransformedTarget.X >= TransformedStart.X && TransformedTarget.X <= TransformedEnd.X &&
        TransformedTarget.Y >= TransformedStart.Y && TransformedTarget.Y <= TransformedEnd.Y &&
            TransformedTarget.Z >= TransformedStart.Z && TransformedTarget.Z <= TransformedEnd.Z;
}





/*
// TEST FUNCTIONS
//void AHeightNavigationVolume::testAlgorithm()
//{
//    FVector start = startPosition + GetActorForwardVector() * 10 + GetActorUpVector() * 10 + GetActorRightVector() * 10;
//    FVector end = endPosition - GetActorForwardVector() * 10 - GetActorUpVector() * 10 - GetActorRightVector() * 10;
//    TArray<FVector> path = TArray<FVector>();
//    pathNodes = TArray<FNavNode>();
//    GetPath(start, nullptr, end, nullptr, navNodeGrid, path);
//    debugPath = path;
//}
//
//void AHeightNavigationVolume::showPath()
//{
//    //ShowGrid();
//    if (debugPath.IsEmpty()) return;
//
//    for(auto pos : debugPath)
//    {
//        DrawDebugBox(GetWorld(), pos, FVector(25, 25, 25),
//            FColor::Red, false, 6, 0, 15);
//    }
//
//    DrawDebugBox(GetWorld(), debugPath[0], FVector(25, 25, 25),
//        FColor::Cyan, false, 6, 0, 15);
//
//    DrawDebugBox(GetWorld(), debugPath[debugPath.Num() - 1], FVector(25, 25, 25),
//        FColor::Magenta, false, 6, 0, 15);
//}
//
//void AHeightNavigationVolume::showTestedNotes()
//{
//    if (testedNodes.IsEmpty()) return;
//
//    for(auto node : testedNodes)
//    {
//        DrawBox(GetWorldPositionFromNode(node), FColor::Green);
//    }
//
//    DrawBox(GetWorldPositionFromNode(testedNodes[0]), FColor::Red);
//
//    DrawBox(GetWorldPositionFromNode(testedNodes[testedNodes.Num()-1]), FColor::Red);
//}

//void AHeightNavigationVolume::showTestPositions()
//{
    //DrawBox(startPosition, FColor::White);
    //DrawBox(endPosition, FColor::Black);
    //DrawBox(testPosition, FColor::Green);


    //DrawBox(startPosition + GetActorForwardVector() * 100 + GetActorUpVector() * 100 + GetActorRightVector() * 100, FColor::Cyan);
    //DrawBox(endPosition - GetActorForwardVector() * 100 - GetActorUpVector() * 100 - GetActorRightVector() * 100, FColor::Orange);


    //anglesToPoint.Empty();
    //FVector directionTarget = (testPosition + GetActorForwardVector() * 100 + GetActorUpVector() * 100 + GetActorRightVector() * 100) - endPosition;
    //directionTarget.Normalize();

    //float angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorForwardVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorRightVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorUpVector(), directionTarget)));
    //anglesToPoint.Add(angle);

    ////Bottom most corner
    //directionTarget = (testPosition + GetActorForwardVector() * 100 + GetActorUpVector() * 100 + GetActorRightVector() * 100) - startPosition;
    //directionTarget.Normalize();

    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorForwardVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorRightVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorUpVector(), directionTarget)));
    //anglesToPoint.Add(angle);

    //anglesToPoint.Empty();
    //FVector directionTarget = (startPosition + GetActorForwardVector() * 100 + GetActorUpVector() * 100 + GetActorRightVector() * 100) - endPosition;
    //directionTarget.Normalize();

    //float angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorForwardVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorRightVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorUpVector(), directionTarget)));
    //anglesToPoint.Add(angle);

    ////Bottom most corner
    //directionTarget = (startPosition + GetActorForwardVector() * 100 + GetActorUpVector() * 100 + GetActorRightVector() * 100) - startPosition;
    //directionTarget.Normalize();

    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorForwardVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorRightVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorUpVector(), directionTarget)));
    //anglesToPoint.Add(angle);


    //directionTarget = (endPosition - GetActorForwardVector() * 100 - GetActorUpVector() * 100 - GetActorRightVector() * 100) - endPosition;
    //directionTarget.Normalize();

    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorForwardVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorRightVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorUpVector(), directionTarget)));
    //anglesToPoint.Add(angle);

    ////Bottom most corner
    //directionTarget = (endPosition - GetActorForwardVector() * 100 - GetActorUpVector() * 100 - GetActorRightVector() * 100) - startPosition;
    //directionTarget.Normalize();

    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorForwardVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorRightVector(), directionTarget)));
    //anglesToPoint.Add(angle);
    //angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorUpVector(), directionTarget)));
    //anglesToPoint.Add(angle);
//}
*/