#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DefenseEnemy.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class USoundBase;
class UAnimMontage;
class UAnimSequence;

/** 플레이어를 쫓아가는 근접 적 (내비메시가 없으면 직진) */
UCLASS()
class DEFENSE_API ADefenseEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ADefenseEnemy();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** 웨이브 난이도 적용 (스폰 직후 호출) */
	void ApplyWaveScaling(int32 Wave);

	bool IsDead() const { return bDead; }

protected:
	virtual void BeginPlay() override;

	void Die(AController* Killer, bool bHeadshot);
	void TryAttack(APawn* Target);
	bool IsHeadshot(const FDamageEvent& DamageEvent) const;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderHead;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float BaseHealth = 80.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float HealthPerWave = 15.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float BaseSpeed = 330.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float SpeedPerWave = 18.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float MaxSpeed = 560.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float BaseAttackDamage = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float AttackDamagePerWave = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float AttackRange = 150.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float AttackInterval = 1.0f;

	/** 캡슐 높이 중 이 비율보다 위를 맞으면 헤드샷 */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float HeadHeightFraction = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float HeadshotMultiplier = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	int32 ScoreValue = 100;

	// AnimBP 없이 시퀀스 직접 재생 (대기 / 걷기 / 공격)

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	TObjectPtr<UAnimSequence> AttackAnim;

	/** WalkAnim 재생 속도 1일 때의 이동 속도 (0이면 루트 모션으로 측정) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	float WalkAnimSpeed = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	float AttackAnimPlayRate = 1.5f;

	/** 공격 애니메이션 중 타격 시점 (0~1) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	float AttackHitFraction = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> AttackSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> DeathSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<UAnimMontage> AttackMontage;

	/** 설정하면 래그돌 대신 재생 */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<UAnimMontage> DeathMontage;

private:
	bool UsesDirectAnimation() const;
	void PlayLoop(UAnimSequence* Anim, float Rate);
	void UpdateAnimation();
	void LandAttack();

	UPROPERTY()
	TObjectPtr<UAnimSequence> CurrentAnim;

	float ProgressCheckTime = 0.f;
	float ProgressDist = 0.f;
	float DirectChaseUntil = 0.f;

	float AttackEndTime = 0.f;
	float AttackHitTime = 0.f;
	bool bAttackPending = false;

	float Health = 80.f;
	float AttackDamage = 8.f;
	float NextAttackTime = 0.f;
	float NextRepathTime = 0.f;
	bool bUseDirectChase = false;
	bool bDead = false;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyMID;
};
