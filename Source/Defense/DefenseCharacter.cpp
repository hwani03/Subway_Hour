#include "DefenseCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DefenseGameMode.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ADefenseCharacter::ADefenseCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
	BaseEyeHeight = 70.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, BaseEyeHeight));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(HipFOV);

	ArmsMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ArmsMesh"));
	ArmsMesh->SetupAttachment(Camera);
	ArmsMesh->SetOnlyOwnerSee(true);
	ArmsMesh->CastShadow = false;
	ArmsMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(Camera);
	WeaponMesh->SetRelativeLocation(WeaponHipOffset);
	WeaponMesh->SetOnlyOwnerSee(true);
	WeaponMesh->CastShadow = false;
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Placeholder rifle: a long thin box. Replace the mesh in BP_Player.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		WeaponMesh->SetStaticMesh(CubeMesh.Object);
		WeaponMesh->SetRelativeScale3D(FVector(0.6f, 0.06f, 0.09f));
	}

	MuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleLight"));
	MuzzleLight->SetupAttachment(Camera);
	MuzzleLight->SetRelativeLocation(FVector(110.f, 20.f, -15.f));
	MuzzleLight->SetIntensity(0.f);
	MuzzleLight->SetAttenuationRadius(500.f);
	MuzzleLight->SetLightColor(FLinearColor(1.f, 0.75f, 0.4f));
	MuzzleLight->CastShadows = false;

	WeaponSkeletal = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponSkeletal"));
	WeaponSkeletal->SetupAttachment(ArmsMesh, WeaponHandSocket);
	WeaponSkeletal->SetOnlyOwnerSee(true);
	WeaponSkeletal->CastShadow = false;
	WeaponSkeletal->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Default first-person assets (copied from the class project). Missing = placeholder box.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> RifleMesh(TEXT("/Game/Weapons/Rifle/Meshes/SKM_Rifle.SKM_Rifle"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleAnim(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));

	if (MannyMesh.Succeeded() && RifleMesh.Succeeded())
	{
		ArmsMesh->SetSkeletalMesh(MannyMesh.Object);
		ArmsMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // mannequin faces +Y
		ArmsMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		WeaponSkeletal->SetSkeletalMesh(RifleMesh.Object);
		WeaponMesh->SetStaticMesh(nullptr);
		WeaponMesh->SetVisibility(false);
	}
	if (IdleAnim.Succeeded())    ArmsIdleAnim = IdleAnim.Object;
	// MF_Rifle_Walk / MM_Rifle_Fire / Reload / Equip are third-person anims: they twist the torso
	// and swing the rifle out of a first-person view, so fire/reload/equip are done in code
	// (kick, dip, raise). Assign first-person anims to these slots in a Blueprint to use them.

	// The body mesh (third-person) is not needed for first person.
	GetMesh()->SetOwnerNoSee(true);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxWalkSpeedCrouched = 220.f;
	Move->JumpZVelocity = 450.f;
	Move->AirControl = 0.3f;
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->SetCrouchedHalfHeight(60.f);

	bUseControllerRotationYaw = true;
}

void ADefenseCharacter::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	AmmoInMag = MagazineSize;
	ReserveAmmo = StartingReserveAmmo;
	Camera->SetFieldOfView(HipFOV);
	WeaponMesh->SetRelativeLocation(WeaponHipOffset);

	// If a real weapon mesh was assigned in a Blueprint, drop the placeholder scale.
	if (WeaponMesh->GetStaticMesh() && !WeaponMesh->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Engine/BasicShapes/")))
	{
		WeaponMesh->SetRelativeScale3D(FVector::OneVector);
	}

	if (HasArms())
	{
		WeaponMesh->SetVisibility(false);
		for (const FName& Bone : HiddenArmBones)
		{
			ArmsMesh->HideBoneByName(Bone, PBO_None);
		}

		// UE 5.5+ first-person rendering: own FOV and scale so arms/gun don't clip into walls.
		ArmsMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		WeaponSkeletal->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		Camera->SetEnableFirstPersonFieldOfView(true);
		Camera->SetFirstPersonFieldOfView(FirstPersonFieldOfView);
		Camera->SetEnableFirstPersonScale(true);
		Camera->SetFirstPersonScale(FirstPersonScale);

		if (WeaponSkeletal->DoesSocketExist(MuzzleSocketName))
		{
			MuzzleLight->AttachToComponent(WeaponSkeletal, FAttachmentTransformRules::SnapToTargetNotIncludingScale, MuzzleSocketName);
		}

		// Idle first: the calibration in the first frames measures this pose.
		PlayArmsAnim(ArmsIdleAnim, true, 1.f);
	}
	UpdateMovementSpeed();
}

