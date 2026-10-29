// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ZCZombieCharacter.h"
#include "ZCZombieBossCharacter.generated.h"

class AZCZombieBossFireBall;

/**
 * 
 */
UCLASS()
class ZOMBIECRISIS_API AZCZombieBossCharacter : public AZCZombieCharacter
{
	GENERATED_BODY()
public:
	FVector GetFireBallStartLocation() const;

	virtual void AttackFinished() override;
protected:
	UPROPERTY(EditDefaultsOnly, Category = "FireBall")
	TSubclassOf<AZCZombieBossFireBall> FireBallClass;

	UFUNCTION(BlueprintCallable)
	void SpawnFireBall();

	virtual void StartAttack(AActor* NewTarget) override;

	virtual void StopAttack(AActor* LeavingTarget) override;

	FTransform SpawnTransform = FTransform::Identity;
};
