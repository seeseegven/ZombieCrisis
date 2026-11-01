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

	// 通知蓝图播放后坐力，无参数、无返回值。
	UFUNCTION(BlueprintImplementableEvent)
	void BP_PlayFireRecoil();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "FireBall")
	TSubclassOf<AZCZombieBossFireBall> FireBallClass;

	UPROPERTY(EditDefaultsOnly)
	float RotationSpeed;

	UPROPERTY(EditDefaultsOnly)
	float FireRate;

	UFUNCTION(BlueprintCallable)
	void SpawnFireBall();

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(BlueprintReadWrite)
	bool bIsTurning;

	// UE BlueprintImplementableEvent：C++ 请求落手，由蓝图播放表现。
	
	// 无参数、无返回值；这种事件不在 C++ 中实现函数体。
	UFUNCTION(BlueprintImplementableEvent)
	void BP_LowerAttackAnimation();

	virtual void StartAttack(AActor* NewTarget) override;

	virtual void StopAttack(AActor* LeavingTarget) override;

	FTransform SpawnTransform = FTransform::Identity;

	FTimerHandle AttackTimerHandle;
};
