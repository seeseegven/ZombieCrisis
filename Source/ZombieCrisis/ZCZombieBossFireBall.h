// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZCZombieBossFireBall.generated.h"

UCLASS()
class ZOMBIECRISIS_API AZCZombieBossFireBall : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AZCZombieBossFireBall();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "TimeSettings")
	float FlyingDuration;

	UPROPERTY(EditDefaultsOnly, Category = "TimeSettings")
	float ScaleDuration;

	UPROPERTY(EditDefaultsOnly, Category = "TimeSettings")
	float FlyingSpeed;

	float ElapsedTime = 0.f;
	FVector FlyingDirection;
	FVector StartPosition;
	bool bIsFlying = false;
	bool bBeginRecoil = false;
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