bool ADefenseCharacter::HasArms() const
{
	return ArmsMesh->GetSkeletalMeshAsset() && WeaponSkeletal->GetSkeletalMeshAsset();
}

USceneComponent* ADefenseCharacter::GetMuzzleComponent() const
{
	return HasArms() ? static_cast<USceneComponent*>(WeaponSkeletal) : static_cast<USceneComponent*>(WeaponMesh);
}

void ADefenseCharacter::PlayArmsAnim(UAnimSequence* Anim, bool bLoop, float Rate, bool bRestart)
{
	if (!Anim)
	{
		return;
	}
	if (bRestart || CurrentArmsAnim != Anim)
	{
		CurrentArmsAnim = Anim;
		ArmsMesh->PlayAnimation(Anim, bLoop);
	}
	ArmsMesh->SetPlayRate(Rate);
}

void ADefenseCharacter::CalibrateArms()
{
	// Put the eyes (just in front of the head bone) on the camera.
	const FVector HeadMesh = ArmsMesh->GetSocketTransform(TEXT("head"), RTS_Component).GetLocation();
	const FVector EyeMesh = HeadMesh + EyeOffsetFromHead;
	const FVector EyeCam = ArmsMesh->GetRelativeRotation().RotateVector(EyeMesh * ArmsMesh->GetRelativeScale3D());
	const FVector Base = -EyeCam;

	ArmsMesh->SetRelativeLocation(Base);

	// Seat the rifle: grip in the right hand, barrel pointing at the left hand.
	if (bAutoAlignWeapon && WeaponSkeletal->DoesSocketExist(WeaponGripSocket) && WeaponSkeletal->DoesSocketExist(MuzzleSocketName)
		&& ArmsMesh->DoesSocketExist(WeaponHandSocket) && ArmsMesh->DoesSocketExist(LeftHandSocket))
	{
		const FVector HandR = ArmsMesh->GetSocketLocation(WeaponHandSocket);
		// Barrel parallel to the view; the muzzle socket's own X axis is the barrel direction.
		const FVector WorldFwd = Camera->GetForwardVector();
		const FQuat WorldRot = FRotationMatrix::MakeFromXZ(WorldFwd, Camera->GetUpVector()).ToQuat();

		const FVector GripLocal = WeaponSkeletal->GetSocketTransform(WeaponGripSocket, RTS_Component).GetLocation();
		const FVector BarrelLocal = WeaponSkeletal->GetSocketTransform(MuzzleSocketName, RTS_Component).GetRotation().GetForwardVector();
		const FQuat LocalRot = FRotationMatrix::MakeFromXZ(BarrelLocal, FVector::UpVector).ToQuat();

		const FQuat CompRot = WorldRot * LocalRot.Inverse();
		const FVector CompLoc = HandR - CompRot.RotateVector(GripLocal * WeaponSkeletal->GetComponentScale());
		WeaponSkeletal->SetWorldLocationAndRotation(CompLoc, CompRot); // stays relative to the hand afterwards
		UE_LOG(LogTemp, Log, TEXT("Defense: rifle seated, barrel dir (cam)=%s"),
			*Camera->GetComponentTransform().InverseTransformVectorNoScale(WorldFwd).ToCompactString());
	}

	// With the arms there, see where the muzzle lands; aiming centres it under the view line.
	FVector MuzzleCam = FVector::ZeroVector;
	if (WeaponSkeletal->DoesSocketExist(MuzzleSocketName))
	{
		MuzzleCam = Camera->GetComponentTransform().InverseTransformPosition(WeaponSkeletal->GetSocketLocation(MuzzleSocketName));
	}

	// Move the whole arms so the muzzle lands where we want it on screen.
	ArmsHipLocation = Base + (HipMuzzleTarget - MuzzleCam);
	ArmsAimLocation = Base + (AimMuzzleTarget - MuzzleCam);

	// Remember where the pose puts the right hand, so other anims can be pinned to it.
	HandRestCam = Camera->GetComponentTransform().InverseTransformPosition(ArmsMesh->GetSocketLocation(WeaponHandSocket)) - ArmsMesh->GetRelativeLocation();
	bArmsCalibrated = true;
	UE_LOG(LogTemp, Log, TEXT("Defense: arms calibrated head=%s muzzle(cam)=%s hip=%s aim=%s"),
		*HeadMesh.ToCompactString(), *MuzzleCam.ToCompactString(), *ArmsHipLocation.ToCompactString(), *ArmsAimLocation.ToCompactString());

	EquipStartTime = GetWorld()->GetTimeSeconds();
	if (ArmsEquipAnim)
	{
		PlayArmsAnim(ArmsEquipAnim, false, 1.f, true);
		ArmsOneShotUntil = GetWorld()->GetTimeSeconds() + ArmsEquipAnim->GetPlayLength();
	}
}

