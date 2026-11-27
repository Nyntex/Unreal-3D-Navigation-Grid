// Fill out your copyright notice in the Description page of Project Settings.


#include "HeightNavigationVolume.h"

//#include "Builders/CubeBuilder.h"
//#include "Components/BrushComponent.h"
//#include "Engine/BrushBuilder.h"
#include <vector>
#include <queue>

#include "VectorTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"


void AHeightNavigationVolume::DrawBox(const FVector& Pos, const FColor& Color) const
{
    DrawDebugBox(GetWorld(), Pos, FVector(25, 25, 25), Color, false, 4, 0, 15);
}

void AHeightNavigationVolume::GenerateNavNodeGrid()
{
    ClearGrid();

    InitializeNodeCount();

    //Reserving space for less resizing, since we already know the size of all 3 arrays
    NavNodeGrid.Reserve(xNodes);
    for (int X = 0; X < xNodes; ++X)
    {
        NavNodeGrid.Add(F_YLayer());
        NavNodeGrid[X].yLayer.Reserve(yNodes);
        for (int Y = 0; Y < yNodes; ++Y)
        {
            NavNodeGrid[X].yLayer.Add(F_ZLayer());
            NavNodeGrid[X][Y].zLayer.Reserve(zNodes);
            for (int Z = 0; Z < zNodes; ++Z)
            {
                FNavNode node;
                node.X = X;
                node.Y = Y;
                node.Z = Z;

                TArray<AActor*> CollidingActors;
                if (UKismetSystemLibrary::BoxOverlapActors(this, GetWorldPositionFromNode(node), FVector(DistanceBetweenNodes / 4), { ObjectTypeQuery1, ObjectTypeQuery2 }, nullptr, { this }, CollidingActors))
                {
                    node.bBlocked = true;
#if WITH_EDITOR
                    DrawDebugBox(GetWorld(), GetWorldPositionFromNode(node), FVector(DistanceBetweenNodes / 4), FColor::Red, false, 5);
#endif
                }

                NavNodeGrid[X][Y].zLayer.Add(node);

            }
        }
    }
    if (NavNodeGrid.IsEmpty())
    {
        return;
    }
    StartPosition = GetWorldPositionFromNode(NavNodeGrid[0][0][0]);
    EndPosition = GetActorForwardVector() * GetExtents().X + GetActorRightVector() * GetExtents().Y + GetActorUpVector() * GetExtents().Z + GetActorLocation();

    SetupNeighbors();
    //ShowGrid();
}

void AHeightNavigationVolume::SetupNeighbors()
{
    if (IsGridEmpty()) return;

    TArray<FNavNode> neighbors = TArray<FNavNode>();
    

    for (int x = 0; x < xNodes; x++)
    {
        for (int y = 0; y < yNodes; y++)
        {
            for (int z = 0; z < zNodes; z++)
            {
                neighbors.Empty();
                GetNeighbors(NavNodeGrid[x][y][z], NavNodeGrid, neighbors);

                FVector start = GetWorldPositionFromNode(NavNodeGrid[x][y][z]);
                for(FNavNode neighbor : neighbors)
                {
                    FVector end = GetWorldPositionFromNode(neighbor);

                    FCollisionQueryParams traceParams = FCollisionQueryParams(FName(TEXT("trace")), true, this);
                    traceParams.bTraceComplex = true;
                    traceParams.bReturnPhysicalMaterial = false;
                    traceParams.bFindInitialOverlaps = false;
                    FHitResult result(ForceInit);
                    FHitResult resultReversed(ForceInit);

                    GetWorld()->LineTraceSingleByChannel(result, start, end, ECC_WorldStatic, traceParams);
                    GetWorld()->LineTraceSingleByChannel(resultReversed, end, start, ECC_WorldStatic, traceParams);

#if WITH_EDITOR
                    DrawDebugLine(GetWorld(), start, end, result.bBlockingHit || resultReversed.bBlockingHit ? FColor::Red : FColor::Green, false, 5);
#endif

                    if(!result.bBlockingHit && !resultReversed.bBlockingHit && !neighbor.bBlocked)
                    {
                        NavNodeGrid[x][y][z].Neighbors.Add(FVector(neighbor.X, neighbor.Y, neighbor.Z));
                    }
                }

                if (NavNodeGrid[x][y][z].Neighbors.IsEmpty()) NavNodeGrid[x][y][z].bBlocked = true;

            }
        }
    }
}

