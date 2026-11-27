// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ZCGameMode.generated.h"

/**
 * 
 */

class AZCZombieSpawner;
class UZCPlayerProgressionComponent;
class UVerticalBox;
class UBorder;
enum class EZCPlayerUpgradeType : uint8;

UCLASS()
class ZOMBIECRISIS_API AZCGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AZCGameMode();
	void HandleEnemyKilled(AActor* KilledEnemy, AController* KillerController);
	void HandlePlayerDied();

	virtual void StartPlay() override;

	UFUNCTION(BlueprintImplementableEvent)
	void BP_DisplayFinalScore(int32 FinalScore);

	UFUNCTION(BlueprintImplementableEvent)
	void BP_DisplayCurrentWave(int32 CurrentWave);

	UFUNCTION(BlueprintCallable)
	void HandleRestartLevel();

	UFUNCTION(BlueprintCallable)
	bool HandlePickUpHealthCrate();

	UFUNCTION(BlueprintCallable)
	bool HandlePickUpAmmoCrate();

	UFUNCTION(BlueprintCallable)
	void HandleReturnMainMenu();

	UFUNCTION(BlueprintCallable)
	void SetCanPlaceSupplyStates(FVector Position);

	UFUNCTION(BlueprintCallable)
	void SetBattleSound(float Value);

	UFUNCTION(BlueprintCallable)
	const float GetBattleSound() const;

	// 成功向玩家添加下一把武器才推进 UnlockIndex；失败返回 false。
	bool UnlockWeapon();
	void ApplyScoreReward();
	// Type 是本次奖励类型；WeaponName 是实际强化的武器行名，其他奖励传 NAME_None。
	void ApplyHintUI(EZCPlayerUpgradeType Type, const FName& WeaponName);

	// 按升级类型选择下一把适用武器并循环推进该类型索引；无适用项返回 NAME_None。
	FName GetNextUpgradeWeapon(EZCPlayerUpgradeType Type);

	// 组件修改 Computed 后经此通知玩家；true 仅表示本次弹量奖励需要补满数量。
	void NotifyWeaponPropertiesChanged(const FName& WeaponName, bool bRefillAmmo);

	// NewMaxHealth 是奖励表给出的新生命上限，由玩家处理自己的剩余生命和血条。
	bool UpgradePlayerMaxHealth(float NewMaxHealth);

	const TObjectPtr<UZCPlayerProgressionComponent>& GetPlayerProgressionComponent() const;
	TPair<int32, int32> GetRowAndCol(float X, float Y);
	bool CheckCanPlace(int32 X, int32 Y);
	bool CheckPosIsValid(float PosX, float PosY);
	void SpawnSupplyCrate();
	void SetCanPlaceStatus(int32 X, int32 Y);
	FVector GetGridPosition(int32 X, int32 Y);
	void SpawnBossOnSide();
	float GetGridSize() const { return Length; }
protected:
	void InitializePlaceArray();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_SetSupplyHint(const FText& Type, const FText& Target, const FText& Result);

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> GameNoticeClass;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UUserWidget> GameNotice = nullptr;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UVerticalBox> VerticalBox_NoticeList;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> NoticeItemClass;

	// 蓝图收到提示事件后，从这里读取本次刚创建的 Item。
	UPROPERTY(BlueprintReadOnly, Category = "ZC|UI")
	TObjectPtr<UUserWidget> NoticeItem = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Score")
	int32 ZombieKilledScore = 100;

	UPROPERTY()
	TArray<TObjectPtr<AZCZombieSpawner>> MainZombieSpawners;

	UPROPERTY()
	TArray<TObjectPtr<AZCZombieSpawner>> SideZombieSpawners;

	UPROPERTY(EditAnywhere, Category = "ZC|Weapon")
	TArray<FName> Weapons;//全局配置的武器，升级什么的都用该数组和对应指针。不存具体数据，单纯作为索引
	FName CurrentWeapon;

	int32 CurrentAliveZombie = 0;//场上还剩余的僵尸，全死完进入下一波
	int32 Wave = 0;//当前波次
	TPair<int32, int32> ManageSpawningCount();//管理每波每个生成点产生的僵尸数量
	FTimerHandle WaveTimerHandle;//波次之前间隔的计时器

	void SpawningEachWave();

	float MinX = -2000.f;
	float MinY = -600.f;
	float MaxX = -800.f;
	float MaxY = 600.f;
	float Length = 200.f;

	TArray<TArray<bool>> CanPlaceWeapon;//武器生成判定
	TArray<TArray<bool>> CanPlaceSupply;//补给箱

private:
	bool bHasSpawnedSideBoss;

	bool RandomSpawn(const FIntRect& Range);
	void SpecifiedSpawn(const FIntRect& Range);
	FIntRect GetSupplySpawnRect() const;

	int32 UnlockIndex = 0;
	int32 DamageMuliplierIndex = 0;
	int32 FireRateIndex = 0;
	int32 AmmoCapacityIndex = 0;
	int32 DamageRangeIndex = 0;
	int32 SpreadMultiplierIndex = 0;
	int32 ExplosionRadiusIndex = 0;
	int32 TraceCountIndex = 0;

	//运行时的玩家升级增益
	UPROPERTY(VisibleAnywhere, Category = "ZC|Progression")
	TObjectPtr<UZCPlayerProgressionComponent> PlayerProgression = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Crate")
	TArray<TSubclassOf<AActor>> CrateCandidate;

	float BattleSound = 1.f;
	int32 CurrentHealCrate = 0;
	int32 CurrentAmmoCrate = 0;
};
