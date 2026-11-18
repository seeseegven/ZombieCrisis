// Fill out your copyright notice in the Description page of Project Settings.


#include "ZCCharacterSpatialSubsystem.h"
#include "GameFramework/Character.h"

void UZCCharacterSpatialSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FBox2D RootBounds(
		FVector2D(-10000.f, -10000.f),
		FVector2D(10000.f, 10000.f)
	);//(-10000,-10000)到(10000,10000)范围，单位cm

	CharacterQuadTree = MakeUnique<TQuadTree<TWeakObjectPtr<AActor>, 4>>(
		RootBounds,
		100.f//矩形对角线长度100cm
	);
	//weakptr不会增加引用计数，仅观察
	UE_LOG(
		LogTemp,
		Display,
		TEXT("Tree initialized. World: %s"),
		*GetNameSafe(GetWorld())
	);
}

void UZCCharacterSpatialSubsystem::Deinitialize()
{
	CharacterQuadTree.Reset();
	Super::Deinitialize();
}

void UZCCharacterSpatialSubsystem::UpdateActorPosition(AActor* Actor)
{
	if (!CharacterQuadTree || !IsValid(Actor)) return;

	TWeakObjectPtr<AActor> Key(Actor);//查询旧位置的键
	FVector2D PositionXY(Actor->GetActorLocation());
	FBox2D NewBounds(PositionXY, PositionXY);//新位置，两个参数一样表示点

	if (FBox2D* OldBounds = IndexedBounds.Find(Key)) {
		if (OldBounds->Min == PositionXY) return;
		CharacterQuadTree->Remove(Key, *OldBounds);
	}

	CharacterQuadTree->Insert(Key, NewBounds);
	IndexedBounds.Add(Key, NewBounds);
}

void UZCCharacterSpatialSubsystem::RemoveActor(AActor* Actor)
{
	TWeakObjectPtr<AActor> Key(Actor);
	FBox2D OldBounds;

	if (IndexedBounds.RemoveAndCopyValue(Key, OldBounds) && CharacterQuadTree) {
		CharacterQuadTree->Remove(Key, OldBounds);
	}
	//用CopyValue是为了把oldbounds带出来，去树里删除对应的记录

}

void UZCCharacterSpatialSubsystem::QueryActors(const FBox2D& SearchBox, TArray<TWeakObjectPtr<AActor>>& OutActors)
{
	OutActors.Reset();
	if (CharacterQuadTree) {
		CharacterQuadTree->GetElements(SearchBox, OutActors);
	}
}


bool UZCCharacterSpatialSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game
		|| WorldType == EWorldType::PIE;
}