void AHeightNavigationVolume::ClearGrid()
{
    if (NavNodeGrid.IsEmpty()) return;
    if (NavNodeGrid[0].yLayer.IsEmpty()) return;
    if (NavNodeGrid[0].yLayer[0].zLayer.IsEmpty()) return;

    for(int x = NavNodeGrid.Num() - 1; x >= 0; x--)
    {
        for (int y = NavNodeGrid[0].yLayer.Num() - 1; y >= 0; y--)
        {
            NavNodeGrid[x].yLayer[y].zLayer.Empty();
        }
        NavNodeGrid[x].yLayer.Empty();
    }
    NavNodeGrid.Empty();
}

void AHeightNavigationVolume::ShowGrid()
{
    if (NavNodeGrid.IsEmpty()) return;
    for(int x = 0; x < xNodes; x++)
    {
        for(int y = 0; y < yNodes; y++)
        {
            for(int z = 0; z < zNodes; z++)
            {
                FNavNode currentNode = NavNodeGrid[x][y][z];
                FVector worldPosition = GetWorldPositionFromNode(currentNode);
#if WITH_EDITOR
                DrawBox(worldPosition, NavNodeGrid[x][y][z].bBlocked == true ? FColor::Red : FColor::Green);
#endif
            }
        }
    }
}


