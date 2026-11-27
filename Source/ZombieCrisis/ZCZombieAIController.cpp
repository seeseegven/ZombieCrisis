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
	NextFallbackSearchTime = 0.0;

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

	// 正常追踪已开始或已经够近时，不改走备用点。
	if (Result != EPathFollowingRequestResult::Failed) return;
	//只有没找到路径才去备用点
	const FVector PlayerFeetLocation = Player->GetNavAgentLocation();
	if (FVector::DistSquared2D(FeetLocation, PlayerFeetLocation)
		<= FMath::Square(FallbackStopDistance)) {
		// 直追失败但已经够近：原地徘徊，无需再搜索备用点。
		if (IsValid(Zombie)) {
			Zombie->SetPacing(true);
		}
		return;
	}

	// 只有备用点搜索限频，下一轮仍优先尝试直接追踪。
	const double NowTime = GetWorld()->GetTimeSeconds();
	if (NowTime < NextFallbackSearchTime) return;
	NextFallbackSearchTime = NowTime + 1.0;

	FNavLocation FallbackLocation;
	FVector TowardZombie = (FeetLocation - PlayerFeetLocation).GetSafeNormal2D();//僵尸和玩家的连线
	FVector SideDirection(-TowardZombie.Y, TowardZombie.X, 0.f);
	FVector CenterSample = PlayerFeetLocation + TowardZombie * 200.f;
	const FVector SamplePoints[] = {
	CenterSample,                         // 正对僵尸的一侧
	CenterSample + SideDirection * 120.0,  // 连线旁边的一侧
	CenterSample - SideDirection * 120.0   // 连线旁边的另一侧
	};
	const FVector FallbackSearchExtent(80.f, 80.f, 80.f);

	EPathFollowingRequestResult::Type FallbackResult;
	for (auto Point : SamplePoints) {
		if (!NavSystem->ProjectPointToNavigation(
			Point,
			FallbackLocation,
			FallbackSearchExtent,
			&GetPawn()->GetNavAgentPropertiesRef())){
			continue;
		}
		if ((FallbackResult = MoveToLocation(
			FallbackLocation.Location,
			5.f,
			true,    // 到达容差计入僵尸半径
			true,    // 使用导航寻路
			false,   // 目标已投影
			false,   // 沿用原追踪设置，不启用侧移
			nullptr, // 使用 Controller 默认导航过滤器
			false    // 不接受部分路径
		)) == EPathFollowingRequestResult::RequestSuccessful) {
			return;
		}
	}
	if (IsValid(Zombie)) {
		Zombie->SetPacing(true);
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