void ADefenseCharacter::UpdateArms(float DeltaSeconds)
{
	if (!bArmsCalibrated)
	{
		if (++ArmsCalibrationFrames >= 2)
		{
			CalibrateArms();
		}
		return;
	}

	ArmsKick = FMath::VInterpTo(ArmsKick, FVector::ZeroVector, DeltaSeconds, 14.f);
	const float Smooth = FMath::SmoothStep(0.f, 1.f, AimAlpha);

	// Hand pinning: these are third-person anims that drop the gun to the waist.
	// Offset the arms so the right hand stays where the idle pose had it.
	const FVector HandNow = Camera->GetComponentTransform().InverseTransformPosition(ArmsMesh->GetSocketLocation(WeaponHandSocket)) - ArmsMesh->GetRelativeLocation();
	const float PinWeight = GetWorld()->GetTimeSeconds() < ArmsOneShotUntil ? HandPinOneShot : HandPinLoop;
	HandPinOffset = FMath::VInterpTo(HandPinOffset, (HandRestCam - HandNow) * PinWeight, DeltaSeconds, 25.f);

	// Procedural reload dip / equip raise (used when no anim is assigned for them).
	const float Now = GetWorld()->GetTimeSeconds();
	FVector Procedural = FVector::ZeroVector;
	if (bReloading && !ArmsReloadAnim)
	{
		const float T = FMath::Clamp((Now - ReloadStartTime) / FMath::Max(ReloadTime, 0.1f), 0.f, 1.f);
		const float Dip = FMath::Sin(T * PI);
		Procedural += FVector(-5.f, -5.f, -9.f) * FMath::SmoothStep(0.f, 1.f, Dip);
	}
	if (!ArmsEquipAnim)
	{
		const float T = FMath::Clamp((Now - EquipStartTime) / 0.6f, 0.f, 1.f);
		Procedural += FVector(0.f, 4.f, -30.f) * (1.f - FMath::SmoothStep(0.f, 1.f, T));
	}
	if (!ArmsWalkAnim)
	{
		// Walking bob: figure-eight sway, stronger when sprinting, small while aiming.
		const float SpeedFrac = GetCharacterMovement()->IsMovingOnGround() ? FMath::Clamp(GetVelocity().Size2D() / FMath::Max(WalkSpeed, 1.f), 0.f, 1.6f) : 0.f;
		BobWeight = FMath::FInterpTo(BobWeight, SpeedFrac, DeltaSeconds, 8.f);
		BobPhase += DeltaSeconds * (6.f + 3.f * BobWeight);
		const float Amp = BobWeight * FMath::Lerp(1.f, 0.2f, Smooth);
		Procedural += FVector(0.f, FMath::Sin(BobPhase) * 1.2f, -FMath::Abs(FMath::Cos(BobPhase)) * 1.6f) * Amp;
	}

	ArmsMesh->SetRelativeLocation(FMath::Lerp(ArmsHipLocation, ArmsAimLocation, Smooth) + ArmsKick + HandPinOffset + Procedural);

	if (bDead || GetWorld()->GetTimeSeconds() < ArmsOneShotUntil)
	{
		return; // fire / reload / equip still playing
	}
	const float Speed = GetVelocity().Size2D();
	if (Speed > 50.f && GetCharacterMovement()->IsMovingOnGround() && ArmsWalkAnim && AimAlpha < 0.5f)
	{
		PlayArmsAnim(ArmsWalkAnim, true, FMath::Clamp(Speed / 350.f, 0.6f, 1.5f));
	}
	else
	{
		PlayArmsAnim(ArmsIdleAnim, true, 1.f);
	}
}

void ADefenseCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Aim-down-sights blend (same 0.5s / FOV 90 -> 65 feel as the original prototype).
	const bool bAimingNow = bWantsAim && !bReloading && !bDead;
	const float AimSpeed = AimBlendTime > KINDA_SMALL_NUMBER ? DeltaSeconds / AimBlendTime : 1.f;
	AimAlpha = FMath::Clamp(AimAlpha + (bAimingNow ? AimSpeed : -AimSpeed), 0.f, 1.f);
	const float Smooth = FMath::SmoothStep(0.f, 1.f, AimAlpha);
	Camera->SetFieldOfView(FMath::Lerp(HipFOV, AimFOV, Smooth));

	if (HasArms())
	{
		UpdateArms(DeltaSeconds);
	}
	else
	{
		FVector WeaponOffset = FMath::Lerp(WeaponHipOffset, WeaponAimOffset, Smooth);
		if (bReloading)
		{
			WeaponOffset += FVector(-6.f, 0.f, -14.f);
		}
		WeaponMesh->SetRelativeLocation(FMath::VInterpTo(WeaponMesh->GetRelativeLocation(), WeaponOffset, DeltaSeconds, 18.f));
	}

	// Automatic fire.
	if (bWantsFire && !bDead)
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now >= NextShotTime)
		{
			FireShot();
			NextShotTime = Now + 60.f / FMath::Max(RoundsPerMinute, 1.f);
		}
	}

	ShotHeat = FMath::Max(0.f, ShotHeat - DeltaSeconds * 3.f);

	if (MuzzleLightTime > 0.f)
	{
		MuzzleLightTime -= DeltaSeconds;
		MuzzleLight->SetIntensity(MuzzleLightTime > 0.f ? 6000.f : 0.f);
	}

	HitMarkerTime = FMath::Max(0.f, HitMarkerTime - DeltaSeconds);
	DamageFlash = FMath::Max(0.f, DamageFlash - DeltaSeconds * 1.5f);

	// Footsteps.
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	if (FootstepSound && Move->IsMovingOnGround())
	{
		FootstepDistance += GetVelocity().Size2D() * DeltaSeconds;
		const float Stride = bIsCrouched ? 200.f : 170.f;
		if (FootstepDistance >= Stride)
		{
			FootstepDistance = 0.f;
			UGameplayStatics::PlaySoundAtLocation(this, FootstepSound, GetActorLocation() - FVector(0, 0, 80.f), bIsCrouched ? 0.4f : 0.8f);
		}
	}
}

void ADefenseCharacter::Move(const FVector2D& Axis)
{
	if (bDead || !Controller)
	{
		return;
	}
	const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), Axis.X);

	// Sprint only while moving forward.
	if (bWantsSprint && Axis.Y <= 0.f)
	{
		bWantsSprint = false;
		UpdateMovementSpeed();
	}
}

void ADefenseCharacter::Look(const FVector2D& Axis)
{
	if (bDead)
	{
		return;
	}
	const float Scale = MouseSensitivity * FMath::Lerp(1.f, AimSensitivityScale, AimAlpha);
	AddControllerYawInput(Axis.X * Scale);
	AddControllerPitchInput(Axis.Y * Scale);
}

void ADefenseCharacter::StartFire()
{
	if (bDead)
	{
		return;
	}
	bWantsFire = true;
	if (bWantsSprint)
	{
		bWantsSprint = false;
		UpdateMovementSpeed();
	}
}

void ADefenseCharacter::StopFire()
{
	bWantsFire = false;
}

