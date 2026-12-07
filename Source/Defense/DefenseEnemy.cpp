#include "DefenseEnemy.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DefenseCharacter.h"
#include "DefenseGameMode.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Navigation/PathFollowingComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimTypes.h"
#include "UObject/ConstructorHelpers.h"

ADefenseEnemy::ADefenseEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(GetCapsuleComponent());
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylinderMesh.Succeeded())
	{
		PlaceholderBody->SetStaticMesh(CylinderMesh.Object);
		PlaceholderBody->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
		PlaceholderBody->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.45f));
	}

	PlaceholderHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderHead"));
	PlaceholderHead->SetupAttachment(GetCapsuleComponent());
	PlaceholderHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereMesh.Succeeded())
	{
		PlaceholderHead->SetStaticMesh(SphereMesh.Object);
		PlaceholderHead->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
		PlaceholderHead->SetRelativeScale3D(FVector(0.42f));
	}

	// Line traces on Visibility must stop at the enemy.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 540.f, 0.f);
	Move->MaxWalkSpeed = BaseSpeed;
	Move->bUseRVOAvoidance = true;
	Move->AvoidanceConsiderationRadius = 200.f;
}

void ADefenseEnemy::BeginPlay()
{
	Super::BeginPlay();

	Health = BaseHealth;
	AttackDamage = BaseAttackDamage;
	NextAttackTime = GetWorld()->GetTimeSeconds() + 0.5f;

	const bool bHasRealMesh = GetMesh()->GetSkeletalMeshAsset() != nullptr;
	PlaceholderBody->SetVisibility(!bHasRealMesh);
	PlaceholderHead->SetVisibility(!bHasRealMesh);

	if (!bHasRealMesh)
	{
		if (UMaterialInterface* Base = PlaceholderBody->GetMaterial(0))
		{
			BodyMID = UMaterialInstanceDynamic::Create(Base, this);
			BodyMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.55f, 0.06f, 0.04f));
			PlaceholderBody->SetMaterial(0, BodyMID);
			PlaceholderHead->SetMaterial(0, BodyMID);
		}
	}

	if (UsesDirectAnimation())
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);

		// Measure how fast the walk cycle moves, so feet don't slide.
		if (WalkAnimSpeed <= 0.f && WalkAnim)
		{
			const double Length = WalkAnim->GetPlayLength();
			const FTransform Root = WalkAnim->ExtractRootMotionFromRange(0.0, Length, FAnimExtractContext());
			const double Dist = Root.GetTranslation().Size2D();
			WalkAnimSpeed = (Length > 0.0 && Dist > 10.0) ? float(Dist / Length) : 150.f;
			UE_LOG(LogTemp, Verbose, TEXT("Defense: %s walk cycle speed %.0f cm/s"), *GetName(), WalkAnimSpeed);
		}
		PlayLoop(IdleAnim ? IdleAnim.Get() : WalkAnim.Get(), 1.f);
		if (CurrentAnim)
		{
			// Desync crowds.
			GetMesh()->SetPosition(FMath::FRandRange(0.f, CurrentAnim->GetPlayLength()), false);
		}
	}
}

bool ADefenseEnemy::UsesDirectAnimation() const
{
	return GetMesh()->GetSkeletalMeshAsset() && !GetMesh()->GetAnimClass() && (IdleAnim || WalkAnim);
}

void ADefenseEnemy::PlayLoop(UAnimSequence* Anim, float Rate)
{
	if (!Anim)
	{
		return;
	}
	if (CurrentAnim != Anim)
	{
		CurrentAnim = Anim;
		GetMesh()->PlayAnimation(Anim, true);
	}
	GetMesh()->SetPlayRate(Rate);
}

void ADefenseEnemy::UpdateAnimation()
{
	if (!UsesDirectAnimation() || bDead)
	{
		return;
	}
	if (GetWorld()->GetTimeSeconds() < AttackEndTime)
	{
		return; // Attack animation is playing.
	}
	const float Speed = GetVelocity().Size2D();
	if (Speed > 20.f && WalkAnim)
	{
		PlayLoop(WalkAnim, FMath::Clamp(Speed / FMath::Max(WalkAnimSpeed, 1.f), 0.5f, 2.5f));
	}
	else
	{
		PlayLoop(IdleAnim ? IdleAnim.Get() : WalkAnim.Get(), IdleAnim ? 1.f : 0.f);
	}
}

