// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Engine/TimerHandle.h"
#include "ZCPlayerCharacter.generated.h"

class USoundBase;
class UMaterialInterface;

class UInputAction;
class UInputMappingContext;
class UZCDeathAnimationComponent;
struct FInputActionValue;
struct FZCWeaponComputedStats;
class AZCWeaponBasic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnHealthChangedSignature,
	float,
	BloodPercent
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnWeaponChangedSignature,
	FText, NewWeaponName,
	bool, bUseAmmo,//是否使用弹药决定ui是否显示剩余弹药数
	int32, CurrentAmmo
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnGetHurtSignature,
	FText,
	NewWeaponName
);

UCLASS()
class ZOMBIECRISIS_API AZCPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AZCPlayerCharacter();

	void OnKnockbackFinished();

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnHealthChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "ZC|Weapon")
	FOnWeaponChangedSignature OnWeaponChanged;

	void AddNewWeapon(const FName& NewWeapon);

	// GameMode 通知后按 WeaponName 重读 Computed；仅 bRefillAmmo 为 true 时补满该武器。
	void RefreshWeaponProperties(const FName& WeaponName, bool bRefillAmmo);

	// NewMaxHealth 为新上限；当前生命增加上限增加量的 60%，并通知血条。
	void ApplyMaxHealthUpgrade(float NewMaxHealth);

	bool ApplyHealthCrate();

	TPair<bool, FName> ApplyAmmoCrate();
protected:
	// 玩家在地面留下的血迹材质，由玩家蓝图的类默认值配置。
	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	TObjectPtr<UMaterialInterface> BloodDecalMaterial = nullptr;

	UFUNCTION()
	void HandleSpatialMovementUpdated(
		float DeltaSeconds, FVector OldLocation, FVector OldVelocity
	);

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZC|Input")
	TObjectPtr<UInputMappingContext> PlayerMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZC|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZC|Input")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditDefaultsOnly, Category = "ZC|Input")
	TObjectPtr<UInputAction> ChangeWeaponAction;

	// 玩家主动成功切到另一把武器时播放。
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> WeaponSwitchSound = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "ZC|Input")
	TObjectPtr<UInputAction> PauseGameAction;

	UPROPERTY(EditDefaultsOnly, Category = "ZC|UI")
	TSubclassOf<UUserWidget> PauseMenuWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> PauseMenuWidget = nullptr;

	UFUNCTION(BlueprintCallable)
	void ClosePauseWidget();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		Category = "ZC|Weapon")
	float DamageTraceHeight = 50.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		Category = "BasicSettings|HP")
	float MaxHealth = 100.0f;

	float CurrentHealth;

	UPROPERTY(BlueprintReadOnly)
	float BloodPercent;

	UPROPERTY(VisibleAnywhere, Category = "ZC|Death")
	TObjectPtr<UZCDeathAnimationComponent> DeathAnimationComponent;

	virtual float TakeDamage(
		float DamageAmount,
		const FDamageEvent& DamageEvent,
		AController* EventInstigator,
		AActor* DamageCauser
	) override;
	UPROPERTY(EditDefaultsOnly, Category = "ZC|Speed")
	float RotateRateY = 180.f;

	UFUNCTION(BlueprintImplementableEvent, Category = "ZC|Weapon")
	void BP_ApplyNewWeaponVisual(TSubclassOf<AActor> VisualClass,
		const FTransform& RelativeTransform);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason);

	TArray<FName> Weapons;
	TArray<FName> SupplyWeapons;//补给候选数组

	UFUNCTION(BlueprintImplementableEvent)
	void BP_PlayHitReactionAnimation();

	int32 QueryAmmoCapacity(FName& Name);
private:
	void Move(const FInputActionValue& Value);
	void FireOnHold();
	void FireStarted();
	void FireWeapon();
	void ChangeWeapons(const FInputActionValue & Value);
	void TogglePause();
	bool ApplyNewWeapon();
	bool IsDead();
	void ChangeWeaponProperty(const FZCWeaponComputedStats& Values);
	FText GetWeaponDisplayName(FName WeaponName) const;
	bool bIsDead = false;
	float NextPistolFireTime = 0.0f;
	int32 CurrentWeaponIndex = 0;//当前武器索引，可以找到fname
	AZCWeaponBasic* CurrentWeapon = nullptr;//当前使用的武器类
	FTimerHandle HitReactionTimerHandle;
	FVector KnockbackVelocityEachAxis;
	TMap<FName, TPair<bool, int32>> WeaponCurrentAmmo;//根据名字找是否消耗弹药，还剩多少弹药
};
