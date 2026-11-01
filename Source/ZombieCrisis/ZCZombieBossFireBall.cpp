// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCZombieBossFireBall.h"
#include "ZCZombieBossCharacter.h"
#include "ZCPlayerCharacter.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

// Sets default values
AZCZombieBossFireBall::AZCZombieBossFireBall()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AZCZombieBossFireBall::BeginPlay()
{
	Super::BeginPlay();

	AZCZombieBossCharacter* FireBallOwner = Cast<AZCZombieBossCharacter>(Owner);
	if (!IsValid(FireBallOwner)) return;
	FlyingDirection = FireBallOwner->GetActorForwardVector();
	StartPosition = FireBallOwner->GetFireBallStartLocation();
}

void AZCZombieBossFireBall::HandleOverlap(AActor* OtherActor)
{
	if (!IsValid(OtherActor)) return;
	if (OtherActor->IsA<AZCZombieCharacter>() || 
		OtherActor->IsA<AZCPlayerCharacter>()) {
		UGameplayStatics::ApplyDamage(
			OtherActor,
			20.f,
			nullptr,
			this,
			UDamageType::StaticClass()
		);
	}

	if (IsValid(BoomSystem)) {
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this,
			BoomSystem,
			GetActorLocation()
		);
	}

	Destroy();
}

// Called every frame
void AZCZombieBossFireBall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ElapsedTime > (ScaleDuration + FlyingDuration)) {
		Destroy();
		return;
	}
	ElapsedTime += DeltaTime;
	if (ElapsedTime > ScaleDuration) {
		if (!bBeginRecoil) {
			bBeginRecoil = true;
			AZCZombieBossCharacter* Boss = Cast<AZCZombieBossCharacter>(GetOwner());
			if (IsValid(Boss)) {
				Boss->BP_PlayFireRecoil();
			}
		}
		float Alpha = FMath::Clamp(
			(ElapsedTime - ScaleDuration) / (FlyingDuration + ScaleDuration),
			0.f, 1.f
		);

		FVector EndPosition = StartPosition + FlyingDirection * FlyingDuration * FlyingSpeed;
		FVector CurrentPosition = FMath::Lerp(StartPosition, EndPosition, Alpha);
		SetActorLocation(CurrentPosition, true);
	}
	else {
		SetActorScale3D(FVector(ElapsedTime / ScaleDuration + 1));
	}
}

