// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ZCWeaponBasic.h"
#include "ZCWeaponTypes.h"
#include "ZCWeaponBombAndWall.generated.h"

class UZCPlacementComponent;
class UCameraShakeBase;
class UMaterialInterface;

/**
 * 
 */
UCLASS()
class ZOMBIECRISIS_API AZCWeaponBombAndWall : public AZCWeaponBasic
{
	GENERATED_BODY()
public:
	void SetBasicProperty(const FZCWeaponComputedStats& Stats);

protected:
	// 放置时从最终武器配置读取，爆炸或倒塌时使用。
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GroundDecalMaterial = nullptr;

	AZCWeaponBombAndWall();

	virtual float TakeDamage(
		float DamageAmount,
		const FDamageEvent& DamageEvent,
		AController* EventInstigator,
		AActor* DamageCauser
	) override;
	
	UPROPERTY(VisibleAnywhere, Category = "Placement")
	TObjectPtr<UZCPlacementComponent> PlacementComponent = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Explosion|Effects")
	TSubclassOf<UCameraShakeBase> ExplosionCameraShake;

	// 放置时从最终配置复制，实体爆炸时使用。
	UPROPERTY()
	TObjectPtr<USoundBase> ExplosionSound = nullptr;

	// 每个实例保存自己的属性；已经放下的实体不会共享后续强化的数据。
	float WeaponDamage = 0.0f; // 本实体触发作用时造成的伤害。
	float ExplosionRadius = 0.0f; // 爆炸伤害半径，单位为厘米。
	float MaxHealth = 0.0f; // 实体生命上限；当前生命在实体初始化时单独建立。
	float CurrentHealth = 0.f;
	float FuseDelay = 0.0f; // 定时触发等待的秒数。
	float OverlapTriggerRadius = 0.0f; // 地雷检测目标的半径，单位为厘米。

	EZCWeaponType WeaponType = EZCWeaponType::Wall; // 区分爆炸物和障碍物。
	EZCWeaponUseMode UseMode = EZCWeaponUseMode::SinglePress; // 按一次使用还是持续使用。
	EZCExplosiveTriggerType TriggerType = EZCExplosiveTriggerType::Damage; // 爆炸物的触发条件。
	bool bCanDamage = false; // true 执行伤害；false 仍可销毁实体、释放格子。

	// UE 的类引用：指定放置时要生成的 Actor 类；用 UPROPERTY 保留资源引用。
	UPROPERTY()
	TSubclassOf<AActor> WorldActorClass;

	// 投掷型实体的局部初速度（厘米/秒）；不投掷的物体使用零向量。
	FVector ThrowVelocity = FVector::ZeroVector;

	FTimerHandle TimedBoomHandle;

private:
	// 更新最终属性，不在这里启动计时、绑定触发事件或恢复当前生命。
	virtual void UpdateProperty(const FZCWeaponComputedStats& Value) override;
	virtual bool WeaponApply(FName NameIn) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	void Explosion();
};
