#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DefenseSpawnPoint.generated.h"

class UBillboardComponent;
class UArrowComponent;

/** 적 스폰 위치 (게임 중에는 안 보임) */
UCLASS()
class DEFENSE_API ADefenseSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	ADefenseSpawnPoint();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

#if WITH_EDITORONLY_DATA
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBillboardComponent> Sprite;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UArrowComponent> Arrow;
#endif
};
