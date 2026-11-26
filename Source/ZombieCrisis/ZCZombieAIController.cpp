// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCZombieAIController.h"
#include "ZCZombieCharacter.h"
#include "ZCPlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"
#include "ZCManageKnockback.h"
#include "NavigationSystem.h"

void AZCZombieAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	AZCZombieCharacter* Zombie = Cast<AZCZombieCharacter>(InPawn);
	if (!IsValid(Zombie)) {
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Non-Zombie pawn.")
		);
		return;
	}

	ZeroMoveTimes = 0;
	LastPosition = Zombie->GetActorLocation();

	UE_LOG(
		LogTemp,
		Display,
		TEXT("%s is controlling %s"),
		*GetNameSafe(this),
		*GetNameSafe(Zombie)
	);

	GetWorld()->GetTimerManager().SetTimer(
		ChaseTimerHandle,
		this,
		&AZCZombieAIController::UpdateChase,
		0.25f,
		true
	);
}

void AZCZombieAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ChaseTimerHandle);
	Super::OnUnPossess();
}

void AZCZombieAIController::UpdateChase()
{
	if (!IsValid(GetPawn())) return;

	AZCPlayerCharacter* Player = Cast<AZCPlayerCharacter>(
		UGameplayStatics::GetPlayerCharacter(this, 0)
	);
	if (!IsValid(Player)) return;
	AZCZombieCharacter* Zombie = Cast<AZCZombieCharacter>(GetPawn());
	if (IsValid(Zombie) && Zombie->IsAttacking()) return;

	if (GetMoveStatus() == EPathFollowingStatus::Moving) {
		UpdateZeroMoveStatus();
		if (ZeroMoveTimes == 4) {
			//寻找替换路线
			if (IsValid(Zombie)) {
				Zombie->SetPacing(true);
				return;
			}
		}
	}

	if (GetMoveStatus() != EPathFollowingStatus::Idle) return;

	UZCManageKnockback* Knockback = GetPawn()->FindComponentByClass<UZCManageKnockback>();

	if (IsValid(Knockback) && Knockback->GetKnockbackStatus()) return;
	//取得当前关卡的ue导航系统
	UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!IsValid(NavSystem)) return;
	
	FVector FeetLocation = GetPawn()->GetNavAgentLocation();//将实施脚下位置
	FNavLocation ProjectedStart;//找到的导航点存这里
	FVector SearchExtent(10.f, 10.f, 40.f);
	bool bHasNearbyNavPoint = NavSystem->ProjectPointToNavigation(
		FeetLocation,
		ProjectedStart,
		SearchExtent,
		&GetPawn()->GetNavAgentPropertiesRef()
	);
	if (!bHasNearbyNavPoint) {
		//僵尸附近没路，徘徊
		if (IsValid(Zombie)) {
			Zombie->SetPacing(true);
			return;
		}
	}

	EPathFollowingRequestResult::Type Result = MoveToActor(
		Player,
		5.f,
		true,
		true,
		false,
		nullptr,
		false
	);

	if (Result == EPathFollowingRequestResult::RequestSuccessful) {
		UE_LOG(
			LogTemp,
			Display,
			TEXT("%s started chasing %s"),
			*GetNameSafe(GetPawn()),
			*GetNameSafe(Player)
		);
	}
}

void AZCZombieAIController::UpdateZeroMoveStatus()
{
	AZCZombieCharacter* Zombie = Cast<AZCZombieCharacter>(GetPawn());
	FVector CurrentPosition = Zombie->GetActorLocation();
	if (FVector::DistSquared2D(LastPosition, CurrentPosition)
		< FMath::Square(DistanceThreshold)) {
		ZeroMoveTimes++;
	}
	else {
		ZeroMoveTimes = 0;
		Zombie->SetPacing(false);
	}
	LastPosition = CurrentPosition;
}
