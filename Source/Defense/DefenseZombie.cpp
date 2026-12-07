#include "DefenseZombie.h"

#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

ADefenseZombie::ADefenseZombie()
{
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> ZombieMesh(TEXT("/Game/ZombieFemale/Asset/Meshes/ZombieFemale_NurseOutfit.ZombieFemale_NurseOutfit"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/ZombieFemale/Asset/Animations/ANMS_ZombieFemaleIdle05.ANMS_ZombieFemaleIdle05"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/ZombieFemale/Asset/Animations/ANMS_ZombieFemaleWalk01Forward.ANMS_ZombieFemaleWalk01Forward"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Attack(TEXT("/Game/ZombieFemale/Asset/Animations/ANMS_ZombieFemaleAttackForward05.ANMS_ZombieFemaleAttackForward05"));

	GetCapsuleComponent()->InitCapsuleSize(34.f, 92.f);

	if (ZombieMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(ZombieMesh.Object);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	}
	if (Idle.Succeeded())   IdleAnim = Idle.Object;
	if (Walk.Succeeded())   WalkAnim = Walk.Object;
	if (Attack.Succeeded()) AttackAnim = Attack.Object;

	BaseHealth = 100.f;
	HealthPerWave = 20.f;
	BaseSpeed = 170.f;
	SpeedPerWave = 12.f;
	MaxSpeed = 320.f;
	BaseAttackDamage = 15.f;
	AttackDamagePerWave = 1.5f;
	AttackRange = 130.f;
	AttackInterval = 0.2f;     // the attack animation sets the real pace
	AttackAnimPlayRate = 1.6f; // ~2 s swing
	WalkAnimSpeed = 110.f;     // the walk sequence's root motion is near zero, so set by hand
	AttackHitFraction = 0.42f;
	HeadHeightFraction = 0.82f;

	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 300.f, 0.f);
}
