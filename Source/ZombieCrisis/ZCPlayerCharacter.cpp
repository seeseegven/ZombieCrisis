// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCPlayerCharacter.h"

#include "ZCDeathAnimationComponent.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"//中间管理者，硬件和character之间的桥梁
#include "InputActionValue.h"//传入的输入值
#include "DrawDebugHelpers.h"//画调试射线
#include "Engine/World.h"//获取游戏时间和执行射线检测
#include "GameFramework/DamageType.h"//ue基础伤害类型
#include "Kismet/GameplayStatics.h"//applyPointDamage
#include "Sound/SoundBase.h"
#include "Logging/LogMacros.h"
#include "ZCWeaponTypes.h"
#include "Engine/DataTable.h"
#include "ZCWeaponBasic.h"
#include "TimerManager.h"
#include "ZCManageKnockback.h"
#include "ZCGameMode.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"
#include "ZCPlayerProgressionComponent.h"
#include "ZCCharacterSpatialSubsystem.h"
#include "ZCGroundDecal.h"

// Sets default values
AZCPlayerCharacter::AZCPlayerCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	//上面的可以不写，不影响，下面的要写，会影响绕z轴的旋转
	//意思是是否使用controller的旋转影响角色的旋转
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	GetCharacterMovement()->MaxWalkSpeed = 300.0f;
	DeathAnimationComponent = CreateDefaultSubobject<UZCDeathAnimationComponent>(
		TEXT("DeathAnimationComponent")
	);//创建死亡组件
	MaxHealth = 100.f;
	CurrentHealth = MaxHealth;
}


void AZCPlayerCharacter::AddNewWeapon(const FName& NewWeapon)
{
	Weapons.Add(NewWeapon);
	ApplyNewWeapon();
}

/**
 * 收到 GameMode 通知后，从成长组件重新读取该武器的最终配置。
 * WeaponName：本次强化的武器行名；bRefillAmmo：true 补到新数量，false 不改变剩余子弹。
 * 返回值：无。非当前武器只更新库存，等装备时再读取属性；当前武器直接刷新已有实例。
 */
void AZCPlayerCharacter::RefreshWeaponProperties(const FName& WeaponName, bool bRefillAmmo)
{
	AZCGameMode* GameMode = Cast<AZCGameMode>(UGameplayStatics::GetGameMode(this));
	if (!IsValid(GameMode)) return;
	const UZCPlayerProgressionComponent* Progression = GameMode->GetPlayerProgressionComponent();
	if (!IsValid(Progression)) return;
	const FZCWeaponComputedStats* Computed = Progression->GetWeaponStates().Find(WeaponName);
	if (!Computed) return;

	if (bRefillAmmo && Computed->bUseAmmo)
	{
		// 已装备过的武器覆盖为新配置数量；尚未装备的武器仍在首次装备时建立记录。
		if (TPair<bool, int32>* Ammo = WeaponCurrentAmmo.Find(WeaponName))
		{
			Ammo->Value = Computed->MagazineSize;
		}
	}

	if (!Weapons.IsValidIndex(CurrentWeaponIndex) || Weapons[CurrentWeaponIndex] != WeaponName) return;
	ChangeWeaponProperty(*Computed);
	if (const TPair<bool, int32>* Ammo = WeaponCurrentAmmo.Find(WeaponName))
	{
		// 在库存更新后广播，保证当前武器的弹药界面显示最新值。
		OnWeaponChanged.Broadcast(Progression->GetWeaponDisplayName(WeaponName), Ammo->Key, Ammo->Value);
	}
}

/**
 * 应用 GameMode 转交的生命奖励。
 * NewMaxHealth：奖励表 Value 指定的新上限；返回值：无，更新生命和血条事件。
 * 例如原来 40/100、新上限 150，结果为 40 + (150 - 100) * 0.6 = 70/150。
 */
void AZCPlayerCharacter::ApplyMaxHealthUpgrade(float NewMaxHealth)
{
	if (bIsDead || NewMaxHealth <= 0.0f) return;
	const float OldMaxHealth = MaxHealth;
	MaxHealth = NewMaxHealth;
	// UE Clamp 将回血后的结果限制在 0 到新上限；生命继续使用 float，不丢弃小数。
	CurrentHealth = FMath::Clamp(CurrentHealth + (MaxHealth - OldMaxHealth) * 0.6f, 0.0f, MaxHealth);
	BloodPercent = CurrentHealth / MaxHealth;
	OnHealthChanged.Broadcast(BloodPercent);
}

