// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCZombieBossFireBall.h"
#include "ZCZombieBossCharacter.h"
#include "ZCPlayerCharacter.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

namespace
{
	constexpr ECollisionChannel FireBallChannel = ECC_GameTraceChannel4;
}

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
	if (UPrimitiveComponent* Collision = Cast<UPrimitiveComponent>(GetRootComponent())) {
		Collision->SetCollisionObjectType(FireBallChannel);
		Collision->SetCollisionResponseToChannel(FireBallChannel, ECR_Ignore);
	}

	AZCZombieBossCharacter* FireBallOwner = Cast<AZCZombieBossCharacter>(Owner);
	if (!IsValid(FireBallOwner)) return;
	FlyingDirection = FireBallOwner->GetActorForwardVector();
	StartPosition = FireBallOwner->GetFireBallStartLocation();
}

void AZCZombieBossFireBall::HandleOverlap(AActor* OtherActor)
{
	if (!IsValid(OtherActor) 
		|| OtherActor->IsA<AZCZombieBossFireBall>()
		|| IsValid(GetOwner()) && OtherActor == GetOwner()
		) return;
	Explode(OtherActor);
}

void AZCZombieBossFireBall::Explode(AActor* DamageTarget)
{
	if (bHasExploded) return;
	bHasExploded = true;
	if (IsValid(DamageTarget)) {
		UGameplayStatics::ApplyDamage(DamageTarget, 20.f, nullptr, this, UDamageType::StaticClass());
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
		FHitResult Hit;
		SetActorLocation(CurrentPosition, true, &Hit);
		if (Hit.bBlockingHit) {
			Explode();//为了撞墙时能爆炸，无伤害。
		}
	}
	else {
		SetActorScale3D(FVector(ElapsedTime / ScaleDuration + 1));
	}
}

