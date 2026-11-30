// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "UObject/Object.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "AAMoveToLocationOrActor3D.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMoveToLocationOrActor3DOutputPin);

UCLASS(BlueprintType, meta=(ExposedAsyncProxy = AsyncAction))
class NAVIGATIONGRID_API UAAMoveToLocationOrActor3D : public UBlueprintAsyncActionBase, public FTickableGameObject
{
	GENERATED_BODY()
	
public:
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAsyncMoveToLocationOrActor3DSignature, UAAMoveToLocationOrActor3D*, AsyncAction);
	FAsyncMoveToLocationOrActor3DSignature FinishedDelegate;
	
	UFUNCTION(BlueprintCallable, DisplayName="Async Action Move to Location or Actor 3D" ,meta = (WorldContext = "WorldContext", AutoCreateRefTerm="Location"), Category = "Navigation Grid | Async Action")
	static UAAMoveToLocationOrActor3D* MoveToLocationOrActor3D(const UObject* WorldContext, APawn* Pawn, FVector Location);

	//Should fire every tick right after the move command has been given
	UPROPERTY(BlueprintReadOnly, Category= "Move to Location or Actor 3D", BlueprintAssignable)
	FMoveToLocationOrActor3DOutputPin OnMove;

	UPROPERTY(BlueprintReadOnly, Category = "Move to Location or Actor 3D", BlueprintAssignable)
	FMoveToLocationOrActor3DOutputPin OnFinish;

	UPROPERTY(BlueprintReadOnly, Category = "Move to Location or Actor 3D", BlueprintAssignable)
	FMoveToLocationOrActor3DOutputPin OnCanceled;

	UPROPERTY(BlueprintReadOnly, Category = "Move to Location or Actor 3D", BlueprintAssignable)
	FMoveToLocationOrActor3DOutputPin OnFailed;

	//Starts the action, automatically called when blueprint node is called
	virtual void Activate() override;
public:
	UPROPERTY(BlueprintReadOnly, Category = "Move to Location or Actor 3D")
	FVector LocationToMoveTo = FVector::ZeroVector;


public:
	UFUNCTION(BlueprintCallable, Category = "Move to Location or Actor 3D")
	void CancelMovement();

	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override
	{
		return ETickableTickType::Always;
	}
	virtual TStatId GetStatId() const override
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(UMoveToLocationOrActor3D, STATGROUP_Tickables);
	}
	virtual bool IsTickableWhenPaused() const override
	{
		return false;
	}
	virtual bool IsTickableInEditor() const override
	{
		return false;
	}

protected:
	void UpdateMove(float DeltaTime);

	//Clean up the action object
	void FinishMovement();

	UPROPERTY()
	TObjectPtr<APawn> MovingTarget;
	
	friend class UHeightNavigationWorldSubsystem;
};
