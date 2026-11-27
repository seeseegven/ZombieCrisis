// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCZombieSpawner.h"
#include "Components/BoxComponent.h"
#include "ZCZombieCharacter.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "ZCGameMode.h"
#include "Kismet\GameplayStatics.h"

namespace
{
void LogSpawnQueue(
	const AZCZombieSpawner* Spawner,
	const TCHAR* Stage,
	int32 RemainingTotal,
	const UClass* NextClass,
	const TMap<TSubclassOf<AZCZombieCharacter>, int32>& RemainingByClass)
{
	UE_LOG(LogTemp, Display, TEXT("[Spawner %s] %s | RemainingTotal=%d | NextSpawn=%s"),
		*GetNameSafe(Spawner), Stage, RemainingTotal, *GetNameSafe(NextClass));

	for (const auto& Pair : RemainingByClass) {
		UE_LOG(LogTemp, Display, TEXT("[Spawner %s] Class=%s | Remaining=%d"),
			*GetNameSafe(Spawner), *GetNameSafe(Pair.Key.Get()), Pair.Value);
	}
}
}

// Sets default values
AZCZombieSpawner::AZCZombieSpawner()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	SpawnPoint = CreateDefaultSubobject<USceneComponent>(
		TEXT("SpawnPoint")
	);
	SetRootComponent(SpawnPoint);
	ReleaseTrigger = CreateDefaultSubobject<UBoxComponent>(
		TEXT("ReleaseTrigger")
	);
	ReleaseTrigger->SetupAttachment(SpawnPoint);
	

	ReleaseTrigger->SetBoxExtent(
		FVector(60.f, 150.f, 160.f),
		false
	);

	ReleaseTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);//仅查询
	ReleaseTrigger->SetGenerateOverlapEvents(true);
	ReleaseTrigger->SetCanEverAffectNavigation(false);
}

void AZCZombieSpawner::StartSpawning(int32 ZombieCount, int32 BossCount)
{

	CurrentZombieClass.Reset();
	CurrentToBeSpawn.Reset();
	if (ZombieClass.IsEmpty()) return;

	if (ZombieCount > 0) {
		CurrentZombieClass.Add(ZombieClass[0]);
		CurrentToBeSpawn.Add(ZombieClass[0], ZombieCount);
	}
	if (BossCount > 0) {
		CurrentZombieClass.Add(ZombieClass[1]);
		CurrentToBeSpawn.Add(ZombieClass[1], BossCount);
	}
	if (CurrentZombieClass.IsEmpty()) return;

	StopSpawning();//能进行下一波生成才停止这波生成

	int32 Index = FMath::RandRange(0, CurrentZombieClass.Num() - 1);
	NextSpawnClass = CurrentZombieClass[Index];
	//为空没判断，导致下标越界。
	Count = FMath::Max(0, ZombieCount + BossCount);
	CurrentCount = Count;
	LogSpawnQueue(this, TEXT("Start"), Count, NextSpawnClass.Get(), CurrentToBeSpawn);
	if (Count > 0) {
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Total zombie: %d"),
			Count
		);
		SpawnZombie();
		
	}
}

void AZCZombieSpawner::StopSpawning()
{
	CurrentCount = Count = 0;

	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
	WaitingZombie = nullptr;
}

// Called when the game starts or when spawned
void AZCZombieSpawner::BeginPlay()
{
	Super::BeginPlay();

	AZCZombieCharacter* ZombieDefaults = ZombieClass.IsValidIndex(0)
		? ZombieClass[0].GetDefaultObject()
		: nullptr;
	if (IsValid(ZombieDefaults)) {
		UCapsuleComponent* CapsuleComp = ZombieDefaults->GetCapsuleComponent();
		if (IsValid(CapsuleComp)) {
			float CapsuleDiameter = CapsuleComp->GetUnscaledCapsuleRadius() * 2.f;

			ReleaseTrigger->SetRelativeLocation(FVector(CapsuleDiameter, 0.f, 0.f));
		}
	}
	else {
		ReleaseTrigger->SetRelativeLocation(FVector(100.f, 0.f, 0.f));
	}

	ReleaseTrigger->OnComponentBeginOverlap.AddUniqueDynamic(
		this,
		&AZCZombieSpawner::HandleReleaseTriggerOverlap
	);

}

