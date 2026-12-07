#include "DefenseSaveGame.h"

#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* SlotName = TEXT("DefenseRecord");
}

int32 UDefenseSaveGame::LoadBestWave()
{
	if (const UDefenseSaveGame* Save = Cast<UDefenseSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
	{
		return Save->BestWave;
	}
	return 0;
}

void UDefenseSaveGame::SaveBestWave(int32 Wave)
{
	UDefenseSaveGame* Save = Cast<UDefenseSaveGame>(UGameplayStatics::CreateSaveGameObject(UDefenseSaveGame::StaticClass()));
	Save->BestWave = Wave;
	UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
}
