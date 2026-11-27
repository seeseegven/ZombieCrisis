// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCGameMode.h"
#include "ZCGameState.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "ZCZombieSpawner.h"
#include "ZCPlayerProgressionComponent.h"
#include "ZCPlayerCharacter.h"
#include "Blueprint/UserWidget.h"
#include "Components/VerticalBox.h"
#include "Components/Border.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"

AZCGameMode::AZCGameMode()
{
	GameStateClass = AZCGameState::StaticClass();
	PlayerProgression = CreateDefaultSubobject<UZCPlayerProgressionComponent>(
		FName("WeaponProgression")
	);
}

void AZCGameMode::HandleEnemyKilled(AActor* KilledEnemy, AController* KillerController)
{
	if (!IsValid(KilledEnemy)) return;

	AZCGameState* ZCGameState = Cast<AZCGameState>(GameState);

	if (!IsValid(ZCGameState)) {
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("转换失败，无法添加分数")
			);
		return;
	}
	ZCGameState->AddScore(ZombieKilledScore);
	CurrentAliveZombie--;
	if (CurrentAliveZombie <= 0) {
		if (IsValid(PlayerProgression)) {
			int32 CurrentLevel = PlayerProgression->GetPlayerLevel();
			PlayerProgression->ApplyNewLevelRewards();
			UE_LOG(
				LogTemp,
				Display,
				TEXT("Wave cleared. Player level: %d"),
				PlayerProgression->GetPlayerLevel()
			);
		}
		Wave++;
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Current wave ended.")
		);

		GetWorldTimerManager().SetTimer(
			WaveTimerHandle,
			this,
			&AZCGameMode::SpawningEachWave,
			5.0f,
			false
			);
	}
	UE_LOG(
		LogTemp,
		Display,
		TEXT("Enemy killed: %s | Killer: %s | Total score: %d"),
		*GetNameSafe(KilledEnemy),
		*GetNameSafe(KillerController),
		ZCGameState->GetCurrentScore()
	);
}

void AZCGameMode::HandlePlayerDied()
{
	AZCGameState* CurrentGameState = Cast<AZCGameState>(GameState);

	if (!IsValid(CurrentGameState)) {
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Error. Invalid GameState")
		);
		return;
	}

	BP_DisplayFinalScore(CurrentGameState->GetCurrentScore());
}

void AZCGameMode::StartPlay()
{
	Super::StartPlay();

	Wave = 1;
	checkf(
		IsValid(PlayerProgression),
		TEXT("Invalid Component!")
	);

	MainZombieSpawners.Reset();
	SideZombieSpawners.Reset();

	checkf(
		IsValid(GameNoticeClass),
		TEXT("Invalid Class!")
	);
	GameNotice = CreateWidget<UUserWidget>(
		GetWorld(),
		GameNoticeClass
	);

	if (IsValid(GameNotice)) {
		GameNotice->AddToViewport();
	}

	BattleSound = 1.f;
	CurrentAmmoCrate = CurrentHealCrate = 0;

	// 初始手枪不消耗两张表的奖励行；后续武器由分数表解锁。
	UnlockWeapon();
	PlayerProgression->ApplyNewLevelRewards();

	MinX = -3429.f;
	MinY = -2170.f;
	MaxX = 3429.f;
	MaxY = 1785.f;
	Length = 200.f;

	TArray<AActor*> SpawnersInMap;

	UGameplayStatics::GetAllActorsOfClass(
		this,
		AZCZombieSpawner::StaticClass(),
		SpawnersInMap
	);
	
	for (AActor* Spawner : SpawnersInMap) {
		AZCZombieSpawner* CheckedSpawner = Cast<AZCZombieSpawner>(Spawner);
		if (IsValid(CheckedSpawner)&&CheckedSpawner->ActorHasTag(FName(TEXT("SpawnMain")))) {
			MainZombieSpawners.Add(CheckedSpawner);
		}
		else if (IsValid(CheckedSpawner) && CheckedSpawner->ActorHasTag(FName(TEXT("SpawnSide")))) {
			SideZombieSpawners.Add(CheckedSpawner);
		}
	}

	SpawningEachWave();

	InitializePlaceArray();
	
}

void AZCGameMode::HandleRestartLevel()
{
	FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);

	if (LevelName.IsEmpty()) {
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Current Level is empty.")
		);
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PC)) {
		UE_LOG(
			LogTemp,
			Error,
			TEXT("Player is not valid.")
		);
		return;
	}

	UGameplayStatics::SetGamePaused(this, false);
	UWidgetBlueprintLibrary::SetInputMode_GameOnly(PC, true);
	UWidgetLayoutLibrary::RemoveAllWidgets(this);

	UGameplayStatics::OpenLevel(this, FName(LevelName), true);
}

