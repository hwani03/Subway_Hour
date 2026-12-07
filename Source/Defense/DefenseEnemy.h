#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DefenseEnemy.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class USoundBase;
class UAnimMontage;
class UAnimSequence;

/**
 * Melee enemy that chases the player.
 * Uses the nav mesh when there is one and walks straight at the player otherwise.
 * Make a Blueprint child (BP_Enemy) to give it a skeletal mesh, animations and sounds;
 * the placeholder shapes hide themselves once a skeletal mesh is set.
 */
UCLASS()
class DEFENSE_API ADefenseEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ADefenseEnemy();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Applies wave difficulty. Called by the game mode right after spawning. */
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

	/** Hits above this fraction of the capsule height (from the bottom) count as headshots. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float HeadHeightFraction = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	float HeadshotMultiplier = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Enemy")
	int32 ScoreValue = 100;

	// ---- Animation without an Animation Blueprint ----
	// If the mesh has no AnimBP, these sequences are played directly:
	// idle when standing, walk (rate matched to speed) when moving, attack when swinging.

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	TObjectPtr<UAnimSequence> AttackAnim;

	/** Ground speed (cm/s) at which WalkAnim plays at rate 1. 0 = measure from the anim's root motion. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	float WalkAnimSpeed = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	float AttackAnimPlayRate = 1.5f;

	/** Point in the attack animation (0..1) where the hit lands. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Animation")
	float AttackHitFraction = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> AttackSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> DeathSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<UAnimMontage> AttackMontage;

	/** If set, played instead of the ragdoll on death. */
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
