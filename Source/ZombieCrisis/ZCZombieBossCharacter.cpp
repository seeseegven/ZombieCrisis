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
	if (!IsValid(FireBallClass)) return;
	UWorld* World = GetWorld();
	if (!IsValid(World)) return;


	FActorSpawnParameters SpawnParas{};
	SpawnParas.Owner = this;

	AZCZombieBossFireBall* FireBall = World->SpawnActor<AZCZombieBossFireBall>(
		FireBallClass,
		SpawnTransform,
		SpawnParas
	);
}

void AZCZombieBossCharacter::StartAttack(AActor* NewTarget)
{
	AttackTarget = NewTarget;
	bIsTargetInAttackRange = true;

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
	if (!IsValid(NewTarget)) return;
	FVector Direction = NewTarget->GetActorLocation() - this->GetActorLocation();
	SetActorRotation(Direction.Rotation());

	if (bIsAttacking) return;
	bIsAttacking = true;
	SpawnTransform.SetLocation(
		GetCapsuleComponent()->GetComponentLocation()
		+
		GetActorForwardVector()*GetCapsuleComponent()->GetScaledCapsuleRadius()
	);

	BP_PlayAttackAnimation();
}

void AZCZombieBossCharacter::AttackFinished()
{
	/*
	bIsAttacking = false;
	bIsAnimationStarted = false;
	*/
	if (!bIsTargetInAttackRange || !IsValid(AttackTarget)) {
		AttackTarget = nullptr;
		return;
	}

	FVector Direction = AttackTarget->GetActorLocation() - this->GetActorLocation();
	SetActorRotation(Direction.Rotation());

	SpawnTransform.SetLocation(
		GetCapsuleComponent()->GetComponentLocation()
		+
		GetActorForwardVector() * GetCapsuleComponent()->GetScaledCapsuleRadius()
	);

	GetWorldTimerManager().SetTimerForNextTick(
		this,
		&AZCZombieBossCharacter::SpawnFireBall
	);
}

void AZCZombieBossCharacter::StopAttack(AActor* LeavingTarget)
{
	if (LeavingTarget != AttackTarget) return;

	bIsAttacking = false;
	bIsTargetInAttackRange = false;
	AttackTarget = nullptr;

	AAIController* BossController = Cast<AAIController>(GetController());
	if (IsValid(BossController)) {
		BossController->ResumeMove(FAIRequestID::CurrentRequest);
	}
}
