#pragma once

#include "CoreMinimal.h"
#include "DefenseEnemy.h"
#include "DefenseZombie.generated.h"

/**
 * Zombie (ZombieFemale pack): skeletal mesh + idle / walk / attack sequences,
 * played without an Animation Blueprint. Slower than the placeholder enemy,
 * hits harder, ragdolls on death.
 */
UCLASS()
class DEFENSE_API ADefenseZombie : public ADefenseEnemy
{
	GENERATED_BODY()

public:
	ADefenseZombie();
};