bool AZCGameMode::HandlePickUpHealthCrate()
{
	NoticeItem = CreateWidget<UUserWidget>(
		GetWorld(),
		NoticeItemClass
	);
	if (!IsValid(NoticeItem)) return false;

	AZCPlayerCharacter* Player = Cast<AZCPlayerCharacter>(
		UGameplayStatics::GetPlayerCharacter(this, 0)
	);
	if (!IsValid(Player)) return false;

	if (!Player->ApplyHealthCrate()) return false;
	BP_SetSupplyHint(
		NSLOCTEXT("Zombie Crisis", "HealthSupply", "生命补给"),
		NSLOCTEXT("Zombie Crisis", "Player", "玩家"),
		NSLOCTEXT("Zombie Crisis", "Picked Up Health Crate", "已拾取医疗箱")
	);
	return true;
}

bool AZCGameMode::HandlePickUpAmmoCrate()
{
	NoticeItem = CreateWidget<UUserWidget>(
		GetWorld(),
		NoticeItemClass
	);
	if (!IsValid(NoticeItem)) return false;

	AZCPlayerCharacter* Player = Cast<AZCPlayerCharacter>(
		UGameplayStatics::GetPlayerCharacter(this, 0)
	);
	if (!IsValid(Player)) return false;
	
	auto ApplyResult = Player->ApplyAmmoCrate();
	if (!ApplyResult.Key) return false;
	
	BP_SetSupplyHint(
		NSLOCTEXT("Zombie Crisis", "Ammo Supply", "弹药补给"),
		PlayerProgression->GetWeaponDisplayName(ApplyResult.Value),
		NSLOCTEXT("Zombie Crisis", "Picked Up Ammo Crate", "已拾取弹药箱")
	);
	return true;
}

void AZCGameMode::HandleReturnMainMenu()
{
	UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(
		UGameplayStatics::GetPlayerController(this, 0),
		nullptr,
		EMouseLockMode::DoNotLock,
		true
	);
	UGameplayStatics::OpenLevel(
		this,
		"/Game/ZombieCrisis/Maps/L_ZC_MainMenu"
	);
}

void AZCGameMode::SetCanPlaceSupplyStates(FVector Position)
{
	TPair<int32, int32> Index = GetRowAndCol(Position.X, Position.Y);
	CanPlaceSupply[Index.Key][Index.Value] = true;
}

void AZCGameMode::SetBattleSound(float Value)
{
	BattleSound = Value;
}

const float AZCGameMode::GetBattleSound() const
{
	return BattleSound;
}

bool AZCGameMode::UnlockWeapon()
{
	AZCPlayerCharacter* Player = Cast<AZCPlayerCharacter>(
		UGameplayStatics::GetPlayerCharacter(this, 0)
	);
	if (IsValid(Player)) {
		if (UnlockIndex < Weapons.Num()) {
			if (!IsValid(PlayerProgression)) return false;
			const FZCWeaponComputedStats* Computed = PlayerProgression->GetWeaponStates().Find(Weapons[UnlockIndex]);
			// 表中没有该武器或缺少逻辑/外观类时，不消耗本次解锁奖励。
			if (!Computed || !Computed->WeaponClass || !Computed->VisualClass) return false;
			Player->AddNewWeapon(Weapons[UnlockIndex]);
			CurrentWeapon = Weapons[UnlockIndex];
			UnlockIndex++;
			return true;
		}
	}
	return false;
}

// 与补给请求同步触发；组件自己决定成功推进或保留当前行。
void AZCGameMode::ApplyScoreReward()
{
	if (IsValid(PlayerProgression)) PlayerProgression->ApplyNewScoreRewards();
}