bool AZCPlayerCharacter::ApplyHealthCrate()
{
	if (CurrentHealth == MaxHealth) return false;

	CurrentHealth = FMath::Min(MaxHealth, CurrentHealth + MaxHealth * 0.5);
	BloodPercent = CurrentHealth / MaxHealth;
	OnHealthChanged.Broadcast(BloodPercent);

	return true;
}

TPair<bool, FName> AZCPlayerCharacter::ApplyAmmoCrate()
{
	if (SupplyWeapons.IsEmpty()) return TPair<bool, FName>(false, NAME_None);

	int32 Index = FMath::RandRange(0, SupplyWeapons.Num() - 1);
	FName SuppliedWeapon = SupplyWeapons[Index];
	UE_LOG(
		LogTemp,
		Display,
		TEXT("SupplyWeapons Length: %d"),
		SupplyWeapons.Num()
	);
	WeaponCurrentAmmo[SuppliedWeapon].Value = QueryAmmoCapacity(SuppliedWeapon);
	if (Weapons[CurrentWeaponIndex] == SuppliedWeapon) {
		OnWeaponChanged.Broadcast(
			GetWeaponDisplayName(SuppliedWeapon),
			true,
			WeaponCurrentAmmo[SuppliedWeapon].Value
		);
	}
	SupplyWeapons.RemoveAt(Index);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("Index: %d, SuppliedWeapon: %s, SupplyWeapons Length: %d"),
		Index,
		*SuppliedWeapon.ToString(),
		SupplyWeapons.Num()
	);
	
	return TPair<bool, FName>(true, SuppliedWeapon);
}

// Called to bind functionality to input
void AZCPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	//super代表父类，等价与ACharacter::Set...

	APlayerController* PC = Cast<APlayerController>(GetController());
	//GetController()返回的是AController，所以要cast
	//主要是判断是player还是AIController
	if (!PC) return;

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer) return;
	//获取本地玩家对象
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
		LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	//获得增强输入系统
	if (InputSubsystem && PlayerMappingContext) {
		InputSubsystem->AddMappingContext(PlayerMappingContext, 0);
	}

	UEnhancedInputComponent* EnhancedInput =
		Cast<UEnhancedInputComponent>(PlayerInputComponent);

	if (EnhancedInput && MoveAction) {
		EnhancedInput->BindAction(
			MoveAction, //响应moveaction
			ETriggerEvent::Triggered,//持续按着
			this,
			&AZCPlayerCharacter::Move);
	}
	//将输入资产(IA)绑定到角色的xx函数，当trigger event时触发。
	if (EnhancedInput && FireAction) {
		EnhancedInput->BindAction(
			FireAction,
			ETriggerEvent::Triggered,
			this,
			&AZCPlayerCharacter::FireOnHold
		);

		EnhancedInput->BindAction(
			FireAction,
			ETriggerEvent::Started,
			this,
			&AZCPlayerCharacter::FireStarted
		);
	}

	if (IsValid(EnhancedInput) && IsValid(ChangeWeaponAction)) {
		EnhancedInput->BindAction(
			ChangeWeaponAction,
			ETriggerEvent::Started,
			this,
			&AZCPlayerCharacter::ChangeWeapons
		);
	}

	if (IsValid(EnhancedInput) && IsValid(PauseGameAction)) {
		EnhancedInput->BindAction(
			PauseGameAction,
			ETriggerEvent::Started,
			this,
			&AZCPlayerCharacter::TogglePause
		);
	}
}

void AZCPlayerCharacter::ClosePauseWidget()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PC)) return;

	if (IsValid(PauseMenuWidget)) {
		PauseMenuWidget->RemoveFromParent();
	}
	UGameplayStatics::SetGamePaused(this, false);
	PC->bShowMouseCursor = false;
	UWidgetBlueprintLibrary::SetInputMode_GameOnly(PC, false);
}

float AZCPlayerCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead) {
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
	CurrentHealth =
		//FMath::Clamp(
		CurrentHealth - ActualDamage;
	//0.0f,
	//MaxHealth
//);
	BloodPercent = CurrentHealth / MaxHealth;
	OnHealthChanged.Broadcast(BloodPercent);

	UZCManageKnockback* Knockback = FindComponentByClass<UZCManageKnockback>();
	if (IsValid(Knockback)) {
		GetWorldTimerManager().SetTimer(
			HitReactionTimerHandle,
			0.35f,
			false
		);
		BP_PlayHitReactionAnimation();
		const float KnockbackSpeed = UZCManageKnockback::GetDamageKnockbackSpeed(DamageCauser);
		if (KnockbackSpeed > 0.f) {
			Knockback->StartKnockback(DamageCauser->GetActorForwardVector(), KnockbackSpeed, 0.15f);
		}
	}

	UE_LOG(
		LogTemp,
		Display,
		TEXT("%s took %.1f damage. Health: %.1f / %.1f"),
		*GetNameSafe(this),
		ActualDamage,
		CurrentHealth,
		MaxHealth
	);

	if (IsDead()) {
		bIsDead = true;
		UE_LOG(
			LogTemp,
			Display,
			TEXT("%s died. KillerController: %s"),
			*GetNameSafe(this),
			*GetNameSafe(EventInstigator)
		);
		GetWorldTimerManager().ClearTimer(HitReactionTimerHandle);
		if (AZCGameMode* GameMode = Cast<AZCGameMode>(
			UGameplayStatics::GetGameMode(this)
		)) {
			GameMode->HandlePlayerDied();
		}
		// 击退未启动时不会收到结束通知，仍要正常倒地。
		if (!IsValid(Knockback) || !Knockback->GetKnockbackStatus()) {
			OnKnockbackFinished();
		}

	} else {
		// 普通受击在当前位置留血，地面半宽随机取 100～145 cm。
		const float HalfSize = FMath::FRandRange(100.f, 145.f);
		ZCGroundDecal::Spawn(this, BloodDecalMaterial, HalfSize, 10.f);
	}
	return ActualDamage;

}

bool AZCPlayerCharacter::IsDead() {
	return CurrentHealth <= 0;
}

void AZCPlayerCharacter::ChangeWeaponProperty(const FZCWeaponComputedStats& Values)
{
	if (!IsValid(CurrentWeapon)) return;
	CurrentWeapon->UpdateProperty(Values);
}

void AZCPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->RotationRate = FRotator(0.0f, RotateRateY, 0.0f);
	Weapons.Reset();
	SupplyWeapons.Reset();

	if (UZCCharacterSpatialSubsystem* Spatial = GetWorld()->GetSubsystem<UZCCharacterSpatialSubsystem>()) {
		Spatial->UpdateActorPosition(this);
	}

	OnCharacterMovementUpdated.AddDynamic(
		this,
		&AZCPlayerCharacter::HandleSpatialMovementUpdated
	);
}

void AZCPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnCharacterMovementUpdated.RemoveDynamic(
		this,
		&AZCPlayerCharacter::HandleSpatialMovementUpdated
	);

	if (UZCCharacterSpatialSubsystem* Spatial = GetWorld()->GetSubsystem<UZCCharacterSpatialSubsystem>()) {
		Spatial->RemoveActor(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AZCPlayerCharacter::HandleSpatialMovementUpdated(float DeltaSeconds, FVector OldLocation, FVector OldVelocity)
{
	if (UZCCharacterSpatialSubsystem* Spatial =
		GetWorld()->GetSubsystem<UZCCharacterSpatialSubsystem>()) {
		Spatial->UpdateActorPosition(this);
	}
}

void AZCPlayerCharacter::Move(const FInputActionValue& Value)
{
	if (GetWorldTimerManager().IsTimerActive(HitReactionTimerHandle) || bIsDead) return;

	const FVector2D Input = Value.Get<FVector2D>().GetClampedToMaxSize(1.0f);
	//获取最大长度不超过1的向量
	AddMovementInput(FVector(1.0f, 0.0f, 0.0f), Input.X);//朝x轴方向输入x轴分量的强度
	AddMovementInput(FVector(0.0f, -1.0f, 0.0f), Input.Y);
	//合成强度不超过1
}

void AZCPlayerCharacter::FireOnHold()
{
	FName CurrentWeaponName = Weapons[CurrentWeaponIndex];
	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	checkf(IsValid(GameMode), TEXT("Invalid Game Mode!"));

	const FZCWeaponComputedStats* Row = (GameMode->GetPlayerProgressionComponent()
		->GetWeaponStates()).Find(CurrentWeaponName);

	if (!Row || !Row->VisualClass) return;
	if (Row->UseMode == EZCWeaponUseMode::RepeatWhileHeld)
		FireWeapon();
}

void AZCPlayerCharacter::FireStarted()
{
	FName CurrentWeaponName = Weapons[CurrentWeaponIndex];
	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	checkf(IsValid(GameMode), TEXT("Invalid Game Mode!"));

	const FZCWeaponComputedStats* Row = (GameMode->GetPlayerProgressionComponent()
		->GetWeaponStates()).Find(CurrentWeaponName);

	if (!Row || !Row->VisualClass) return;
	if (Row->UseMode == EZCWeaponUseMode::SinglePress)
		FireWeapon();
}

void AZCPlayerCharacter::FireWeapon()
{
	if (GetWorldTimerManager().IsTimerActive(HitReactionTimerHandle) || bIsDead) return;

	if (!IsValid(CurrentWeapon)) {
		UE_LOG(LogTemp, Warning, TEXT("Error, Nullptr"));
		return;
	}
	FName CurrentWeaponName = Weapons[CurrentWeaponIndex];
	if (!WeaponCurrentAmmo.Find(CurrentWeaponName)) {
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Weapon not found!")
		);
		return;
	}
	if (WeaponCurrentAmmo[CurrentWeaponName].Key) {
		if (WeaponCurrentAmmo[CurrentWeaponName].Value <= 0) return;
		if (CurrentWeapon->WeaponApply(Weapons[CurrentWeaponIndex])) {
			WeaponCurrentAmmo[CurrentWeaponName].Value--;
			OnWeaponChanged.Broadcast(
				GetWeaponDisplayName(CurrentWeaponName),
				WeaponCurrentAmmo[CurrentWeaponName].Key,
				WeaponCurrentAmmo[CurrentWeaponName].Value
			);
			for (FName Weapon : SupplyWeapons) {
				if (Weapon == CurrentWeaponName) return;
			}
			SupplyWeapons.Add(CurrentWeaponName);
		}
	}
	else {
		//不消耗弹药就不需要判断弹药够不够了。
		CurrentWeapon->WeaponApply(Weapons[CurrentWeaponIndex]);
	}
	/*
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Current Ammo : %d"),
		WeaponCurrentAmmo[CurrentWeaponName].Value
	);
	//UE_LOG(LogTemp, Warning, TEXT("开始射击"));
	*/
}

void AZCPlayerCharacter::ChangeWeapons(const FInputActionValue& Value)
{
	if (GetWorldTimerManager().IsTimerActive(HitReactionTimerHandle)) return;

	if (bIsDead || Weapons.IsEmpty()) return;
	
	const float Axis = Value.Get<float>();

	int32 Direction = Axis > 0 ? 1 : -1;
	const int32 PreviousWeaponIndex = CurrentWeaponIndex;

	CurrentWeaponIndex = (CurrentWeaponIndex + Direction + Weapons.Num()) 
										% Weapons.Num();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("切换方向是%d，当前武器为%d"),
		Direction,
		CurrentWeaponIndex+1
	);
	// 开局与解锁也会调用 ApplyNewWeapon，只有主动切换入口负责发声。
	const bool bChangedWeapon = CurrentWeaponIndex != PreviousWeaponIndex;
	if (ApplyNewWeapon() && bChangedWeapon && IsValid(WeaponSwitchSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, WeaponSwitchSound, GetActorLocation());
	}
}

