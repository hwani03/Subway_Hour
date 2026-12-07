#pragma once

#include "CoreMinimal.h"
#include "DefenseEnemy.h"
#include "DefenseZombie.generated.h"

/** 좀비 (ZombieFemale 에셋, 래그돌 사망) */
UCLASS()
class DEFENSE_API ADefenseZombie : public ADefenseEnemy
{
	GENERATED_BODY()

public:
	ADefenseZombie();
};