void AZCGameMode::ApplyHintUI(EZCPlayerUpgradeType Type, const FName& WeaponName)
{
	if (Type == EZCPlayerUpgradeType::None || !IsValid(NoticeItemClass)) return;

	FText HintType = NSLOCTEXT("Zombie Crisis", "WeaponUpgradeHint", "武器强化");
	FText Target;
	FText Result;
	FName TargetWeapon = WeaponName;

	// Type 选出提示标题和结果；武器强化沿用组件本次实际选中的武器。
	switch (Type)
	{
	case EZCPlayerUpgradeType::Unlock:
		HintType = NSLOCTEXT("Zombie Crisis", "WeaponUnlockHint", "武器解锁");
		TargetWeapon = CurrentWeapon;
		Result = NSLOCTEXT("Zombie Crisis", "UnlockNewWeapon", "解锁新武器");
		break;
	case EZCPlayerUpgradeType::MaxHealthUp:
		HintType = NSLOCTEXT("Zombie Crisis", "PlayerUpgradeHint", "玩家强化");
		Target = NSLOCTEXT("Zombie Crisis", "ProgressionPlayerTarget", "玩家");
		Result = NSLOCTEXT("Zombie Crisis", "MaxHealthUp", "生命上限提升");
		break;
	case EZCPlayerUpgradeType::DamageMultiplier:
		Result = NSLOCTEXT("Zombie Crisis", "DamageUpgrade", "伤害提升");
		break;
	case EZCPlayerUpgradeType::FireRateMultiplier:
		Result = NSLOCTEXT("Zombie Crisis", "FireRateUpgrade", "射速提升");
		break;
	case EZCPlayerUpgradeType::AmmoMultiplier:
		Result = NSLOCTEXT("Zombie Crisis", "AmmoCapacityUpgrade", "弹容量提升");
		break;
	case EZCPlayerUpgradeType::RangeMultiplier:
		Result = NSLOCTEXT("Zombie Crisis", "RangeUpgrade", "射程提升");
		break;
	case EZCPlayerUpgradeType::SpreadMultiplier:
		Result = NSLOCTEXT("Zombie Crisis", "SpreadUpgrade", "散射范围调整");
		break;
	case EZCPlayerUpgradeType::TraceCountAdd:
		// 本轮不改翻译资产，按当前语言提供新增提示的中英文文字。
		Result = FText::FromString(FInternationalization::Get().GetCurrentCulture()->GetTwoLetterISOLanguageName() == TEXT("zh")
			? TEXT("弹道数量增加") : TEXT("More pellets"));
		break;
	case EZCPlayerUpgradeType::ExplosionRadiusMultiplier:
		Result = NSLOCTEXT("Zombie Crisis", "ExplosionRadiusUpgrade", "爆炸半径提升");
		break;
	default:
		return;
	}

	if (Target.IsEmpty())
	{
		if (TargetWeapon.IsNone()) return;

		// 优先显示武器表中的显示名；没有配置显示名时使用武器行名。
		Target = FText::FromName(TargetWeapon);
		if (IsValid(PlayerProgression))
		{
			const FZCWeaponComputedStats* Computed = PlayerProgression->GetWeaponStates().Find(TargetWeapon);
			if (Computed && !Computed->DisplayName.IsEmpty())
			{
				Target = Computed->DisplayName;
			}
		}
	}

	NoticeItem = CreateWidget<UUserWidget>(
		GetWorld(),
		NoticeItemClass
	);
	if (!IsValid(NoticeItem)) return;

	// 先保存新实例，再调用蓝图事件。蓝图用 NoticeItem 设置这一条提示的三个文本。
	BP_SetSupplyHint(HintType, Target, Result);
}

/**
 * 为组件选择本次强化的武器，仍由 GameMode 保存各类强化的独立进度。
 * Type：奖励表中的升级类型，用来选择索引和判断哪些属性适用。
 * 返回武器定义行名；没有适用武器时返回 NAME_None，且不推进索引。
 * 两张表的进度可能不同；仅在 UnlockIndex 之前的已解锁范围选择目标。
 */
