#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DefenseCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UPointLightComponent;
class USoundBase;
class UNiagaraSystem;
class UMaterialInterface;
class UAnimSequence;

/** 1인칭 소총 캐릭터 */
UCLASS()
class DEFENSE_API ADefenseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ADefenseCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// 입력 (PlayerController에서 호출)
	void Move(const FVector2D& Axis);
	void Look(const FVector2D& Axis);
	void StartFire();
	void StopFire();
	void StartAim();
	void StopAim();
	void StartSprint();
	void StopSprint();
	void ToggleCrouch();
	void Reload();

	// 적 피격 시 히트마커용
	void OnShotLanded(bool bHeadshot, bool bKilled);

	// 웨이브 시작 시 호출
	void OnWaveStarted(int32 Wave);

	// HUD용
	float GetHealth() const { return Health; }
	float GetMaxHealth() const { return MaxHealth; }
	int32 GetAmmo() const { return AmmoInMag; }
	int32 GetReserveAmmo() const { return ReserveAmmo; }
	bool IsReloading() const { return bReloading; }
	bool IsDead() const { return bDead; }
	float GetAimAlpha() const { return AimAlpha; }
	float GetCurrentSpreadDegrees() const;
	float GetHitMarkerTime() const { return HitMarkerTime; }
	bool WasLastHitKill() const { return bLastHitKill; }
	bool WasLastHitHead() const { return bLastHitHead; }
	float GetDamageFlash() const { return DamageFlash; }

protected:
	virtual void BeginPlay() override;

	void FireShot();
	void FinishReload();
	void Die();
	void UpdateMovementSpeed();

	// 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	/** 1인칭 팔 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> ArmsMesh;

	/** 에셋이 없을 때 쓰는 임시 총 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	/** 손에 드는 소총 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> WeaponSkeletal;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> MuzzleLight;

	// 수치
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Health")
	float MaxHealth = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Health")
	float HealPerWave = 35.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	int32 MagazineSize = 30;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	int32 StartingReserveAmmo = 150;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	int32 AmmoPerWave = 60;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	float RoundsPerMinute = 600.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	float Damage = 25.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	float Range = 12000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	float ReloadTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	float HipSpreadDegrees = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	float AimSpreadDegrees = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Rifle")
	float RecoilPitch = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Aim")
	float HipFOV = 90.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Aim")
	float AimFOV = 65.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Aim")
	float AimBlendTime = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Aim")
	float AimSensitivityScale = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Aim")
	FVector WeaponHipOffset = FVector(40.f, 22.f, -22.f);

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Aim")
	FVector WeaponAimOffset = FVector(32.f, 0.f, -13.f);

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Movement")
	float WalkSpeed = 420.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Movement")
	float SprintSpeed = 650.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Movement")
	float AimWalkSpeed = 260.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Movement")
	float MouseSensitivity = 0.4f;

	// 에셋 (비워도 동작)
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> ReloadSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> DryFireSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> HitConfirmSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> HeadshotConfirmSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> KillConfirmSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> HurtSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<USoundBase> FootstepSound;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<UNiagaraSystem> MuzzleFlashEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	TObjectPtr<UMaterialInterface> ImpactDecal;

	/** 총구 소켓 이름 */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	FName MuzzleSocketName = TEXT("Muzzle");

	// 1인칭 팔 (마네킹 전신을 카메라에 붙임)

	/** 총을 붙일 오른손 소켓 */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FName WeaponHandSocket = TEXT("HandGrip_R");

	/** 숨길 뼈 (머리, 다리) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	TArray<FName> HiddenArmBones = { TEXT("neck_01"), TEXT("thigh_l"), TEXT("thigh_r") };

	/** 머리 뼈 기준 눈 위치 */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FVector EyeOffsetFromHead = FVector(0.f, 12.f, 6.f);

	/** 허리 사격 시 총구 위치 (카메라 기준) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FVector HipMuzzleTarget = FVector(62.f, 11.f, -10.f);

	/** 단발 애니메이션 중 오른손 고정 정도 (1 = 완전 고정) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	float HandPinOneShot = 0.85f;

	/** 반복 애니메이션(걷기)용 */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	float HandPinLoop = 0.6f;

	/** 정조준 시 총구 위치 */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FVector AimMuzzleTarget = FVector(62.f, 0.f, -6.f);

	/** 총 자동 정렬 (그립은 오른손, 총열은 시선 방향) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	bool bAutoAlignWeapon = true;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FName LeftHandSocket = TEXT("HandGrip_L");

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FName WeaponGripSocket = TEXT("GripPoint");

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	float FirstPersonFieldOfView = 70.f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	float FirstPersonScale = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	TObjectPtr<UAnimSequence> ArmsIdleAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	TObjectPtr<UAnimSequence> ArmsWalkAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	TObjectPtr<UAnimSequence> ArmsFireAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	TObjectPtr<UAnimSequence> ArmsReloadAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	TObjectPtr<UAnimSequence> ArmsEquipAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	TObjectPtr<UAnimSequence> ArmsDryFireAnim;

private:
	float Health = 100.f;
	int32 AmmoInMag = 30;
	int32 ReserveAmmo = 150;

	bool bWantsFire = false;
	bool bWantsAim = false;
	bool bWantsSprint = false;
	bool bReloading = false;
	bool bDead = false;

	float AimAlpha = 0.f;
	float ShotHeat = 0.f;
	float NextShotTime = 0.f;
	float MuzzleLightTime = 0.f;
	float HitMarkerTime = 0.f;
	bool bLastHitKill = false;
	bool bLastHitHead = false;
	float DamageFlash = 0.f;
	float FootstepDistance = 0.f;

	FTimerHandle ReloadTimer;

	// 팔 상태
	bool HasArms() const;
	void CalibrateArms();
	void PlayArmsAnim(UAnimSequence* Anim, bool bLoop, float Rate, bool bRestart = false);
	void UpdateArms(float DeltaSeconds);
	USceneComponent* GetMuzzleComponent() const;

	UPROPERTY()
	TObjectPtr<UAnimSequence> CurrentArmsAnim;

	bool bArmsCalibrated = false;
	int32 ArmsCalibrationFrames = 0;
	FVector ArmsHipLocation = FVector::ZeroVector;
	FVector ArmsAimLocation = FVector::ZeroVector;
	FVector ArmsKick = FVector::ZeroVector;
	float ArmsOneShotUntil = 0.f;
	FVector HandRestCam = FVector::ZeroVector;
	FVector HandPinOffset = FVector::ZeroVector;
	float ReloadStartTime = -100.f;
	float BobPhase = 0.f;
	float BobWeight = 0.f;
	float EquipStartTime = -100.f;
};
