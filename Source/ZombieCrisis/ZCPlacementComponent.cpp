// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCPlacementComponent.h"
#include "Engine/TargetPoint.h"
#include "ZCGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"

// Sets default values for this component's properties
UZC_PlacementComponent::UZC_PlacementComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UZC_PlacementComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}

void UZC_PlacementComponent::SpawnEntity()
{
	if (!IsValid(PlaceClass)) return;

	UWorld* World = GetWorld();
	if (!IsValid(World)) return;

	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	if (!IsValid(GameMode)) return;

	FTransform SpawnTransform{};
	SpawnTransform.SetLocation(
		FVector(
			GameMode->GetGridPosition(SpawnIndexX, SpawnIndexY)
		)
	);
	AActor* SpawnedActor = World->SpawnActor<AActor>(
		PlaceClass,
		SpawnTransform
	);
	if (IsValid(SpawnedActor)) {
		GameMode->SetCanPlaceStatus(SpawnIndexX, SpawnIndexY);
	}
}

void UZC_PlacementComponent::ManagePlacement()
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
	SpawnEntity();
}