FName AZCGameMode::GetNextUpgradeWeapon(EZCPlayerUpgradeType Type)
{
	if (Weapons.IsEmpty() || !IsValid(PlayerProgression)) return NAME_None;

	int32* UpgradeIndex = nullptr;
	switch (Type)
	{
	case EZCPlayerUpgradeType::DamageMultiplier: UpgradeIndex = &DamageMuliplierIndex; break;
	case EZCPlayerUpgradeType::FireRateMultiplier: UpgradeIndex = &FireRateIndex; break;
	case EZCPlayerUpgradeType::AmmoMultiplier: UpgradeIndex = &AmmoCapacityIndex; break;
	case EZCPlayerUpgradeType::RangeMultiplier: UpgradeIndex = &DamageRangeIndex; break;
	case EZCPlayerUpgradeType::SpreadMultiplier: UpgradeIndex = &SpreadMultiplierIndex; break;
	case EZCPlayerUpgradeType::ExplosionRadiusMultiplier: UpgradeIndex = &ExplosionRadiusIndex; break;
	case EZCPlayerUpgradeType::TraceCountAdd: UpgradeIndex = &TraceCountIndex; break;
	default: return NAME_None;
	}

	const auto& ComputedWeapons = PlayerProgression->GetWeaponStates();
	// 最多查看总数组一遍；例如当前没有爆炸物时，不会无限查找爆炸范围强化目标。
	for (int32 Offset = 0; Offset < Weapons.Num(); ++Offset)
	{
		const int32 CandidateIndex = (*UpgradeIndex + Offset) % Weapons.Num();
		// 解锁按 Weapons 顺序进行，UnlockIndex 之前才是已解锁范围。
		if (CandidateIndex >= UnlockIndex) continue;
		const FName WeaponName = Weapons[CandidateIndex];
		const FZCWeaponComputedStats* Computed = ComputedWeapons.Find(WeaponName);
		if (!Computed) continue;

		bool bApplicable = false;
		switch (Type)
		{
		case EZCPlayerUpgradeType::DamageMultiplier:
			bApplicable = Computed->WeaponType != EZCWeaponType::Wall;
			break;
		case EZCPlayerUpgradeType::FireRateMultiplier:
			// 枪械、投掷和放置都可以使用 FireRate 作为使用频率。
			bApplicable = true;
			break;
		case EZCPlayerUpgradeType::AmmoMultiplier:
			bApplicable = Computed->bUseAmmo;
			break;
		case EZCPlayerUpgradeType::RangeMultiplier:
			bApplicable = Computed->WeaponType == EZCWeaponType::Gun;
			break;
		case EZCPlayerUpgradeType::TraceCountAdd:
		case EZCPlayerUpgradeType::SpreadMultiplier:
			bApplicable = Computed->WeaponType == EZCWeaponType::Gun && Computed->TraceCount >= 2;
			break;
		case EZCPlayerUpgradeType::ExplosionRadiusMultiplier:
			bApplicable = Computed->WeaponType == EZCWeaponType::Explosive;
			break;
		default: break;
		}
		if (!bApplicable) continue;

		// 返回末项后，下次从 0 开始；每种奖励只推进自己的索引。
		*UpgradeIndex = (CandidateIndex + 1) % Weapons.Num();
		return WeaponName;
	}
	return NAME_None;
}

/**
 * 将组件的属性变更通知转交给当前玩家，组件不直接访问玩家 Actor。
 * WeaponName：本次修改的武器行名；bRefillAmmo：true 补到新配置数量，false 保留剩余弹药。
 * 返回值：无；玩家自行重新读取 Computed 并决定是否刷新当前装备。
 */
void AZCGameMode::NotifyWeaponPropertiesChanged(const FName& WeaponName, bool bRefillAmmo)
{
	AZCPlayerCharacter* Player = Cast<AZCPlayerCharacter>(
		UGameplayStatics::GetPlayerCharacter(this, 0));
	if (IsValid(Player)) Player->RefreshWeaponProperties(WeaponName, bRefillAmmo);
}

/**
 * 应用玩家生命奖励：NewMaxHealth 来自本级 Reward.Value，表示新的生命上限。
 * 返回 true 表示已找到玩家并交给它应用；没有玩家则返回 false，保留奖励行。
 */
bool AZCGameMode::UpgradePlayerMaxHealth(float NewMaxHealth)
{
	AZCPlayerCharacter* Player = Cast<AZCPlayerCharacter>(
		UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!IsValid(Player)) return false;
	Player->ApplyMaxHealthUpgrade(NewMaxHealth);
	return true;
}

const TObjectPtr<UZCPlayerProgressionComponent>& AZCGameMode::GetPlayerProgressionComponent() const
{
	return PlayerProgression;
}

TPair<int32, int32> AZCGameMode::GetRowAndCol(float X, float Y)
{
	int IndexX, IndexY;

	if (X == MaxX) IndexX = (int32)((MaxX - MinX) / Length);
	else IndexX = (int32)((X - MinX) / Length + 0.5);
	if (Y == MaxY)IndexY = (int32)((MaxY - MinY) / Length);
	else IndexY = (int32)((Y - MinY) / Length + 0.5);
	return TPair<int32, int32>(IndexX, IndexY);
}

bool AZCGameMode::CheckCanPlace(int32 X, int32 Y)
{
	if (!CanPlaceWeapon.IsValidIndex(X) || !CanPlaceWeapon[X].IsValidIndex(Y)) return false;
	return CanPlaceWeapon[X][Y];
}

