// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ZCGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnScoreChangedSignature,
	int32,
	CurrentScore
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnComboKillChangedSignature,
	int32,
	ComboKill
);
/**
 * 
 */
UCLASS()
class ZOMBIECRISIS_API AZCGameState : public AGameStateBase
{
	GENERATED_BODY()
public:
	void AddScore(int32 Amount);
	int32 GetCurrentScore() const;
protected:
	UPROPERTY(BlueprintAssignable, Category = "Score")
	FOnScoreChangedSignature OnScoreChange;

	UPROPERTY(BlueprintAssignable)
	FOnComboKillChangedSignature OnComboKillChanged;
	void SubtractComboKill();
private:
	int32 CurrentScore = 0;
	int32 ComboKill = 0;
	FTimerHandle ComboKillSetterHandle;
};
