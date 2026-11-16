// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCZombieBossCharacter.h"
#include "ZCZombieBossFireBall.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "ZCPlayerCharacter.h"

FVector AZCZombieBossCharacter::GetFireBallStartLocation() const
{
	return SpawnTransform.GetLocation();
}

void AZCZombieBossCharacter::SpawnFireBall()
{
	if (!IsValid(AttackTarget)) return;

	FVector Direction = (AttackTarget->GetActorLocation() - this->GetActorLocation()).GetSafeNormal2D();
	if (FVector::DotProduct(
		Direction,
		GetActorForwardVector().GetSafeNormal2D())
		< FMath::Cos(FMath::DegreesToRadians(5.f))) {
		BP_LowerAttackAnimation();
		return;
	}
	if (!IsValid(FireBallClass)) return;
	UWorld* World = GetWorld();
	if (!IsValid(World)) return;

	const double NowTime = World->GetTimeSeconds();
	const double RemainingTime = NextFireTime - NowTime;
	if (RemainingTime > 0.0) {
		GetWorldTimerManager().SetTimer(
			AttackTimerHandle,
			this,
			&AZCZombieBossCharacter::SpawnFireBall,
			static_cast<float>(RemainingTime),
			false
		);
		return;
	}

	FActorSpawnParameters SpawnParas{};
	SpawnParas.Owner = this;

	SpawnTransform.SetLocation(
		GetCapsuleComponent()->GetComponentLocation()
		+
		GetActorForwardVector() * GetCapsuleComponent()->GetScaledCapsuleRadius()
	);

	AZCZombieBossFireBall* FireBall = World->SpawnActor<AZCZombieBossFireBall>(
		FireBallClass,
		SpawnTransform,
		SpawnParas
	);

	if (IsValid(FireBall)) {
		NextFireTime = NowTime + 1.0 / FireRate;
		//同帧执行，所以用原来的时间或者重新读都无伤大雅
	}

	GetWorldTimerManager().SetTimer(
		AttackTimerHandle,
		this,
		&AZCZombieBossCharacter::SpawnFireBall,
		1/FireRate,
		false
	);
}

void AZCZombieBossCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsTurning) {
		if (IsValid(AttackTarget)) {
			FVector Direction = (AttackTarget->GetActorLocation() - this->GetActorLocation()).GetSafeNormal2D();
			if (FVector::DotProduct(
				Direction,
				GetActorForwardVector().GetSafeNormal2D()
			) < FMath::Cos(FMath::DegreesToRadians(5.f))) {
				const FRotator NextRotation = FMath::RInterpConstantTo(
					GetActorRotation(),
					Direction.Rotation(),
					DeltaTime,
					360.f
				);
				SetActorRotation(NextRotation);
			}
			else {
				bIsTurning = false;
				StartAttack(AttackTarget);
			}
		}
	}
}

void AZCZombieBossCharacter::StartAttack(AActor* NewTarget)
{
	AttackTarget = NewTarget;
	//bIsTargetInAttackRange = true;
	//bIsAttacking = true;

	AAIController* BossController = Cast<AAIController>(GetController());
	if (IsValid(BossController)) {
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Stop Navigation.")
		);
		BossController->PauseMove(FAIRequestID::CurrentRequest);
		//BossController->StopMovement();
	}
	if (!IsValid(NewTarget)) {
		AttackTarget = nullptr;
		return;
	}
	FVector Direction = NewTarget->GetActorLocation() - this->GetActorLocation();
	SetActorRotation(Direction.Rotation());

	//if (bIsAttacking) return;
	//bIsAttacking = true;

	BP_PlayAttackAnimation();//蓝图中会执行一次spawnfireball函数。
}


void AZCZombieBossCharacter::StopAttack(AActor* LeavingTarget)
{
	if (LeavingTarget != AttackTarget) return;

	//bIsAttacking = false;
	//bIsTargetInAttackRange = false;
	AttackTarget = nullptr;
	bIsTurning = false;

	GetWorldTimerManager().ClearTimer(AttackTimerHandle);

	AAIController* BossController = Cast<AAIController>(GetController());
	if (IsValid(BossController)) {
		BossController->ResumeMove(FAIRequestID::CurrentRequest);
	}
}
