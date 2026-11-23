// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCWeaponBombAndWall.h"
#include "ZCPlacementComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/BoxComponent.h"
#include "ZCZombieCharacter.h"
#include "ZCCharacterSpatialSubsystem.h"
#include "ZCGroundDecal.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"

void AZCWeaponBombAndWall::SetBasicProperty(const FZCWeaponComputedStats& States)
{
	UpdateProperty(States);

	switch (TriggerType) {
		case EZCExplosiveTriggerType::Damage :
			CurrentHealth = MaxHealth;
			break;
		case EZCExplosiveTriggerType::Overlap:
			break;
		case EZCExplosiveTriggerType::Timed:
		{
			GetWorldTimerManager().SetTimer(
				TimedBoomHandle,
				this,
				&AZCWeaponBombAndWall::Explosion,
				States.FuseDelay,
				false
			);
			break;
		}
	}
}

AZCWeaponBombAndWall::AZCWeaponBombAndWall()
{
	PlacementComponent = CreateDefaultSubobject<UZCPlacementComponent>(
		TEXT("PlacementComponent")
	);
}

float AZCWeaponBombAndWall::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (TriggerType != EZCExplosiveTriggerType::Damage) return 0.0f;

	if (CurrentHealth <= 0 || !IsValid(DamageCauser)) {
		return 0.0f;
	}

	const float ActualDamage = Super::TakeDamage(
		DamageAmount,
		DamageEvent,
		EventInstigator,
		DamageCauser
	);

	if (ActualDamage <= 0.f) {
		return 0.f;
	}
	CurrentHealth = CurrentHealth - ActualDamage;
	if (CurrentHealth <= 0) {
		Explosion();
	}
	return ActualDamage;
}

/**
 * 将最终配置逐项复制到这个武器实例，沿用 ZCWeaponGun 的更新方式。
 * Value：项目的最终武器属性，装备或强化刷新时由玩家传入。
 * 返回值：无。已放置实体应在生成时接收配置，不随装备实例一起刷新。
 */
void AZCWeaponBombAndWall::UpdateProperty(const FZCWeaponComputedStats& Value)
{
	Super::UpdateProperty(Value);
	// 同步基类已有的通用属性，不重复声明同名成员。
	ShotInterval = FMath::Max(0.02f, 1.0f / Value.FireRate);
	WeaponCapacity = Value.MagazineSize;
	bUseAmmo = Value.bUseAmmo;
	WeaponEffectSystem = Value.WeaponEffectSystem;
	GroundDecalMaterial = Value.GroundDecalMaterial;
	ExplosionSound = Value.ExplosionSound;
	ExplosionCameraShake = Value.ExplosionCameraShake;

	// 保存伤害和实体生命配置；刷新上限不等于恢复当前生命。
	WeaponDamage = Value.Damage;
	ExplosionRadius = Value.ExplosionRadius;
	MaxHealth = Value.MaxHealth;

	// 类别与触发条件分开保存：是否伤害不决定何时触发。
	WeaponType = Value.WeaponType;
	UseMode = Value.UseMode;
	TriggerType = Value.TriggerType;
	// 当前最终配置没有 bCanDamage 字段，按现有类别判断：爆炸物造成伤害。
	bCanDamage = Value.WeaponType == EZCWeaponType::Explosive;
	FuseDelay = Value.FuseDelay;
	OverlapTriggerRadius = Value.OverlapTriggerRadius;

	// 保存要生成的实体及其局部投掷初速度，供之后使用武器时读取。
	WorldActorClass = Value.WorldActorClass;
	ThrowVelocity = Value.ThrowVelocity;

	// 不重置 NextPistolFireTime，保持当前已经开始的使用冷却。
}

bool AZCWeaponBombAndWall::WeaponApply(FName NameIn)
{
	checkf(IsValid(PlacementComponent), TEXT("Invalid Component!"));
	if (!PlacementComponent->ManagePlacement(NameIn)) return false;
	return true;
}

void AZCWeaponBombAndWall::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (TriggerType != EZCExplosiveTriggerType::Overlap) return;
	if (!IsValid(OtherActor)) return;

	const FVector OtherPosition = OtherActor->GetActorLocation();
	const FVector ThisPosition = GetActorLocation();
	if (FVector::Dist2D(OtherPosition, ThisPosition) > ExplosionRadius) return;

	if (!OtherActor->IsA<AZCZombieCharacter>()) return;

	Explosion();
}

void AZCWeaponBombAndWall::Explosion()
{
	//伤害，特效
	
	const bool bHasBlastDamage = bCanDamage && WeaponDamage > 0.f && ExplosionRadius > 0.f;
	// 在查询目标前生成一次贴花，空炸也能留痕。假墙使用较小的投射范围和较短的寿命。
	const float DecalHalfSize = bHasBlastDamage ? 110.f : 75.f;
	const float DecalLifeSpan = bHasBlastDamage ? 20.f : 12.f;
	ZCGroundDecal::Spawn(this, GroundDecalMaterial, DecalHalfSize, DecalLifeSpan);

	if (bHasBlastDamage) {
		if (UZCCharacterSpatialSubsystem* Spatial = GetWorld()->GetSubsystem<UZCCharacterSpatialSubsystem>()) {
			FVector Origin = GetActorLocation();
			FVector2D Center = FVector2D(Origin);
			FVector2D Extent(ExplosionRadius, ExplosionRadius);
			
			TArray<TWeakObjectPtr<AActor>> Candidates;
			Spatial->QueryActors(FBox2D(Center - Extent, Center + Extent), Candidates);

			const double RadiusSquared = FMath::Square(static_cast<double>(ExplosionRadius));
			for (TWeakObjectPtr<AActor>& Candidate : Candidates) {
				if (!Candidate.IsValid()) continue;
				if (!Candidate->CanBeDamaged()) continue;
				if (FVector::DistSquared2D(Origin, Candidate->GetActorLocation()) > RadiusSquared)continue;
				UGameplayStatics::ApplyDamage(
					Candidate.Get(),
					WeaponDamage,
					nullptr,
					this,
					UDamageType::StaticClass()
				);
			}
		}
	}

	// 表里没有填写特效时，只跳过 Niagara，后续音效、抖动和实体移除照常执行。
	if (IsValid(WeaponEffectSystem))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, WeaponEffectSystem, GetActorLocation());
	}

	if (ExplosionCameraShake) {
		APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
		//获取相机管理
		if (IsValid(CameraManager)) {
			CameraManager->StartCameraShake(ExplosionCameraShake);
		}
	}
	// 在销毁实体之前提交位置音效，播放不需要持有实体。
	if (IsValid(ExplosionSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, GetActorLocation());
	}
	PlacementComponent->HandleWeaponElimination();
}

