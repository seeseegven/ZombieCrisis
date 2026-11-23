// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCGroundDecal.h"
#include "Kismet\GameplayStatics.h"
#include "Components\DecalComponent.h"

void ZCGroundDecal::Spawn(AActor* Source, UMaterialInterface* Material, float HalfSize, float LifeSpan)
{
	if (!IsValid(Source) || !IsValid(Material)) return;

	UWorld* World = Source->GetWorld();
	if (!IsValid(World)) return;

	FVector Origin = Source->GetActorLocation();
	FVector Start = Origin + FVector(0.f, 0.f, 25.f);
	FVector End = Origin - FVector(0.f, 0.f, 250.f);

	//仅查询worldstatic类型的网格体
	FCollisionObjectQueryParams Object(ECC_WorldStatic);
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(Source);

	FHitResult GroundHit;
	if (!World->LineTraceSingleByObjectType(GroundHit, Start, End, Object, Query)) {
		return;
	}

	float MultiplierY = FMath::RandRange(0.7f, 1.4f);
	float MultiplierZ = FMath::RandRange(0.7f, 1.4f);
	float DecalRandomRotation = FMath::RandRange(0.f, 360.f);
	FRotator Rotation = (-GroundHit.ImpactNormal).Rotation();
	Rotation.Roll += DecalRandomRotation;
	UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(
		Source,
		Material,
		FVector(8.f, HalfSize * MultiplierY, HalfSize * MultiplierZ),
		GroundHit.ImpactPoint,
		Rotation,
		0.f
	);

	if (IsValid(Decal) && LifeSpan > 0.f) {
		float FadeDuration = FMath::Min(4.f, LifeSpan);
		float FadeStartDelay = LifeSpan - FadeDuration;//开始fade的延迟时间

		Decal->SetFadeOut(FadeStartDelay, FadeDuration, false);
	}
}
