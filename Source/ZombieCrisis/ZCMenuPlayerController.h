// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ZCMenuPlayerController.generated.h"

USTRUCT(BlueprintType)
struct FZCMap
{
	GENERATED_BODY();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText DisplayName;//显示给玩家看的名字

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> Level;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UTexture2D> PreviewImage;
};

UCLASS()
class ZOMBIECRISIS_API AZCMenuPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable)
	void StartGame();

	UFUNCTION(BlueprintCallable)
	void ExitGame();

	UFUNCTION(BlueprintCallable)
	bool ApplyMenuLanguage(const FString& LanguageCode);

	UFUNCTION(BlueprintCallable)
	void ChangeLevel(int32 Direction);

	UFUNCTION(BlueprintPure)
	const FZCMap GetCurrentMap() const;
protected:
	UPROPERTY(EditDefaultsOnly, Category = "MapSettings")
	TArray<FZCMap> Maps;

	int32 CurrentMapIndex = 0;

	virtual void BeginPlay() override;
	
private:
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> MainMenuWidget = nullptr;
};
