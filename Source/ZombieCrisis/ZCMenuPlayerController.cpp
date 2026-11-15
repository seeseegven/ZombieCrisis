// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCMenuPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ZCGameMode.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/KismetInternationalizationLibrary.h"


void AZCMenuPlayerController::StartGame()
{
	if (!Maps.IsValidIndex(CurrentMapIndex)) return;

	TSoftObjectPtr<UWorld> OpenedLevel = Maps[CurrentMapIndex].Level;
	if (OpenedLevel.IsNull()) return;

	UWidgetBlueprintLibrary::SetInputMode_GameOnly(this, true);
	UGameplayStatics::OpenLevelBySoftObjectPtr(
		this,
		OpenedLevel
	);
}

const FZCMap AZCMenuPlayerController::GetCurrentMap() const {
	if (!Maps.IsValidIndex(CurrentMapIndex)) return FZCMap{};

	return Maps[CurrentMapIndex];
}

void AZCMenuPlayerController::ExitGame()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

bool AZCMenuPlayerController::ApplyMenuLanguage(const FString& LanguageCode)
{
	if (LanguageCode != TEXT("zh-Hans") && LanguageCode != TEXT("en")) {
		return false;
	}

	return UKismetInternationalizationLibrary::SetCurrentLanguage(
		LanguageCode
	);
}

void AZCMenuPlayerController::ChangeLevel(int32 Direction)
{
	if (Maps.IsEmpty()) return;

	CurrentMapIndex = (CurrentMapIndex + Direction + Maps.Num()) % Maps.Num();
}

void AZCMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsValid(MainMenuWidgetClass)) return;

	MainMenuWidget = CreateWidget<UUserWidget>(
		this,
		MainMenuWidgetClass
	);

	if (!IsValid(MainMenuWidget)) return;

	MainMenuWidget->AddToViewport(0);
	bShowMouseCursor = true;

	FInputModeUIOnly InputMode;
	SetInputMode(InputMode);
}