void AZCZombieSpawner::SpawnZombie()
{
	if (CurrentCount <= 0 || IsValid(WaitingZombie)) return;

	UWorld* World = GetWorld();
	if (!IsValid(World) || !IsValid(SpawnPoint)) {
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Condition is not enough. Can't spawn.")
		);
		return;
	}

	FVector SpawnLocation = SpawnPoint->GetComponentLocation();
	FRotator SpawnRotation = SpawnPoint->GetComponentRotation();
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;

	float BornOffset = ReleaseTrigger->GetScaledBoxExtent().Y;
	SpawnLocation += SpawnPoint->GetRightVector() * FMath::FRandRange(-BornOffset, BornOffset);

	AZCZombieCharacter* SpawnedZombie = World->SpawnActor<AZCZombieCharacter>(
		NextSpawnClass.Get(),
		SpawnLocation,
		SpawnRotation,
		SpawnParameters
	);
	AZCGameMode* GameMode = Cast<AZCGameMode>(UGameplayStatics::GetGameMode(this));

	if (!IsValid(SpawnedZombie)) {
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Can't spawn")
		);
		FailedSpawnTimes++;
		if (FailedSpawnTimes == 5) {
			ReRandomZombieWhenFail();
			GetWorldTimerManager().SetTimer(
				SpawnTimerHandle,
				this,
				&AZCZombieSpawner::SpawnZombie,
				2.f,
				false
			);
			FailedSpawnTimes = 0;
			return;
		}
		GetWorldTimerManager().SetTimer(
			SpawnTimerHandle,
			this,
			&AZCZombieSpawner::SpawnZombie,
			0.2f,
			false
		);
		return;
	}

	FailedSpawnTimes = 0;
	WaitingZombie = SpawnedZombie;
	--CurrentCount;
	if (CurrentCount * 2 <= Count) {
		if (IsValid(GameMode)) {
			GameMode->SpawnBossOnSide();
		}
	}
	CurrentToBeSpawn[NextSpawnClass]--;
	if (CurrentToBeSpawn[NextSpawnClass] == 0) {
		CurrentZombieClass.Remove(NextSpawnClass);
	}
	if (!CurrentZombieClass.IsEmpty()) {
		int32 Index = FMath::RandRange(0, CurrentZombieClass.Num() - 1);
		NextSpawnClass = CurrentZombieClass[Index];
	}
	LogSpawnQueue(this, TEXT("AfterSpawn"), CurrentCount,
		CurrentZombieClass.IsEmpty() ? nullptr : NextSpawnClass.Get(), CurrentToBeSpawn);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("Spawned a zombie. Location: %f,%f,%f"),
		SpawnedZombie->GetActorLocation().X,
		SpawnedZombie->GetActorLocation().Y,
		SpawnedZombie->GetActorLocation().Z
	);
}

void AZCZombieSpawner::HandleReleaseTriggerOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, 
	UPrimitiveComponent* OtherComponent, 
	int32 OtherBodyIndex, bool bFromSweep, 
	const FHitResult& SweepResult)
{
	if (!IsValid(WaitingZombie)) return;

	if (OtherActor != WaitingZombie.Get()) return;

	if (OtherComponent != WaitingZombie->GetCapsuleComponent()) return;

	WaitingZombie = nullptr;
	if (CurrentCount > 0) {
		GetWorldTimerManager().SetTimer(
			SpawnTimerHandle,
			this,
			&AZCZombieSpawner::SpawnZombie,
			0.5f,
			false
		);
	}
}

void AZCZombieSpawner::ReRandomZombieWhenFail()
{
	if (!CurrentZombieClass.IsEmpty()) {
		int32 Index = FMath::RandRange(0, CurrentZombieClass.Num() - 1);
		NextSpawnClass = CurrentZombieClass[Index];
	}
}

void AZCZombieSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
	if (IsValid(ReleaseTrigger)) {
		ReleaseTrigger->OnComponentBeginOverlap.RemoveDynamic(
			this,
			&AZCZombieSpawner::HandleReleaseTriggerOverlap
		);
	}
	WaitingZombie = nullptr;
	Super::EndPlay(EndPlayReason);
}