bool AZCGameMode::CheckPosIsValid(float PosX, float PosY)
{
	if (PosX<MinX || PosX>MaxX || PosY<MinY || PosY>MaxY) return false;
	return true;
}

FIntRect AZCGameMode::GetSupplySpawnRect() const
{
	if (CanPlaceSupply.IsEmpty() || CanPlaceSupply[0].IsEmpty()) return FIntRect(0, 0, 0, 0);

	// 下限向上取整，上限向下取整，确保格子中心在补给区内。
	FVector SupplyMin(-2429.f, -1370.f, 0.f);
	FVector SupplyMax(2429.f, 1430.f, 0.f);
	// 地图可用无碰撞的范围 Actor 单独限制补给，武器仍按原有格子规则放置。
	TArray<AActor*> SupplyAreas;
	UGameplayStatics::GetAllActorsWithTag(this, FName(TEXT("ZC_SupplyArea")), SupplyAreas);
	if (!SupplyAreas.IsEmpty() && IsValid(SupplyAreas[0])) {
		FVector Center;
		FVector Extent;
		SupplyAreas[0]->GetActorBounds(false, Center, Extent);
		SupplyMin = Center - Extent;
		SupplyMax = Center + Extent;
	}
	const int32 FirstX = FMath::Max(0, FMath::CeilToInt32((SupplyMin.X - MinX) / Length));
	const int32 FirstY = FMath::Max(0, FMath::CeilToInt32((SupplyMin.Y - MinY) / Length));
	// FIntRect 的 Max 用作不包含的上界，所以最后一个可用下标加 1。
	const int32 EndX = FMath::Min(CanPlaceSupply.Num(), FMath::FloorToInt32((SupplyMax.X - MinX) / Length) + 1);
	const int32 EndY = FMath::Min(CanPlaceSupply[0].Num(), FMath::FloorToInt32((SupplyMax.Y - MinY) / Length) + 1);
	return FIntRect(FirstX, FirstY, EndX, EndY);
}

void AZCGameMode::SpawnSupplyCrate()
{
	const FIntRect Range = GetSupplySpawnRect();
	if (Range.Width() <= 0 || Range.Height() <= 0) return;

	// 随机尝试最多五次，生成成功后立即结束，避免同一次触发生成两箱。
	for (int32 Attempt = 0; Attempt < 5; ++Attempt) {
		if (RandomSpawn(Range)) return;
	}

	// 五次随机选格都失败后，在同一补给区内逐格寻找可生成位置。
	SpecifiedSpawn(Range);
}

bool AZCGameMode::RandomSpawn(const FIntRect& Range)
{
	if (CrateCandidate.IsEmpty()) return false;

	int32 Index = CurrentAmmoCrate > 3 * CurrentHealCrate
		? FMath::RandRange(0, CrateCandidate.Num() - 1)
		: 0;
	TPair<int32, int32> SpawnIndex(
		FMath::RandRange(Range.Min.X, Range.Max.X - 1),
		FMath::RandRange(Range.Min.Y, Range.Max.Y - 1)
	);
	if (!CanPlaceSupply[SpawnIndex.Key][SpawnIndex.Value]) return false;

	FTransform SpawnTransform{};
	SpawnTransform.SetLocation(
		FVector(
			GetGridPosition(SpawnIndex.Key, SpawnIndex.Value)
		)
	);
	FActorSpawnParameters SpawnParams{};
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;

	AActor* Crate = GetWorld()->SpawnActor<AActor>(
		CrateCandidate[Index],
		SpawnTransform,
		SpawnParams
	);
	if (!IsValid(Crate)) return false;

	if (Index == 1) CurrentHealCrate++;
	else if (Index == 0) CurrentAmmoCrate++;

	CanPlaceSupply[SpawnIndex.Key][SpawnIndex.Value] = false;
	return true;
}

void AZCGameMode::SetCanPlaceStatus(int32 X, int32 Y)
{
	CanPlaceWeapon[X][Y] = !CanPlaceWeapon[X][Y];
}

FVector AZCGameMode::GetGridPosition(int32 X, int32 Y)
{
	return FVector(
		MinX + X*Length,
		MinY+Y*Length,
		0
	);
}

