// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCWeaponGun.h"
#include "ZCWeaponTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/SceneComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

bool AZCWeaponGun::WeaponApply(FName NameIn)
{
	UWorld* World = GetWorld();
	if (!World) return false;

	AActor* WeaponOwner = GetOwner();
	if (!IsValid(WeaponOwner)) return false;
	AController* PC = WeaponOwner->GetInstigatorController();

	const float CurrentTime = World->GetTimeSeconds();

	if (CurrentTime < NextPistolFireTime) return false;
	NextPistolFireTime = CurrentTime + ShotInterval;

	TArray<USceneComponent*> SceneComponents;
	WeaponOwner->GetComponents<USceneComponent>(SceneComponents, true);
	//获取玩家身上的组件，SceneComponents变量接收结果，true表示递归寻找子actor的组件
	USceneComponent* MuzzlePoint = nullptr;
	for (USceneComponent* Component : SceneComponents) {
		if (IsValid(Component) && Component->GetFName() == TEXT("MuzzlePoint")) {
			MuzzlePoint = Component;
			break;
		}
	}
	if (!IsValid(MuzzlePoint)) return false;

	FVector AimDirection = WeaponOwner->GetActorForwardVector();
	AimDirection.Z = 0.0f;
	if (!AimDirection.Normalize()) return false;
	//BP_PlayMuzzleFlash();
	FVector TraceStart = MuzzlePoint->GetComponentLocation();
	FVector TraceEnd = TraceStart + AimDirection * DamageRange;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);//忽略自己
	QueryParams.AddIgnoredActor(WeaponOwner);

	if (IsValid(MuzzleFlashSystem)) {
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			MuzzleFlashSystem,
			MuzzlePoint->GetComponentLocation(),
			MuzzlePoint->GetComponentRotation()
		);
	}

	float EachAngle = -StartDegreeOffset;//每次偏移多少度，初值为开始的偏移角度
	FVector LineDirection = AimDirection.RotateAngleAxis(EachAngle, FVector::UpVector);
	for (int32 Index = 0; Index < TraceCount; Index++) {
		// 先用本条弹道已经算好的偏角更新终点，再做命中检测。
		// 否则第一条会误用正前方终点，后面的射线也会晚一轮。
		TraceEnd = TraceStart + LineDirection * DamageRange;
		FHitResult HitResult;
		const bool bWeaponHit = World->LineTraceSingleByChannel(
			HitResult,
			TraceStart,
			TraceEnd,
			ECC_Visibility,
			QueryParams
		);

		const FVector DebugEnd = bWeaponHit ? HitResult.ImpactPoint : TraceEnd;
		const FColor DebugColor = bWeaponHit ? FColor::Green : FColor::Red;

		if (IsValid(WeaponEffectSystem)) {
			UNiagaraComponent* Tracer = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				World,
				WeaponEffectSystem,
				MuzzlePoint->GetComponentLocation(),
				MuzzlePoint->GetComponentRotation(),
				FVector(1.0, 1.0, 1.0f),
				true,
				false,
				ENCPoolMethod::AutoRelease,
				false
			);

			if (IsValid(Tracer)) {
				FVector VisualEnd = bWeaponHit ? HitResult.ImpactPoint : TraceEnd;
				Tracer->SetVariableVec3(FName(TEXT("User.TracerEnd")), VisualEnd);
				Tracer->Activate(true);
			}
		}
		// 下一条弹道照常推进，不依赖 Niagara 是否配置或成功生成。
		EachAngle += BulletDegrees;
		LineDirection = AimDirection.RotateAngleAxis(EachAngle, FVector::UpVector);

		if (bWeaponHit && HitResult.GetActor()) {
			UE_LOG(
				LogTemp,
				Display,
				TEXT("Hit the %s"),
				*GetNameSafe(HitResult.GetActor())
			);
			UGameplayStatics::ApplyPointDamage(
				HitResult.GetActor(),
				WeaponDamage,
				// UE 点伤害的命中方向使用本条实际射线方向。
				(TraceEnd - TraceStart).GetSafeNormal(),
				HitResult,
				PC,
				this,
				UDamageType::StaticClass()
			);
		}
	}
	
	if (IsValid(FireSound)) {
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, TraceStart);
	}
	return true;
}

void AZCWeaponGun::UpdateProperty(const FZCWeaponComputedStats& Value)
{
	Super::UpdateProperty(Value);
	WeaponDamage = Value.Damage;
	ShotInterval = FMath::Max(0.02f, 1.0 / Value.FireRate);
	WeaponCapacity = Value.MagazineSize;
	DamageRange = Value.Range;
	BulletDegrees = Value.SpreadDegrees;
	// 已开始的射击冷却继续保留；新武器的初值已在基类中设为 0。
	// 因此强化刷新不会额外获得一次立即开火机会。
	MuzzleFlashSystem = Value.MuzzleFlashSystem;
	WeaponEffectSystem = Value.WeaponEffectSystem;
	// 同步当前武器的开火声音；未配置的武器保留空引用。
	FireSound = Value.FireSound;
	TraceCount = Value.TraceCount;
	StartDegreeOffset = Value.StartDegreeOffset;
	bUseAmmo = Value.bUseAmmo;
}
