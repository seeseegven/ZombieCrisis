// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCWeaponBasic.h"
#include "ZCWeaponTypes.h"

void AZCWeaponBasic::UpdateProperty(const FZCWeaponComputedStats& Value)
{
	KnockbackSpeed = Value.KnockbackSpeed;
}

// Sets default values
AZCWeaponBasic::AZCWeaponBasic()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
/*/void AZCWeaponBasic::BeginPlay()
{
	Super::BeginPlay();
	
}*/

// Called every frame