void ADefenseEnemy::ApplyWaveScaling(int32 Wave)
{
	const int32 Steps = FMath::Max(0, Wave - 1);
	Health = BaseHealth + HealthPerWave * Steps;
	AttackDamage = BaseAttackDamage + AttackDamagePerWave * Steps;
	GetCharacterMovement()->MaxWalkSpeed = FMath::Min(MaxSpeed, BaseSpeed + SpeedPerWave * Steps) * FMath::FRandRange(0.9f, 1.1f);
}

void ADefenseEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDead)
	{
		return;
	}

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const ADefenseCharacter* PlayerChar = Cast<ADefenseCharacter>(Player);
	if (!Player || (PlayerChar && PlayerChar->IsDead()))
	{
		if (AAIController* AI = Cast<AAIController>(GetController()))
		{
			AI->StopMovement();
		}
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const float Dist = ToPlayer.Size2D();
	const FRotator Face(0.f, ToPlayer.Rotation().Yaw, 0.f);

	// Mid-swing: stand still, keep facing the target, land the hit on time.
	if (Now < AttackEndTime)
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Face, DeltaSeconds, 6.f));
		if (bAttackPending && Now >= AttackHitTime)
		{
			bAttackPending = false;
			LandAttack();
		}
		return;
	}

	if (Dist <= AttackRange)
	{
		// Face the player and swing.
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Face, DeltaSeconds, 10.f));
		TryAttack(Player);
		UpdateAnimation();
		return;
	}

	AAIController* AI = Cast<AAIController>(GetController());

	// Stuck check: if we haven't closed in for a while, push straight at the player briefly.
	if (Now >= ProgressCheckTime)
	{
		if (ProgressDist - Dist < 60.f && ProgressCheckTime > 0.f)
		{
			DirectChaseUntil = Now + 2.f;
			if (AI)
			{
				AI->StopMovement();
			}
			UE_LOG(LogTemp, Verbose, TEXT("Defense: %s stuck at %s (%.0f from player), pushing directly"), *GetName(), *GetActorLocation().ToCompactString(), Dist);
		}
		ProgressDist = Dist;
		ProgressCheckTime = Now + 3.f;
	}
	const bool bDirect = bUseDirectChase || !AI || Now < DirectChaseUntil;

	if (AI && !bDirect && Now >= NextRepathTime)
	{
		NextRepathTime = Now + 0.4f;
		const EPathFollowingRequestResult::Type Result = AI->MoveToActor(Player, AttackRange * 0.6f, true, true, true);
		if (Result == EPathFollowingRequestResult::Failed)
		{
			bUseDirectChase = true; // No nav mesh: fall back to walking straight at the player.
			UE_LOG(LogTemp, Log, TEXT("Defense: %s has no path, chasing directly"), *GetName());
		}
	}

	if (bDirect)
	{
		AddMovementInput(ToPlayer.GetSafeNormal2D(), 1.f);
	}
	UpdateAnimation();
}

void ADefenseEnemy::LandAttack()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}
	// The player can dodge by backing off during the wind-up.
	if (FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= AttackRange * 1.4f)
	{
		UGameplayStatics::ApplyDamage(Player, AttackDamage, GetController(), this, UDamageType::StaticClass());
		UE_LOG(LogTemp, Verbose, TEXT("Defense: %s hit the player for %.0f"), *GetName(), AttackDamage);
	}
}