void ADefenseCharacter::StartAim()
{
	bWantsAim = true;
	bWantsSprint = false;
	UpdateMovementSpeed();
}

void ADefenseCharacter::StopAim()
{
	bWantsAim = false;
	UpdateMovementSpeed();
}

void ADefenseCharacter::StartSprint()
{
	if (bDead || bWantsAim)
	{
		return;
	}
	if (bIsCrouched)
	{
		UnCrouch();
	}
	bWantsSprint = true;
	UpdateMovementSpeed();
}

void ADefenseCharacter::StopSprint()
{
	bWantsSprint = false;
	UpdateMovementSpeed();
}

void ADefenseCharacter::ToggleCrouch()
{
	if (bDead)
	{
		return;
	}
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		bWantsSprint = false;
		UpdateMovementSpeed();
		Crouch();
	}
}

void ADefenseCharacter::UpdateMovementSpeed()
{
	float Speed = WalkSpeed;
	if (bWantsAim)
	{
		Speed = AimWalkSpeed;
	}
	else if (bWantsSprint)
	{
		Speed = SprintSpeed;
	}
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

float ADefenseCharacter::GetCurrentSpreadDegrees() const
{
	const float Base = FMath::Lerp(HipSpreadDegrees, AimSpreadDegrees, AimAlpha);
	const float MoveFactor = FMath::Clamp(GetVelocity().Size2D() / FMath::Max(WalkSpeed, 1.f), 0.f, 1.5f);
	const float AirFactor = GetCharacterMovement()->IsFalling() ? 2.f : 0.f;
	const float CrouchFactor = bIsCrouched ? 0.7f : 1.f;
	return (Base * (1.f + MoveFactor * (1.f - AimAlpha * 0.7f)) + ShotHeat + AirFactor) * CrouchFactor;
}

void ADefenseCharacter::FireShot()
{
	if (bReloading)
	{
		return;
	}
	if (AmmoInMag <= 0)
	{
		bWantsFire = false;
		if (DryFireSound)
		{
			UGameplayStatics::PlaySound2D(this, DryFireSound);
		}
		if (HasArms() && ArmsDryFireAnim && ReserveAmmo <= 0)
		{
			PlayArmsAnim(ArmsDryFireAnim, false, 1.f, true);
			ArmsOneShotUntil = GetWorld()->GetTimeSeconds() + ArmsDryFireAnim->GetPlayLength();
		}
		Reload();
		return;
	}

	--AmmoInMag;

	FVector EyeLoc;
	FRotator EyeRot;
	if (Controller)
	{
		Controller->GetPlayerViewPoint(EyeLoc, EyeRot);
	}
	else
	{
		EyeLoc = Camera->GetComponentLocation();
		EyeRot = Camera->GetComponentRotation();
	}

	const float HalfConeRad = FMath::DegreesToRadians(GetCurrentSpreadDegrees() * 0.5f);
	const FVector ShotDir = FMath::VRandCone(EyeRot.Vector(), HalfConeRad);
	const FVector TraceEnd = EyeLoc + ShotDir * Range;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DefenseRifle), true, this);
	Params.bReturnPhysicalMaterial = true;

	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, EyeLoc, TraceEnd, ECC_Visibility, Params))
	{
		if (AActor* HitActor = Hit.GetActor())
		{
			UGameplayStatics::ApplyPointDamage(HitActor, Damage, ShotDir, Hit, Controller, this, UDamageType::StaticClass());
		}

		if (ImpactEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ImpactEffect, Hit.ImpactPoint, Hit.ImpactNormal.Rotation());
		}
		if (ImpactDecal && !Cast<APawn>(Hit.GetActor()))
		{
			UGameplayStatics::SpawnDecalAtLocation(this, ImpactDecal, FVector(4.f, 6.f, 6.f), Hit.ImpactPoint, (-Hit.ImpactNormal).Rotation(), 15.f);
		}
	}

	// Feedback.
	USceneComponent* Muzzle = GetMuzzleComponent();
	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, Muzzle->GetComponentLocation());
	}
	if (MuzzleFlashEffect)
	{
		if (Muzzle->DoesSocketExist(MuzzleSocketName))
		{
			UNiagaraFunctionLibrary::SpawnSystemAttached(MuzzleFlashEffect, Muzzle, MuzzleSocketName, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
		}
		else
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, MuzzleFlashEffect, MuzzleLight->GetComponentLocation(), EyeRot);
		}
	}
	MuzzleLightTime = 0.04f;
	MuzzleLight->SetIntensity(6000.f);

	// Weapon kick and camera recoil.
	if (HasArms())
	{
		ArmsKick += FVector(-2.5f, 0.f, 0.4f) * FMath::Lerp(1.f, 0.5f, AimAlpha);
		if (ArmsFireAnim)
		{
			PlayArmsAnim(ArmsFireAnim, false, 1.f, true);
			ArmsOneShotUntil = GetWorld()->GetTimeSeconds() + ArmsFireAnim->GetPlayLength();
		}
	}
	else
	{
		WeaponMesh->AddRelativeLocation(FVector(-4.f, 0.f, 0.8f));
	}
	ShotHeat = FMath::Min(ShotHeat + 0.35f, 3.f);
	const float RecoilScale = FMath::Lerp(1.f, 0.6f, AimAlpha);
	AddControllerPitchInput(-RecoilPitch * RecoilScale);
	AddControllerYawInput(FMath::FRandRange(-0.15f, 0.15f) * RecoilScale);

	if (AmmoInMag == 0 && ReserveAmmo > 0)
	{
		Reload();
	}
}

