// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCPlacementComponent.h"
#include "Engine/TargetPoint.h"
#include "ZCGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "ZCWeaponBombAndWall.h"
#include "ZCPlayerProgressionComponent.h"
#include "ZCWeaponTypes.h"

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

void UZCPlacementComponent::SpawnEntity(FName NameIn)
{
	UWorld* World = GetWorld();
	if (!IsValid(World)) return;

	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	if (!IsValid(GameMode)) return;

	UZCPlayerProgressionComponent* Progression
		= GameMode->FindComponentByClass<UZCPlayerProgressionComponent>();
	if (!IsValid(Progression)) return;

	const FZCWeaponComputedStats* States = Progression->GetWeaponStates().Find(FName(NameIn));
	if (!States || !States->WorldActorClass) return;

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
		if (!IsValid(NewPlacement)) return;
		NewPlacement->SpawnIndexX = SpawnIndexX;
		NewPlacement->SpawnIndexY = SpawnIndexY;
		GameMode->SetCanPlaceStatus(SpawnIndexX, SpawnIndexY);
		SpawnedActor->SetBasicProperty(*States);
		//先占用再初始化触发方式，确保不会销毁后设为false的问题
	}
}

void UZCPlacementComponent::ManagePlacement(FName NameIn)
{
	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	if (!IsValid(GameMode)) return;

	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!IsValid(Player)) return;

	PlacePosition = Player->GetActorLocation();
	if (!GameMode->CheckPosIsValid(PlacePosition.X, PlacePosition.Y)) {
		UE_LOG(
			LogTemp,
			Error,
			TEXT("X or Y out of range!")
		);
		return;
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
		return;
	}
	SpawnIndexX = X;
	SpawnIndexY = Y;
	SpawnEntity(NameIn);
}

void UZCPlacementComponent::HandleWeaponElimination()
{
	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	if (!IsValid(GameMode)) return;
	if (!IsValid(GetOwner())) return;

	GameMode->SetCanPlaceStatus(SpawnIndexX, SpawnIndexY);
	GetOwner()->Destroy();
}


