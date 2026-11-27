// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ZCWeaponTypes.h"
#include "ZCPlayerProgressionComponent.generated.h"

class UDataTable;

// 根据本次等级奖励的分支得出的提示类别，仅供 C++ 使用。
enum class EZCProgressionNoticeType : uint8
{
	None,
	WeaponUnlock,
	WeaponUpgrade,
	PlayerUpgrade,
};

//                   在zombie crisis分类下可以找到，蓝图内可以添加组件
UCLASS( ClassGroup=(ZombieCrisis), meta=(BlueprintSpawnableComponent) )
class ZOMBIECRISIS_API UZCPlayerProgressionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UZCPlayerProgressionComponent();

	UFUNCTION(BlueprintCallable, Category = "ZC|Progression")
	void InitializeProgression();

	//                     纯函数，只读取数据
	UFUNCTION(BlueprintPure, Category = "ZC|Progression")
	int32 GetPlayerLevel() const {
		return PlayerLevel;
	}

	void ApplyNewLevelRewards();
	// 每次分数补给触发尝试一条；失败保留当前行，表尾停止。
	void ApplyNewScoreRewards();

	const TMap<FName, FZCWeaponComputedStats>& GetWeaponStates() const;
	// 按内部武器行名查询界面使用的本地化名称。
	FText GetWeaponDisplayName(FName WeaponName) const;
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	//                        仅修改默认值，不能改实例对象
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZC|Data")
	TObjectPtr<UDataTable> WeaponDefinitions;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZC|Data")
	TObjectPtr<UDataTable> LevelRewards;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZC|Data")
	TObjectPtr<UDataTable> ScoreRewards;
	
private:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, 
		Category = "ZC|Progression", meta = (AllowPrivateAccess="true"))
	int32 PlayerLevel = 0;                    //              私有变量，但是可以通过反射系统读取
	// 已成功领取的分数奖励行数，与 PlayerLevel 分开推进。
	int32 ScoreRewardIndex = 0;

	// Table 提供奖励，RewardIndex 保存成功进度；无行或应用失败均不推进。
	void TryApplyNextReward(UDataTable* Table, int32& RewardIndex);
	// 两张表共用的执行入口；true 表示奖励已实际应用（None 为明确的空档）。
	bool ApplyReward(const FZCLevelRewardRow& Reward);

	// 按定义表行名保存本局最终配置；后续奖励直接更新对应 Computed 数值。
	UPROPERTY(VisibleInstanceOnly, Category = "ZC|Progression")
	TMap<FName, FZCWeaponComputedStats> WeaponStates;

	/**
	 * 开局将武器定义表转换成本局最终配置，只复制每类武器适用的字段。
	 * 参数：无，读取组件配置的 WeaponDefinitions。
	 * 返回值：无，清空并重新填充 WeaponStates；仅在开局或明确重置本局时调用。
	 */
	void InitializeComputedWeapons();
};
