// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GenericQuadTree.h"//通用四叉树头文件？
#include "ZCCharacterSpatialSubsystem.generated.h"

/**
 * 
 */
UCLASS()
class ZOMBIECRISIS_API UZCCharacterSpatialSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void UpdateActorPosition(AActor * Actor);
	void RemoveActor(AActor * Actor);
	void QueryActors(const FBox2D& SearchBox, TArray<TWeakObjectPtr<AActor>>& OutActors);
protected:
	virtual bool DoesSupportWorldType(
		const EWorldType::Type WorldType
	) const override;

private:
	TUniquePtr<TQuadTree<TWeakObjectPtr<AActor>, 4>> CharacterQuadTree;
	//保存上次范围，如果下次没变就不增删
	TMap<TWeakObjectPtr<AActor>, FBox2D> IndexedBounds;
};
