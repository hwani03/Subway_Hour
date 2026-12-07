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

/**
 * First-person rifle character.
 * Every asset slot below is optional: leave it empty and the game still runs with
 * placeholder shapes. Make a Blueprint child (BP_Player) to plug in your own assets.
 */
UCLASS()
class DEFENSE_API ADefenseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ADefenseCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// ---- Input entry points (called by ADefensePlayerController) ----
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

	// Called by enemies when one of our shots lands, for hit markers.
	void OnShotLanded(bool bHeadshot, bool bKilled);

	// Called by the game mode when a new wave begins.
	void OnWaveStarted(int32 Wave);

	// ---- State read by the HUD ----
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

	// ---- Components ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	/** Optional first-person arms (skeletal). Assign a mesh in BP_Player. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> ArmsMesh;

	/** Placeholder weapon box, used only when no arms/rifle assets are found. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	/** Rifle held in the arms' hand socket. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> WeaponSkeletal;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> MuzzleLight;

	// ---- Tuning ----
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

	// ---- Asset slots (optional) ----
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

	/** Socket on the weapon used for the muzzle flash, if the mesh has one. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Assets")
	FName MuzzleSocketName = TEXT("Muzzle");

	// ---- First-person arms (full-body mannequin hung from the camera) ----

	/** Right-hand socket on ArmsMesh that the rifle attaches to. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FName WeaponHandSocket = TEXT("HandGrip_R");

	/** Bones hidden so only arms and torso show (their children hide too). */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	TArray<FName> HiddenArmBones = { TEXT("neck_01"), TEXT("thigh_l"), TEXT("thigh_r") };

	/** Where the eyes sit relative to the head bone (mesh space: +Y forward, +Z up). */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FVector EyeOffsetFromHead = FVector(0.f, 12.f, 6.f);

	/** Where the muzzle sits at hip fire, in camera space (forward, right, up). */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FVector HipMuzzleTarget = FVector(62.f, 11.f, -10.f);

	/** How strongly the right hand is held in place during fire/reload/equip (1 = fully). */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	float HandPinOneShot = 0.85f;

	/** Same for looping anims (walk), so some sway remains. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	float HandPinLoop = 0.6f;

	/** Where the muzzle sits when aiming: centred, just under the view line. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Arms")
	FVector AimMuzzleTarget = FVector(62.f, 0.f, -6.f);

	/**
	 * Seat the rifle automatically: its GripPoint socket goes in the right hand and its
	 * barrel points along the view (as measured in the idle pose). Turn off to use
	 * WeaponSkeletal's own relative transform instead.
	 */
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

	// Arms state.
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
