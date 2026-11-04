// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ZCPlacementComponent.generated.h"

class ATargetPoint;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class ZOMBIECRISIS_API UZCPlacementComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UZCPlacementComponent();

	UFUNCTION(BlueprintCallable)
	void ManagePlacement(FName NameIn);
	void HandleWeaponElimination();
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	void SpawnEntity(FName NameIn);//namein仅测试，后续删除
	
	UPROPERTY(EditInstanceOnly)
	TObjectPtr<ATargetPoint> TestPoint = nullptr;

	FVector PlacePosition;
	int32 SpawnIndexX, SpawnIndexY;
};
