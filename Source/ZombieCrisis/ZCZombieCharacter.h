// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZCZombieCharacter.generated.h"

class UZCDeathAnimationComponent;
class UUZCFloatingScore;
class UDataTable;

UCLASS()
class ZOMBIECRISIS_API AZCZombieCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AZCZombieCharacter();
	void HandleElimination();
	void OnKnockbackFinished();

	// 死亡组件在读取倒地起始旋转前调用，蓝图负责将僵尸的各部位恢复到初始姿势。
	UFUNCTION(BlueprintImplementableEvent, Category = "Animation")
	void BP_ResetPoseBeforeDeath();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_PlayPaceAnimation();//徘徊的动画

	// 停止循环的徘徊动画，蓝图负责恢复寻路时的姿势。
	UFUNCTION(BlueprintImplementableEvent)
	void BP_StopPaceAnimation();

	void SetPacing(bool bNewPacing);

	float GetAttackKnockbackSpeed() const { return AttackKnockbackSpeed; }
	// 返回当前这只僵尸是否处于攻击状态。
	bool IsAttacking() const
	{
		return bIsAttacking;
	}
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "BasicSettings|HP")
	float MaxHealth = 100.f;
	float CurrentHealth=0.f;
	UPROPERTY(EditDefaultsOnly, Category = "ScoreWidget")
	TSubclassOf<UUZCFloatingScore> ScoreWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	TObjectPtr<UMaterialInterface> BloodDecalMaterial = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "ZC|Death")
	TObjectPtr<UZCDeathAnimationComponent> DeathAnimationComponent;

	// 近战命中时施加给对方的初始击退速度，单位 cm/s。
	UPROPERTY(EditDefaultsOnly, Category = "ZC|Attack", meta = (ClampMin = "0.0"))
	float AttackKnockbackSpeed = 300.f;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	bool IsDead();
	virtual float TakeDamage(
		float DamageAmount,
		const FDamageEvent& DamageEvent,
		AController* EventInstigator,
		AActor* DamageCauser
	) override;

	UFUNCTION(BlueprintCallable, Category = "Attack")
	virtual void StartAttack(AActor* NewTarget);//开始攻击

	UFUNCTION(BlueprintCallable, Category = "Attack")
	virtual void StopAttack(AActor* LeavingTarget);//停止攻击，即判定失效了

	UFUNCTION(BlueprintCallable, Category = "Attack")
	void AttackHitCheck();//动画播完后判断是否击中

	UFUNCTION(BlueprintCallable, Category = "Attack")
	virtual void AttackFinished();//角色未离开范围，一次攻击结束，会继续攻击

	void RestartAttackIfStillInRange();//如果离开就退出，否则执行Start Attack函数

	UFUNCTION(BlueprintImplementableEvent)//仅声明，实现由蓝图来
	void BP_PlayAttackAnimation();//蓝图实现攻击动画

	UFUNCTION(BlueprintImplementableEvent)
	void BP_PlayHitReactionAnimation();

	UFUNCTION()
	void HandleSpatialMovementUpdated(
		float DeltaSeconds, FVector OldLocation, FVector OldVelocity
	);

	UPROPERTY()
	TObjectPtr<AActor> AttackTarget = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float AttackDamage = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bIsAnimationStarted = false;
	bool bIsAttacking = false;
	// 记录是否处于徘徊表现中，避免追踪计时器重复启动同一个动画。
	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	bool bIsPacing = false;
	bool bIsTargetInAttackRange = false;
	bool bIsDead = false;
};
