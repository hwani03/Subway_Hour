#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DefenseSaveGame.generated.h"

/** Local best record. Stored under Saved/SaveGames on this PC only. */
UCLASS()
class DEFENSE_API UDefenseSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 BestWave = 0;

	static int32 LoadBestWave();
	static void SaveBestWave(int32 Wave);
};
