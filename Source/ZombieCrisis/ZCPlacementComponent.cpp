// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCPlacementComponent.h"
#include "Engine/TargetPoint.h"
#include "ZCGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "GameFramework/Character.h"
#include "ZCWeaponBombAndWall.h"
#include "ZCPlayerProgressionComponent.h"
#include "ZCWeaponTypes.h"
#include "ZCCharacterSpatialSubsystem.h"
#include "Components/CapsuleComponent.h"

// Sets default values for this component's properties
UZCPlacementComponent::UZCPlacementComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UZCPlacementComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}

bool UZCPlacementComponent::SpawnEntity(FName NameIn)
{
	UWorld* World = GetWorld();
	if (!IsValid(World)) return false;

	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	if (!IsValid(GameMode)) return false;

	UZCPlayerProgressionComponent* Progression
		= GameMode->FindComponentByClass<UZCPlayerProgressionComponent>();
	if (!IsValid(Progression)) return false;

	const FZCWeaponComputedStats* States = Progression->GetWeaponStates().Find(NameIn);
	if (!States || !States->WorldActorClass) return false;

	FTransform SpawnTransform{};
	SpawnTransform.SetLocation(
		FVector(
			GameMode->GetGridPosition(SpawnIndexX, SpawnIndexY)
		)
	);
	FActorSpawnParameters SpawnParams{};
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AZCWeaponBombAndWall* SpawnedActor = World->SpawnActor<AZCWeaponBombAndWall>(
		States->WorldActorClass,
		SpawnTransform,
		SpawnParams
	);
	//AZCWeaponBombAndWall* PlacedWeapon = Cast<AZCWeaponBombAndWall>(SpawnedActor);
	if (IsValid(SpawnedActor)) {
		UZCPlacementComponent* NewPlacement = SpawnedActor
			->FindComponentByClass<UZCPlacementComponent>();
		if (!IsValid(NewPlacement)) return false;
		NewPlacement->SpawnIndexX = SpawnIndexX;
		NewPlacement->SpawnIndexY = SpawnIndexY;
		GameMode->SetCanPlaceStatus(SpawnIndexX, SpawnIndexY);
		SpawnedActor->SetBasicProperty(*States);
		//先占用再初始化触发方式，确保不会销毁后设为false的问题
		if (NameIn == TEXT("Wall") || NameIn == TEXT("Barrel")) {
			HandleCollisionPositionSet();
		}

		// 只有实体成功生成并完成格子登记，才从落点播放放置声。
		if (IsValid(States->PlacementSound))
		{
			UGameplayStatics::PlaySoundAtLocation(this, States->PlacementSound, SpawnTransform.GetLocation());
		}
		if (UZCCharacterSpatialSubsystem* Spatial = World->GetSubsystem<UZCCharacterSpatialSubsystem>()) {
			Spatial->UpdateActorPosition(SpawnedActor);
		}
	}
	return true;
}

void UZCPlacementComponent::HandleCollisionPositionSet()
{
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	UCapsuleComponent* Capsule = IsValid(Player)
		? Player->GetCapsuleComponent()
		: nullptr;
	if (IsValid(Capsule)) {
		FVector Direction = Player->GetActorForwardVector().GetSafeNormal2D();
		if (!Direction.IsNearlyZero()) {
			// 接近零的方向分量视为零，避免浮点误差把正向让位误判为斜向。
			const double DirectionTolerance = 0.01;
			int32 NewX = Direction.X > DirectionTolerance
				? SpawnIndexX + 1
				: Direction.X < -DirectionTolerance ? SpawnIndexX - 1 : SpawnIndexX;
			int32 NewY = Direction.Y > DirectionTolerance
				? SpawnIndexY + 1
				: Direction.Y < -DirectionTolerance ? SpawnIndexY - 1 : SpawnIndexY;
			AZCGameMode* GameMode = Cast<AZCGameMode>(
				UGameplayStatics::GetGameMode(this)
			);
			if (IsValid(GameMode)) {
				if (GameMode->CheckCanPlace(NewX, NewY)) {
					float HalfGrid = GameMode->GetGridSize() * 0.5f;
					float Radius = Capsule->GetScaledCapsuleRadius();
					float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
					FVector TargetPosition = Player->GetActorLocation();
					if (NewX - SpawnIndexX != 0) {
						TargetPosition.X =
							(NewX - SpawnIndexX) * (HalfGrid + Radius)
							+ GameMode->GetGridPosition(SpawnIndexX, SpawnIndexY).X;
					}
					if (NewY - SpawnIndexY != 0){
						TargetPosition.Y =
							(NewY - SpawnIndexY) * (HalfGrid + Radius)
							+ GameMode->GetGridPosition(SpawnIndexX, SpawnIndexY).Y;
					}
					FCollisionQueryParams QueryParams;
					QueryParams.AddIgnoredActor(Player);
					bool bTargetBlocked = GetWorld()->OverlapBlockingTestByChannel(
						TargetPosition,
						Capsule->GetComponentQuat(),
						Capsule->GetCollisionObjectType(),
						FCollisionShape::MakeCapsule(
							Radius, HalfHeight),
						QueryParams
					);
					if (!bTargetBlocked) {
						Player->SetActorLocation(
							TargetPosition,
							false,
							nullptr,
							ETeleportType::TeleportPhysics
						);
					}
				}
			}
		}
	}
}

bool UZCPlacementComponent::ManagePlacement(FName NameIn)
{
	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	if (!IsValid(GameMode)) return false;

	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!IsValid(Player)) return false;

	PlacePosition = Player->GetActorLocation();
	if (!GameMode->CheckPosIsValid(PlacePosition.X, PlacePosition.Y)) {
		UE_LOG(
			LogTemp,
			Error,
			TEXT("X or Y out of range!")
		);
		return false;
	}
	int X, Y;
	X = GameMode->GetRowAndCol(PlacePosition.X, PlacePosition.Y).Key;
	Y = GameMode->GetRowAndCol(PlacePosition.X, PlacePosition.Y).Value;
	if (!GameMode->CheckCanPlace(X, Y)) {
		UE_LOG(
			LogTemp,
			Error,
			TEXT("This Pos already exists a cube")
		);
		return false;
	}
	SpawnIndexX = X;
	SpawnIndexY = Y;
	if (!SpawnEntity(NameIn)) return false;
	return true;
}

void UZCPlacementComponent::HandleWeaponElimination()
{
	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	if (!IsValid(GameMode)) return;
	if (!IsValid(GetOwner())) return;

	GameMode->SetCanPlaceStatus(SpawnIndexX, SpawnIndexY);
	if (UZCCharacterSpatialSubsystem* Spatial = GetWorld()->GetSubsystem<UZCCharacterSpatialSubsystem>()) {
		Spatial->RemoveActor(GetOwner());
	}
	GetOwner()->Destroy();
}