void AHeightNavigationVolume::GetNeighbors(const FNavNode& Node, const TArray<F_YLayer>& Grid, TArray<FNavNode>& Neighbors)
{
    if (IsGridEmpty()) return;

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

bool AHeightNavigationVolume::IsNodeValid(const FNavNode& Node) const
{
    return (Node.X >= 0 && Node.Y >= 0 && Node.Z >= 0 &&
        Node.X < xNodes && Node.Y < yNodes && Node.Z < zNodes);
}

bool AHeightNavigationVolume::IsNodeValid(int X, int Y, int Z) const
{
    return (X >= 0 && Y >= 0 && Z >= 0 &&
        X < xNodes && Y < yNodes && Z < zNodes);
}

bool AHeightNavigationVolume::IsUnblocked(FNavNode Node)
{
    if (Node.X < 0 && Node.Y < 0 && Node.Z < 0 && Node.X >= xNodes && Node.Y >= yNodes && Node.Z >= zNodes) return false;
    return !NavNodeGrid[Node.X][Node.Y][Node.Z].bBlocked;
}

bool AHeightNavigationVolume::IsUnblocked(int X, int Y, int Z)
{
    if (X < 0 || Y < 0 || Z < 0 || X >= xNodes || Y >= yNodes || Z >= zNodes) return false;
    return !NavNodeGrid[X][Y][Z].bBlocked;
}

bool AHeightNavigationVolume::IsDestination(FNavNode Node, FNavNode Goal) const
{
    return (Node == Goal);
}

bool AHeightNavigationVolume::IsDestination(int X, int Y, int Z, FNavNode Goal) const
{
    return (X == Goal.X && Y == Goal.Y && Z == Goal.Z);
}

FNavNode AHeightNavigationVolume::GetNodeFromPosition(FVector Position, TArray<F_YLayer> Grid)
{
    FNavNode badNode = FNavNode();
    badNode.X = -1;
    badNode.Y = -1;
    badNode.Z = -1;
    badNode.bBlocked = true;

    if (!IsInsideVolume(Position)) return badNode;

    //Calculate a close node near the input positions
    int x = -1;
    for(int i = 1; i <= xNodes; i++)
    {
        x++;
        if (!IsInsideVolume(Position - GetActorForwardVector() * (DistanceBetweenNodes * i))) break;
    }

    int y = -1;
    for (int i = 1; i <= xNodes; i++)
    {
        y++;
        if (!IsInsideVolume(Position - GetActorRightVector() * (DistanceBetweenNodes * i))) break;
    }

    int z = -1;
    for (int i = 1; i <= xNodes; i++)
    {
        z++;
        if (!IsInsideVolume(Position - GetActorUpVector() * (DistanceBetweenNodes * i))) break;
    }

    //ensure this node is not outside the array (it can't be 0 at this time)
    if(x >= xNodes)
    {
        x = xNodes - 1;
    }

    if (y >= yNodes)
    {
        y = yNodes - 1;
    }

    if (z >= zNodes)
    {
        z = zNodes - 1;
    }

    FVector tempPos = Position;
    FVector nodePos = GetWorldPositionFromNode(Grid[x][y][z]);
    float closestDistance = FVector::Distance(nodePos, Position);
    if (closestDistance < DistanceBetweenNodes / 2) return Grid[x][y][z];

    int tempX = x;
    int tempY = y;
    int tempZ = z;


    float temp = 0.0f;
    if (x + 1 < xNodes && y + 1 < yNodes && z + 1 < zNodes)
    {
        temp = FVector::Distance(Position, GetWorldPositionFromNode(Grid[x + 1][y + 1][z + 1]));
        if(closestDistance > temp)
        {
            closestDistance = temp;
            tempX = x + 1;
            tempY = y + 1;
            tempZ = z + 1;
            if (closestDistance < DistanceBetweenNodes / 2) return Grid[tempX][tempY][tempZ];
        }
    }

    if (x + 1 < xNodes)
    {
        temp = FVector::Distance(Position, GetWorldPositionFromNode(Grid[x + 1][y][z]));
        if (closestDistance > temp)
        {
            closestDistance = temp;
            tempX = x + 1;
            tempY = y;
            tempZ = z;
            if (closestDistance < DistanceBetweenNodes / 2) return Grid[tempX][tempY][tempZ];
        }
    }

    if (y + 1 < yNodes)
    {
        temp = FVector::Distance(Position, GetWorldPositionFromNode(Grid[x][y+1][z]));
        if (closestDistance > temp)
        {
            closestDistance = temp;
            tempX = x;
            tempY = y+1;
            tempZ = z;
            if (closestDistance < DistanceBetweenNodes / 2) return Grid[tempX][tempY][tempZ];
        }
    }

    if (z + 1 < zNodes)
    {
        temp = FVector::Distance(Position, GetWorldPositionFromNode(Grid[x][y][z + 1]));
        if (closestDistance > temp)
        {
            closestDistance = temp;
            tempX = x;
            tempY = y;
            tempZ = z + 1;
            if (closestDistance < DistanceBetweenNodes / 2) return Grid[tempX][tempY][tempZ];
        }
    }

    if (x + 1 < xNodes && y + 1 < yNodes)
    {
        temp = FVector::Distance(Position, GetWorldPositionFromNode(Grid[x + 1][y + 1][z]));
        if (closestDistance > temp)
        {
            closestDistance = temp;
            tempX = x + 1;
            tempY = y + 1;
            tempZ = z;
            if (closestDistance < DistanceBetweenNodes / 2) return Grid[tempX][tempY][tempZ];
        }
    }

    if (x + 1 < xNodes && z + 1 < zNodes)
    {
        temp = FVector::Distance(Position, GetWorldPositionFromNode(Grid[x+1][y][z+1]));
        if (closestDistance > temp)
        {
            closestDistance = temp;
            tempX = x+1;
            tempY = y;
            tempZ = z+1;
            if (closestDistance < DistanceBetweenNodes / 2) return Grid[tempX][tempY][tempZ];
        }
    }

    if (y + 1 < yNodes && z + 1 < zNodes)
    {
        temp = FVector::Distance(Position, GetWorldPositionFromNode(Grid[x][y+1][z+1]));
        if (closestDistance > temp)
        {
            closestDistance = temp;
            tempX = x;
            tempY = y + 1;
            tempZ = z + 1;
            if (closestDistance < DistanceBetweenNodes / 2) return Grid[tempX][tempY][tempZ];
        }
    }

	if (!Grid[tempX][tempY][tempZ].bBlocked) return Grid[tempX][tempY][tempZ];

#if WITH_EDITOR
    GEditor->AddOnScreenDebugMessage(INDEX_NONE, 5, FColor::Red,
        TEXT("NavGrid GetNodeFromPosition - Nearest node is not actually valid!"));
#endif
    UE_LOG(LogTemp, Error, TEXT("NavGrid GetNodeFromPosition - Nearest node is not actually valid!"));

    //This shouldn't happen too often, usually the target should be on a valid position
    //This just confirms, that we receive a valid position
    int index = 0;
    TArray<FNavNode> CheckedNodes;
    TArray<FNavNode> NodesToCheck;
    NodesToCheck.Add(Grid[tempX][tempY][tempZ]);
    FNavNode ClosestNode;
    float ClosestDistance = FLT_MAX;

    while (CheckedNodes.Num() < (xNodes*yNodes*zNodes) && ClosestDistance == FLT_MAX)
    {
        const FVector CheckingValues[26] = { //To check all possible neighboring positions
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

        for(int i = NodesToCheck.Num() - 1; i >= 0; i--)
        {
            if(!NodesToCheck[i].bBlocked)
            {
                float distance = FVector::Distance(GetWorldPositionFromNode(NodesToCheck[i]), Position);
                if(distance < ClosestDistance)
                {
                    ClosestDistance = distance;
                    ClosestNode = NodesToCheck[i];
                }
            }
	        for(int j = 0; j < CheckingValues->Length(); j++)
	        {
                int CheckX = NodesToCheck[i].X + CheckingValues[j].X;
                int CheckY = NodesToCheck[i].Y + CheckingValues[j].Y;
                int CheckZ = NodesToCheck[i].Z + CheckingValues[j].Z;


		        if(CheckX < xNodes && CheckX >= 0 &&
                    CheckY < yNodes && CheckY >= 0 &&
                    CheckZ < zNodes && CheckZ >= 0)
		        {
                    if(!CheckedNodes.Contains(Grid[CheckX][CheckY][CheckZ]))
                        NodesToCheck.Add(Grid[CheckX][CheckY][CheckZ]);
		        }
	        }

            CheckedNodes.Add(NodesToCheck[i]);
            NodesToCheck.RemoveAt(i);
        }
    }

#if WITH_EDITOR
    if(ClosestNode.bBlocked)
		GEditor->AddOnScreenDebugMessage(INDEX_NONE, 5, FColor::Red,
        TEXT("NavGrid GetNodeFromPosition - Node is still blocked"));
#endif
    if (ClosestNode.bBlocked)
        UE_LOG(LogTemp, Error, TEXT("NavGrid GetNodeFromPosition - Node is still blocked"));

    return ClosestNode;
}

FVector AHeightNavigationVolume::GetWorldPositionFromNode(FNavNode Node) const
{
    const FVector extents = GetExtents();
    FVector x = GetActorForwardVector() * extents.X;
    FVector y = GetActorRightVector() * extents.Y;
    FVector z = GetActorUpVector() * extents.Z;

    //const FVector startPos = GetActorLocation() - (x + y + z);
    const FVector startPos = -(x + y + z);
    //startPosition = startPos + GetActorLocation();

    x = GetActorForwardVector() * DistanceBetweenNodes * Node.X;
    y = GetActorRightVector() * DistanceBetweenNodes * Node.Y;
    z = GetActorUpVector() * DistanceBetweenNodes * Node.Z;

    return startPos + x + y + z + GetActorLocation();
}

FVector AHeightNavigationVolume::GetGridSize() const
{
    return FVector(xNodes, yNodes, zNodes);
}

void AHeightNavigationVolume::BeginPlay()
{
    Super::BeginPlay();
    GenerateNavNodeGrid();
}

AHeightNavigationVolume* AHeightNavigationVolume::EvaluateNavGrid(UObject* WorldContext, FVector StartPosition, FVector EndPosition)
{
    TArray<AActor*> PossibleVolumes;
	UGameplayStatics::GetAllActorsOfClass(WorldContext, StaticClass(), PossibleVolumes);

    for(AActor* Volume : PossibleVolumes)
    {
        AHeightNavigationVolume* volume = Cast<AHeightNavigationVolume>(Volume);
        if(volume->IsInsideVolume(StartPosition) && volume->IsInsideVolume(EndPosition))
        {
            return volume;
        }
    }

    return nullptr;
}

FVector AHeightNavigationVolume::GetExtents() const
{
    //UCubeBuilder* builder = (UCubeBuilder*)GetBrushBuilder(); //This is to get Brush Settings
    //return (FVector(abs(GetActorScale().X),abs(GetActorScale().Y),abs(GetActorScale().Z)) * (FVector(builder->X, builder->Y, builder->Z) * 0.5));
    return (FVector(abs(GetActorScale().X), abs(GetActorScale().Y), abs(GetActorScale().Z)) * 100);
}

bool AHeightNavigationVolume::IsGridEmpty() const
{
    if (NavNodeGrid.IsEmpty()) return true;
    if (NavNodeGrid[0].yLayer.IsEmpty()) return true;
    if (NavNodeGrid[0].yLayer[0].zLayer.IsEmpty()) return true;
    return false;
}

void AHeightNavigationVolume::InitializeNodeCount()
{
    xNodes = int((GetExtents().X * 2) / DistanceBetweenNodes) + 1;
    yNodes = int((GetExtents().Y * 2) / DistanceBetweenNodes) + 1;
    zNodes = int((GetExtents().Z * 2) / DistanceBetweenNodes) + 1;
}

FVector AHeightNavigationVolume::GetRandomMovablePosition() const
{
    TArray<FVector> possibleSpots = TArray<FVector>();
    possibleSpots.Reserve(xNodes * yNodes * zNodes);

    for(int x = 0; x < xNodes; x++)
    {
        for(int y = 0; y < yNodes; y++)
        {
            for(int z = 0; z < zNodes; z++)
            {
                if(!NavNodeGrid[x][y][z].bBlocked)
                {
                    possibleSpots.Add(GetWorldPositionFromNode(NavNodeGrid[x][y][z]));
                }
            }
        }
    }

    const int i = rand() % possibleSpots.Num();
    return possibleSpots[i];
}

float AHeightNavigationVolume::CalculateH(float X, float Y, float Z, FNavNode Goal)
{
    float h = float(abs(X - Goal.X) + abs(Y - Goal.Y) + abs(Z - Goal.Z));
    //float h = sqrt(pow(x - goal.X, 2) + pow(y - goal.Y, 2) + pow(z - goal.Z, 2));
    return h;
}

bool AHeightNavigationVolume::IsInsideVolume(FVector Position) const
{
    TArray<float> angles = TArray<float>();

    FVector directionTarget = Position - EndPosition;
    directionTarget.Normalize();

    float angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorForwardVector(), directionTarget)));
    angles.Add(angle);
    angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorRightVector(), directionTarget)));
    angles.Add(angle);
    angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(-GetActorUpVector(), directionTarget)));
    angles.Add(angle);

    //Bottom most corner
    directionTarget = Position - StartPosition;
    directionTarget.Normalize();

    angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorForwardVector(), directionTarget)));
    angles.Add(angle);
    angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorRightVector(), directionTarget)));
    angles.Add(angle);
    angle = UKismetMathLibrary::RadiansToDegrees(acos(UE::Geometry::Dot(GetActorUpVector(), directionTarget)));
    angles.Add(angle);

    for (auto it : angles)
    {
        if (it > 90 || it < 0) return false;
    }
    return true;
}