void ADefenseEnemy::TryAttack(APawn* Target)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < NextAttackTime)
	{
		return;
	}
	NextAttackTime = Now + AttackInterval;

	if (AttackSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AttackSound, GetActorLocation());
	}

	// Timed swing using the attack sequence: wind-up, hit, recover.
	if (UsesDirectAnimation() && AttackAnim)
	{
		if (AAIController* AI = Cast<AAIController>(GetController()))
		{
			AI->StopMovement();
		}
		const float Rate = FMath::Max(AttackAnimPlayRate, 0.1f);
		const float Duration = AttackAnim->GetPlayLength() / Rate;
		CurrentAnim = AttackAnim;
		GetMesh()->PlayAnimation(AttackAnim, false);
		GetMesh()->SetPlayRate(Rate);
		AttackEndTime = Now + Duration;
		AttackHitTime = Now + Duration * FMath::Clamp(AttackHitFraction, 0.f, 1.f);
		bAttackPending = true;
		NextAttackTime = FMath::Max(NextAttackTime, AttackEndTime);
		return;
	}

	if (AttackMontage)
	{
		PlayAnimMontage(AttackMontage);
	}
	UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());
	UE_LOG(LogTemp, Verbose, TEXT("Defense: %s hit the player for %.0f"), *GetName(), AttackDamage);
}

bool ADefenseEnemy::IsHeadshot(const FDamageEvent& DamageEvent) const
{
	if (!DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		return false;
	}
	const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(DamageEvent);

	// Real skeleton: trust the bone name.
	if (Point.HitInfo.BoneName != NAME_None)
	{
		const FString Bone = Point.HitInfo.BoneName.ToString().ToLower();
		if (Bone.Contains(TEXT("head")) || Bone.Contains(TEXT("neck")))
		{
			return true;
		}
	}

	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Bottom = GetActorLocation().Z - HalfHeight;
	const float HeadLine = Bottom + HalfHeight * 2.f * HeadHeightFraction;
	return Point.HitInfo.ImpactPoint.Z >= HeadLine;
}

float ADefenseEnemy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	const bool bHead = IsHeadshot(DamageEvent);
	const float Scaled = DamageAmount * (bHead ? HeadshotMultiplier : 1.f);
	const float Applied = Super::TakeDamage(Scaled, DamageEvent, EventInstigator, DamageCauser);
	Health -= Applied;

	if (BodyMID)
	{
		BodyMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.4f, 0.2f));
		FTimerHandle Flash;
		TWeakObjectPtr<UMaterialInstanceDynamic> WeakMID = BodyMID;
		GetWorldTimerManager().SetTimer(Flash, [WeakMID]()
		{
			if (WeakMID.IsValid())
			{
				WeakMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.55f, 0.06f, 0.04f));
			}
		}, 0.08f, false);
	}

	const bool bKilled = Health <= 0.f;
	if (ADefenseCharacter* Shooter = Cast<ADefenseCharacter>(DamageCauser))
	{
		Shooter->OnShotLanded(bHead, bKilled);
	}

	if (bKilled)
	{
		Die(EventInstigator, bHead);
	}
	else
	{
		// Getting shot makes it re-path toward you right away.
		NextRepathTime = 0.f;
	}
	return Applied;
}

void ADefenseEnemy::Die(AController* Killer, bool bHeadshot)
{
	bDead = true;
	bAttackPending = false;
	AttackEndTime = 0.f;

	if (ADefenseGameMode* GM = GetWorld()->GetAuthGameMode<ADefenseGameMode>())
	{
		GM->OnEnemyKilled(this, bHeadshot ? ScoreValue * 2 : ScoreValue);
	}

	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
	}

	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	DetachFromControllerPendingDestroy();

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (GetMesh()->GetSkeletalMeshAsset())
	{
		if (DeathMontage)
		{
			PlayAnimMontage(DeathMontage);
		}
		else if (GetMesh()->GetPhysicsAsset())
		{
			GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
			GetMesh()->SetSimulatePhysics(true);
		}
	}
	else
	{
		// Placeholder: tip over and grey out.
		SetActorRotation(GetActorRotation() + FRotator(0.f, 0.f, 80.f));
		SetActorLocation(GetActorLocation() - FVector(0.f, 0.f, 50.f));
		if (BodyMID)
		{
			BodyMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.08f, 0.08f, 0.08f));
		}
	}

	SetLifeSpan(4.f);
}
