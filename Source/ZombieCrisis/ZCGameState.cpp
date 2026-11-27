// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCGameState.h"
#include "ZCGameMode.h"
#include "Kismet/GameplayStatics.h"

int32 AZCGameState::GetCurrentScore() const
{
    return CurrentScore;
}

void AZCGameState::SubtractComboKill()
{
    if (ComboKill <= 0) return;

    ComboKill--;
    OnComboKillChanged.Broadcast(ComboKill);
    GetWorldTimerManager().SetTimer(
        ComboKillSetterHandle,
        this,
        &AZCGameState::SubtractComboKill,
        2.f,
        false
    );
}

void AZCGameState::AddScore(int32 Amount)
{
    AZCGameMode* GameMode = Cast<AZCGameMode>(UGameplayStatics::GetGameMode(this));
    if (!IsValid(GameMode)) return;

    ComboKill++;
    GetWorldTimerManager().SetTimer(
        ComboKillSetterHandle,
        this,
        &AZCGameState::SubtractComboKill,
        2.f,
        false
    );

    const int32 PreviousScore = CurrentScore;
    CurrentScore += Amount + (ComboKill - 1) * 20;
    OnScoreChange.Broadcast(CurrentScore);
    OnComboKillChanged.Broadcast(ComboKill);

    constexpr int32 ScorePerCrate = 1000;
    if (CurrentScore / ScorePerCrate > PreviousScore / ScorePerCrate) {
        GameMode->SpawnSupplyCrate();
        // 与现有补给请求一一对应；落点失败不阻止成长，跨多档仍只读一行。
        GameMode->ApplyScoreReward();
    }
    
}
