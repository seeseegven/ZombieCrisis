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
	void ManagePlacement();
	void HandleWeaponElimination();
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	void SpawnEntity();
	
	UPROPERTY(EditInstanceOnly)
	TObjectPtr<ATargetPoint> TestPoint = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Placement")
	TSubclassOf<AActor> PlaceClass;

	FVector PlacePosition;
	int32 SpawnIndexX, SpawnIndexY;
};
