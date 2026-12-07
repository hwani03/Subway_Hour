#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DefenseGameMode.generated.h"

class ADefenseEnemy;
class ADefenseCharacter;
class USoundBase;

UENUM(BlueprintType)
enum class EDefenseWaveState : uint8
{
	Intermission,
	InWave,
	GameOver
};

/** 웨이브 서바이벌 규칙 (싱글플레이) */
UCLASS()
class DEFENSE_API ADefenseGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADefenseGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void OnEnemyKilled(ADefenseEnemy* Enemy, int32 Points);
	void OnPlayerDied(ADefenseCharacter* Player);
	void RestartGame();

	// HUD용
	EDefenseWaveState GetWaveState() const { return WaveState; }
	int32 GetWave() const { return Wave; }
	int32 GetEnemiesRemaining() const { return EnemiesToSpawn + EnemiesAlive; }
	int32 GetKills() const { return Kills; }
	int32 GetScore() const { return Score; }
	int32 GetBestWave() const { return BestWave; }
	float GetIntermissionRemaining() const { return IntermissionRemaining; }
	float GetTimeSinceWaveStart() const { return TimeSinceWaveStart; }

protected:
	void StartNextWave();
	bool SpawnEnemy();
	bool FindSpawnLocation(FVector& OutLocation) const;
	void RunMapProbe();

	/** 스폰할 적 클래스 */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Waves")
	TSubclassOf<ADefenseEnemy> EnemyClass;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Waves")
	float FirstIntermission = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Waves")
	float Intermission = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Waves")
	int32 BaseEnemiesPerWave = 4;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Waves")
	int32 ExtraEnemiesPerWave = 3;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Waves")
	int32 BaseMaxAlive = 6;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Waves")
	float MinSpawnDistance = 1800.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Waves")
	float MaxSpawnDistance = 4000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> WaveStartSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> WaveClearedSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> GameOverSound;

	/** 배경 음악 (선택) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> Music;

private:
	EDefenseWaveState WaveState = EDefenseWaveState::Intermission;
	int32 Wave = 0;
	int32 EnemiesToSpawn = 0;
	int32 EnemiesAlive = 0;
	int32 Kills = 0;
	int32 Score = 0;
	int32 BestWave = 0;
	float IntermissionRemaining = 0.f;
	float TimeSinceWaveStart = 0.f;
	float NextSpawnTime = 0.f;
	float NextRecountTime = 0.f;
	int32 ShotsTaken = 0;
	int32 ShotDelay = 0;
	int32 ViewShotStep = 0;

	// 발표용 스크린샷 (-DefensePptShot)
	void RunPptShot();
	void PptShot(const FString& Name);
	int32 PptPhase = 0;
	float PptTimer = 0.f;
	int32 PptIndex = 0;
	int32 PptSub = 0;
	int32 PptShotCount = 0;
	int32 PptKillShots = 0;
	int32 PptKillsSeen = 0;
	TArray<TWeakObjectPtr<AActor>> PptCameras;
	TWeakObjectPtr<ADefenseEnemy> PptTarget;
};
