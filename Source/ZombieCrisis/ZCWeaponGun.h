// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ZCWeaponBasic.h"
#include "ZCWeaponGun.generated.h"

class USoundBase;



/**
 * 
 */
UCLASS()
class ZOMBIECRISIS_API AZCWeaponGun : public AZCWeaponBasic
{
	GENERATED_BODY()
public:

protected:
	int32 WeaponDamage;
	int32 TraceCount;
	float BulletDegrees;
	float DamageRange;
	float StartDegreeOffset;
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> MuzzleFlashSystem = nullptr;

	// 当前枪械实例的开火声音，装备或刷新配置时从 Computed 读取。
	UPROPERTY()
	TObjectPtr<USoundBase> FireSound = nullptr;
private:
	virtual bool WeaponApply(FName NameIn) override;
	virtual void UpdateProperty(const FZCWeaponComputedStats& Value) override;
};