void AZCPlayerCharacter::TogglePause()
{
	if (bIsDead) return;//没考虑到，死亡后只能产生一个ui

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PC)) return;

	if (UGameplayStatics::IsGamePaused(this)) {
		//if (!UGameplayStatics::SetGamePaused(this, false)) {
		//	return;
		//}

		if (IsValid(PauseMenuWidget)) {
			PauseMenuWidget->RemoveFromParent();
		}
		UGameplayStatics::SetGamePaused(this, false);
		PC->bShowMouseCursor = false;
		UWidgetBlueprintLibrary::SetInputMode_GameOnly(PC, false);
		return;
	}

	if (!IsValid(PauseMenuWidgetClass)) return;
	//if (!IsValid(PauseMenuWidget)) {
		PauseMenuWidget = CreateWidget<UUserWidget>(
			PC,
			PauseMenuWidgetClass
		);
	//}//复用
	if (!IsValid(PauseMenuWidget)) return;
	UGameplayStatics::SetGamePaused(this, true);
	PauseMenuWidget->AddToViewport(0);
	UWidgetBlueprintLibrary::SetInputMode_GameAndUIEx(
		PC,
		PauseMenuWidget,
		EMouseLockMode::DoNotLock,
		false,
		false
	);
	PC->bShowMouseCursor = true;
}

void AZCPlayerCharacter::OnKnockbackFinished() {
	if (!bIsDead) return;
	// 致死时等击退结束再把较大的血迹留在倒地位置。
	const float HalfSize = FMath::FRandRange(100.f, 145.f);
	const float Multiplier = FMath::FRandRange(1.f, 1.5f);
	ZCGroundDecal::Spawn(this, BloodDecalMaterial, HalfSize * Multiplier, 10.f);

	DeathAnimationComponent->PlayDeathAnimation();
}

int32 AZCPlayerCharacter::QueryAmmoCapacity(FName& Name)
{
	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	checkf(IsValid(GameMode), TEXT("Invalid Game Mode!"));

	return (GameMode->GetPlayerProgressionComponent()->GetWeaponStates())[Name].MagazineSize;
		
}

// 应用当前索引的武器，返回本次是否成功生成并装备。
bool AZCPlayerCharacter::ApplyNewWeapon()
{
	if (!Weapons.IsValidIndex(CurrentWeaponIndex)) {
		UE_LOG(LogTemp, Warning, TEXT("Update Fail"));
		return false;
	}

	FName CurrentWeaponName = Weapons[CurrentWeaponIndex];
	AZCGameMode* GameMode = Cast<AZCGameMode>(
		UGameplayStatics::GetGameMode(this)
	);
	checkf(IsValid(GameMode), TEXT("Invalid Game Mode!"));


	const FZCWeaponComputedStats* Row = (GameMode->GetPlayerProgressionComponent()
		->GetWeaponStates()).Find(CurrentWeaponName);

	if (!Row || !Row->VisualClass) {
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("武器行%s查找配置错误"),
			*(CurrentWeaponName.ToString())
		);
		return false;
	}
	
	if (!WeaponCurrentAmmo.Contains(CurrentWeaponName)) {
		WeaponCurrentAmmo.Add(CurrentWeaponName, 
			TPair<bool, int32>(Row->bUseAmmo, Row->MagazineSize));
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	AZCWeaponBasic* NewWeapon = GetWorld()->SpawnActor<AZCWeaponBasic>(
		Row->WeaponClass,
		Row->VisualRelativeTransform,
		SpawnParams
	);
	if (!IsValid(NewWeapon)) return false;
	if (IsValid(CurrentWeapon)) {
		CurrentWeapon->Destroy();
	}
	CurrentWeapon = NewWeapon;
	ChangeWeaponProperty(*Row);
	BP_ApplyNewWeaponVisual(Row->VisualClass, Row->VisualRelativeTransform);
	OnWeaponChanged.Broadcast(
		GetWeaponDisplayName(CurrentWeaponName),
		WeaponCurrentAmmo[CurrentWeaponName].Key,
		WeaponCurrentAmmo[CurrentWeaponName].Value
	);
	return true;
}

FText AZCPlayerCharacter::GetWeaponDisplayName(FName WeaponName) const
{
	const AZCGameMode* GameMode = Cast<AZCGameMode>(UGameplayStatics::GetGameMode(this));
	const UZCPlayerProgressionComponent* Progression = GameMode ? GameMode->GetPlayerProgressionComponent() : nullptr;
	return Progression ? Progression->GetWeaponDisplayName(WeaponName) : FText::FromName(WeaponName);
}
