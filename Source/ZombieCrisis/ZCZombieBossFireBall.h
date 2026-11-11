// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZCZombieBossFireBall.generated.h"

class UNiagaraSystem;

UCLASS()
class ZOMBIECRISIS_API AZCZombieBossFireBall : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AZCZombieBossFireBall();
	float GetKnockbackSpeed() const { return KnockbackSpeed; }

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "TimeSettings")
	float FlyingDuration;

	UPROPERTY(EditDefaultsOnly, Category = "TimeSettings")
	float ScaleDuration;

	UPROPERTY(EditDefaultsOnly, Category = "TimeSettings")
	float FlyingSpeed;

	// 火球命中时施加给对方的初始击退速度，单位 cm/s。
	UPROPERTY(EditDefaultsOnly, Category = "ZC|Damage", meta = (ClampMin = "0.0"))
	float KnockbackSpeed = 300.f;

	UFUNCTION(BlueprintCallable)
	void HandleOverlap(AActor* OtherActor);

	UPROPERTY(EditAnywhere, Category = "FX")
	TObjectPtr<UNiagaraSystem> BoomSystem = nullptr;

	float ElapsedTime = 0.f;
	FVector FlyingDirection;
	FVector StartPosition;
	bool bBeginRecoil = false;
	bool bHasExploded = false;
	void Explode(AActor* DamageTarget = nullptr);
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