void AZCGameMode::SpawnBossOnSide()
{
	if (bHasSpawnedSideBoss) return;
	if (SideZombieSpawners.IsEmpty()) return;

	bHasSpawnedSideBoss = true;
	int32 ExtraBoss = (Wave + 2) / 2;
	int32 SpawnerNum = SideZombieSpawners.Num();
	CurrentAliveZombie += ExtraBoss;
	int32 BaseAmount = ExtraBoss / SpawnerNum;
	int32 RemainAmount = ExtraBoss % SpawnerNum;
	for (int32 i = 0; i < SpawnerNum; i++) {
		int32 AllocatedAmount = BaseAmount + (i < RemainAmount ? 1 : 0);
		SideZombieSpawners[i]->StartSpawning(0, AllocatedAmount);
	}
}


void AZCGameMode::SpecifiedSpawn(const FIntRect& Range)
{
	if (CrateCandidate.IsEmpty()) return;

	for (int32 i = Range.Min.X; i < Range.Max.X; i++) {
		for (int32 j = Range.Min.Y; j < Range.Max.Y; j++) {
			if (CanPlaceSupply[i][j]) {
				int32 Index = CurrentAmmoCrate > 3 * CurrentHealCrate
					? FMath::RandRange(0, CrateCandidate.Num() - 1)
					: 0;
				FTransform SpawnTransform{};
				SpawnTransform.SetLocation(FVector(GetGridPosition(i, j)));
				AActor* Crate = GetWorld()->SpawnActor<AActor>(
					CrateCandidate[Index],
					SpawnTransform
				);
				if (IsValid(Crate)) {
					if (Index == 1) CurrentHealCrate++;
					else if (Index == 0) CurrentAmmoCrate++;

					CanPlaceSupply[i][j] = false;
					return;
				}
			}
		}
	}
}

void AZCGameMode::InitializePlaceArray()
{
	const int32 RowCount = static_cast<int32>((MaxX - MinX) / Length + 1);
	const int32 ColCount = static_cast<int32>((MaxY - MinY) / Length + 1);
	CanPlaceWeapon.SetNum(RowCount);
	CanPlaceSupply.SetNum(RowCount);
	for (TArray<bool>& Row : CanPlaceWeapon) {
		Row.Init(true, ColCount);
	}
	for (TArray<bool>& Row : CanPlaceSupply) {
		Row.Init(true, ColCount);
	}

	UWorld* World = GetWorld();
	if (!IsValid(World)) return;

	FVector HalfExtent(8.f, 8.f, 90.f);
	//FVector HalfExtent(100.f, 100.f, 90.f);
	FCollisionShape CheckBox = FCollisionShape::MakeBox(HalfExtent);

	for (int32 X = 0; X < RowCount; X++) {
		for (int32 Y = 0; Y < ColCount; Y++) {
			FVector CheckCenter = GetGridPosition(X, Y);
			CheckCenter.Z += HalfExtent.Z;

			bool bBlocked = World->OverlapBlockingTestByChannel(
				CheckCenter,
				FQuat::Identity,
				ECC_GameTraceChannel3,
				CheckBox
			);

			CanPlaceWeapon[X][Y] = !bBlocked;
			CanPlaceSupply[X][Y] = !bBlocked;
			/*
			DrawDebugBox(
				World,
				CheckCenter,
				FVector(Length * 0.5f, Length * 0.5f, 90.f),
				bBlocked ? FColor::Red : FColor::Green,
				false,
				20.f,
				0,
				2.0f
			);
			*/
		}
	}
}

TPair<int32, int32> AZCGameMode::ManageSpawningCount()
{
	int32 ZombieCount = 8 + (Wave - 1) + (int32)(4 * (FMath::Sqrt(Wave * 1.f) - 1));
	int32 BossCount = Wave <= 2 ? 0 : (2 + (int32)(1.5 * FMath::Sqrt(Wave - 3.f)));
	return TPair<int32, int32>{ZombieCount, BossCount};
}

void AZCGameMode::SpawningEachWave()
{
	bHasSpawnedSideBoss = false;
	for (AZCZombieSpawner* Spawner : MainZombieSpawners) {
		TPair<int32, int32> TotalCount = ManageSpawningCount();
		CurrentAliveZombie += TotalCount.Key + TotalCount.Value;
		//CurrentAliveZombie += 3;
		Spawner->StartSpawning(TotalCount.Key, TotalCount.Value);
		//测试用具体数值，后续用函数算ManageSpawningCount()
		UE_LOG(
			LogTemp,
			Display,
			TEXT("Start Wave Wave")
		);
	}
	BP_DisplayCurrentWave(Wave);
}


