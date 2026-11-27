// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ZCZombieAIController.generated.h"

/**
 * 
 */
UCLASS()
class ZOMBIECRISIS_API AZCZombieAIController : public AAIController
{
	GENERATED_BODY()
protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UPROPERTY(EditDefaultsOnly, Category = "AI")
	float DistanceThreshold = 5.f;
private:
	void UpdateChase();
	void UpdateZeroMoveStatus();

	FVector LastPosition;

	FTimerHandle ChaseTimerHandle;
	int32 ZeroMoveTimes = 0;

	// 无法直接追到玩家时，水平距离在此范围内就不再搜索备用点。单位：cm。
	float FallbackStopDistance = 200.f;

	// 下次允许搜索备用点的世界游戏时间。单位：秒；不限制直接追踪。
	double NextFallbackSearchTime = 0.0;
};