//The Algorithm
void AHeightNavigationVolume::GetPath(const FVector& StartPos, AActor* StartActor, const FVector& GoalPos, AActor* GoalActor, Get_Success& ReturnValue, TArray<FVector>& Path)
{
    ReturnValue = Get_Success::Failed;
    Path.Empty();
    if (IsGridEmpty())
    {
        return;
    }

    FNavNode StartNode = FNavNode();
    FNavNode GoalNode = FNavNode();

    TArray<F_YLayer> Grid = NavNodeGrid;

    //Setup Start Node
    {
        if (StartActor != nullptr)
        {
            StartNode = GetNodeFromPosition(StartActor->GetActorLocation(), Grid);
        }
        else if (!StartPos.IsZero())
        {
            StartNode = GetNodeFromPosition(StartPos, Grid);
        }
        else
        {
            return;
        }
    }
    if (!IsNodeValid(StartNode)) return;
    if (!IsUnblocked(StartNode)) return;

    //Setup Goal Node
    {
        if (GoalActor != nullptr)
        {
            GoalNode = GetNodeFromPosition(GoalActor->GetActorLocation(), Grid);
        }
        else if (!GoalPos.IsZero())
        {
            GoalNode = GetNodeFromPosition(GoalPos, Grid);
        }
        else
        {
            return;
        }
    }
    if (!IsNodeValid(GoalNode)) return;
    if (!IsUnblocked(GoalNode)) return;
    if (IsDestination(StartNode, GoalNode))
    {
        Path.Add(GoalPos);
        ReturnValue = Get_Success::Success;
        return;
    }

    //Setting up three-dimensional vectors with non constant size
    std::vector<std::vector<std::vector<bool>>> closedListBool = std::vector<std::vector<std::vector<bool>>>();

    closedListBool.reserve(xNodes);
    for (int x = 0; x < xNodes; x++)
    {
        closedListBool.push_back(std::vector<std::vector<bool>>());
        closedListBool[x].reserve(yNodes);
        for (int y = 0; y < yNodes; y++)
        {
            closedListBool[x].push_back(std::vector<bool>());
            closedListBool[x][y].reserve(zNodes);
            for (int z = 0; z < zNodes; z++)
            {
                closedListBool[x][y].push_back(bool());
                closedListBool[x][y][z] = false;
            }
        }
    }

    std::priority_queue<FNavNode> openQueue = std::priority_queue<FNavNode>();

    int X = StartNode.X;
    int Y = StartNode.Y;
    int Z = StartNode.Z;

    Grid[X][Y][Z].fCost = 0;
    Grid[X][Y][Z].gCost = 0;
    Grid[X][Y][Z].hCost = 0;
    Grid[X][Y][Z].ParentX = X;
    Grid[X][Y][Z].ParentY = Y;
    Grid[X][Y][Z].ParentZ = Z;

    openQueue.push(Grid[X][Y][Z]);


    //steps = 0;
    while (!openQueue.empty())
    {
        //steps++;
        FNavNode currentNode = openQueue.top();
        openQueue.pop();

        X = currentNode.X;
        Y = currentNode.Y;
        Z = currentNode.Z;

        closedListBool[currentNode.X][currentNode.Y][currentNode.Z] = true;

        float gNew, hNew, fNew;

        for(const FVector& Neighbor : currentNode.Neighbors)
        {
            if(IsNodeValid(Neighbor.X, Neighbor.Y, Neighbor.Z))
            {
                if (IsDestination(Neighbor.X, Neighbor.Y, Neighbor.Z, GoalNode))
                {
                    Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].ParentX = currentNode.X;
                    Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].ParentY = currentNode.Y;
                    Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].ParentZ = currentNode.Z;
                    Path = TracePath(Grid, GoalNode);
                    if (GoalActor != nullptr)
                    {
                        Path.Emplace(GoalActor->GetActorLocation());
                    }
                    else if (&GoalPos != nullptr)
                    {
                        Path.Emplace(GoalPos);
                    }
                    ReturnValue = Get_Success::Success;
                    return;
                }
                if (closedListBool[Neighbor.X][Neighbor.Y][Neighbor.Z] == false)
                {
                    gNew = Grid[currentNode.X][currentNode.Y][currentNode.Z].gCost + 1.0f;
                    hNew = CalculateH(Neighbor.X, Neighbor.Y, Neighbor.Z, GoalNode);
                    fNew = gNew + hNew;
                    if (Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].fCost == FLT_MAX || Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].fCost > fNew)
                    {
                        Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].fCost = fNew;
                        Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].gCost = gNew;
                        Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].hCost = hNew;
                        Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].ParentX = currentNode.X;
                        Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].ParentY = currentNode.Y;
                        Grid[Neighbor.X][Neighbor.Y][Neighbor.Z].ParentZ = currentNode.Z;

                        openQueue.push(Grid[Neighbor.X][Neighbor.Y][Neighbor.Z]);
                    }
                }
            }
        }
    }
    return;
}

TArray<FVector> AHeightNavigationVolume::TracePath(TArray<F_YLayer> Grid, FNavNode GoalNode)
{
    TArray<FVector> temp = TArray<FVector>();
    int x = GoalNode.X;
    int y = GoalNode.Y;
    int z = GoalNode.Z;

    while(!(Grid[x][y][z].ParentX == x && Grid[x][y][z].ParentY == y && Grid[x][y][z].ParentZ == z))
    {
        //pathNodes.Add(grid[x][y][z]); //DEBUG
        temp.Add(GetWorldPositionFromNode(Grid[x][y][z]));
        const FNavNode tempNode = Grid[x][y][z];
        x = tempNode.ParentX;
        y = tempNode.ParentY;
        z = tempNode.ParentZ;
    }
    temp.Add(GetWorldPositionFromNode(Grid[x][y][z]));
    //pathNodes.Add(grid[x][y][z]); //DEBUG

    TArray<FVector> retVal = TArray<FVector>();
    for(int i = temp.Num() - 1; i >= 0; i--)
    {
        retVal.Add(temp[i]);
    }

    return retVal;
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