void ADefenseCharacter::Reload()
{
	if (bDead || bReloading || AmmoInMag >= MagazineSize || ReserveAmmo <= 0)
	{
		return;
	}
	bReloading = true;
	ReloadStartTime = GetWorld()->GetTimeSeconds();
	if (ReloadSound)
	{
		UGameplayStatics::PlaySound2D(this, ReloadSound);
	}
	if (HasArms() && ArmsReloadAnim)
	{
		// Stretch the reload animation to the reload time.
		const float Rate = ArmsReloadAnim->GetPlayLength() / FMath::Max(ReloadTime, 0.1f);
		PlayArmsAnim(ArmsReloadAnim, false, Rate, true);
		ArmsOneShotUntil = GetWorld()->GetTimeSeconds() + ReloadTime;
	}
	GetWorldTimerManager().SetTimer(ReloadTimer, this, &ADefenseCharacter::FinishReload, ReloadTime, false);
}

void ADefenseCharacter::FinishReload()
{
	const int32 Needed = MagazineSize - AmmoInMag;
	const int32 Taken = FMath::Min(Needed, ReserveAmmo);
	AmmoInMag += Taken;
	ReserveAmmo -= Taken;
	bReloading = false;
}

void ADefenseCharacter::OnShotLanded(bool bHeadshot, bool bKilled)
{
	HitMarkerTime = 0.25f;
	bLastHitHead = bHeadshot;
	bLastHitKill = bKilled;

	USoundBase* Sound = bKilled ? KillConfirmSound : (bHeadshot ? HeadshotConfirmSound : HitConfirmSound);
	if (!Sound)
	{
		Sound = HitConfirmSound;
	}
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

void ADefenseCharacter::OnWaveStarted(int32 Wave)
{
	if (bDead)
	{
		return;
	}
	if (Wave > 1)
	{
		Health = FMath::Min(MaxHealth, Health + HealPerWave);
		ReserveAmmo += AmmoPerWave;
	}
}

float ADefenseCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Max(0.f, Health - Applied);
	DamageFlash = 1.f;
	if (HurtSound)
	{
		UGameplayStatics::PlaySound2D(this, HurtSound);
	}
	if (Health <= 0.f)
	{
		Die();
	}
	return Applied;
}

void ADefenseCharacter::Die()
{
	bDead = true;
	bWantsFire = false;
	bWantsAim = false;
	bWantsSprint = false;
	GetWorldTimerManager().ClearTimer(ReloadTimer);
	bReloading = false;
	GetCharacterMovement()->DisableMovement();
	WeaponMesh->SetVisibility(false, true);
	ArmsMesh->SetVisibility(false, true);

	if (ADefenseGameMode* GM = GetWorld()->GetAuthGameMode<ADefenseGameMode>())
	{
		GM->OnPlayerDied(this);
	}
}
