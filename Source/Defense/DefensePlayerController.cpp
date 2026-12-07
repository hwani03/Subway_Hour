#include "DefensePlayerController.h"

#include "DefenseCharacter.h"
#include "DefenseGameMode.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}
}

void ADefensePlayerController::BuildDefaultInput()
{
	if (!MoveAction)    MoveAction    = MakeAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	if (!LookAction)    LookAction    = MakeAction(this, TEXT("IA_Look"), EInputActionValueType::Axis2D);
	if (!JumpAction)    JumpAction    = MakeAction(this, TEXT("IA_Jump"), EInputActionValueType::Boolean);
	if (!CrouchAction)  CrouchAction  = MakeAction(this, TEXT("IA_Crouch"), EInputActionValueType::Boolean);
	if (!SprintAction)  SprintAction  = MakeAction(this, TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	if (!FireAction)    FireAction    = MakeAction(this, TEXT("IA_Fire"), EInputActionValueType::Boolean);
	if (!AimAction)     AimAction     = MakeAction(this, TEXT("IA_Aim"), EInputActionValueType::Boolean);
	if (!ReloadAction)  ReloadAction  = MakeAction(this, TEXT("IA_Reload"), EInputActionValueType::Boolean);
	if (!PauseAction)   PauseAction   = MakeAction(this, TEXT("IA_Pause"), EInputActionValueType::Boolean);
	if (!RestartAction) RestartAction = MakeAction(this, TEXT("IA_Restart"), EInputActionValueType::Boolean);
	if (!QuitAction)    QuitAction    = MakeAction(this, TEXT("IA_Quit"), EInputActionValueType::Boolean);

	// Let pause/restart/quit keep working while the game is paused.
	PauseAction->bTriggerWhenPaused = true;
	RestartAction->bTriggerWhenPaused = true;
	QuitAction->bTriggerWhenPaused = true;

	if (MappingContext)
	{
		return;
	}
	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Defense"));

	// WASD -> 2D axis (X = right, Y = forward).
	{
		FEnhancedActionKeyMapping& W = MappingContext->MapKey(MoveAction, EKeys::W);
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(this);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		W.Modifiers.Add(Swizzle);
	}
	{
		FEnhancedActionKeyMapping& S = MappingContext->MapKey(MoveAction, EKeys::S);
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(this);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		S.Modifiers.Add(Swizzle);
		S.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}
	MappingContext->MapKey(MoveAction, EKeys::D);
	{
		FEnhancedActionKeyMapping& A = MappingContext->MapKey(MoveAction, EKeys::A);
		A.Modifiers.Add(NewObject<UInputModifierNegate>(this));
	}

	// Mouse look; Y negated so moving the mouse up looks up.
	{
		FEnhancedActionKeyMapping& Mouse = MappingContext->MapKey(LookAction, EKeys::Mouse2D);
		UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(this);
		NegateY->bX = false;
		NegateY->bY = true;
		NegateY->bZ = false;
		Mouse.Modifiers.Add(NegateY);
	}

	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(CrouchAction, EKeys::C);
	MappingContext->MapKey(CrouchAction, EKeys::LeftControl);
	MappingContext->MapKey(SprintAction, EKeys::LeftShift);
	MappingContext->MapKey(FireAction, EKeys::LeftMouseButton);
	MappingContext->MapKey(AimAction, EKeys::RightMouseButton);
	MappingContext->MapKey(ReloadAction, EKeys::R);
	MappingContext->MapKey(PauseAction, EKeys::P);
	MappingContext->MapKey(PauseAction, EKeys::Escape);
	MappingContext->MapKey(RestartAction, EKeys::Enter);
	MappingContext->MapKey(QuitAction, EKeys::F10);
}

void ADefensePlayerController::BeginPlay()
{
	Super::BeginPlay();

	BuildDefaultInput();
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(MappingContext, 0);
	}

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void ADefensePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	BuildDefaultInput();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		UE_LOG(LogTemp, Error, TEXT("Defense: Enhanced Input is not the default input component. Check Config/DefaultInput.ini."));
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADefensePlayerController::OnMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ADefensePlayerController::OnLook);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnJumpStarted);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ADefensePlayerController::OnJumpCompleted);
	Input->BindAction(CrouchAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnCrouch);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnSprintStarted);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ADefensePlayerController::OnSprintCompleted);
	Input->BindAction(FireAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnFireStarted);
	Input->BindAction(FireAction, ETriggerEvent::Completed, this, &ADefensePlayerController::OnFireCompleted);
	Input->BindAction(AimAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnAimStarted);
	Input->BindAction(AimAction, ETriggerEvent::Completed, this, &ADefensePlayerController::OnAimCompleted);
	Input->BindAction(ReloadAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnReload);
	Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnPause);
	Input->BindAction(RestartAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnRestart);
	Input->BindAction(QuitAction, ETriggerEvent::Started, this, &ADefensePlayerController::OnQuit);
}

ADefenseCharacter* ADefensePlayerController::GetDefensePawn() const
{
	return Cast<ADefenseCharacter>(GetPawn());
}

bool ADefensePlayerController::IsGamePausedNow() const
{
	return UGameplayStatics::IsGamePaused(this);
}

void ADefensePlayerController::OnMove(const FInputActionValue& Value)
{
	if (ADefenseCharacter* C = GetDefensePawn()) C->Move(Value.Get<FVector2D>());
}

void ADefensePlayerController::OnLook(const FInputActionValue& Value)
{
	if (ADefenseCharacter* C = GetDefensePawn()) C->Look(Value.Get<FVector2D>());
}

void ADefensePlayerController::OnJumpStarted()
{
	if (ADefenseCharacter* C = GetDefensePawn())
	{
		if (!C->IsDead()) C->Jump();
	}
}

void ADefensePlayerController::OnJumpCompleted()
{
	if (ADefenseCharacter* C = GetDefensePawn()) C->StopJumping();
}

void ADefensePlayerController::OnCrouch()        { if (ADefenseCharacter* C = GetDefensePawn()) C->ToggleCrouch(); }
void ADefensePlayerController::OnSprintStarted() { if (ADefenseCharacter* C = GetDefensePawn()) C->StartSprint(); }
void ADefensePlayerController::OnSprintCompleted(){ if (ADefenseCharacter* C = GetDefensePawn()) C->StopSprint(); }
void ADefensePlayerController::OnFireStarted()   { if (ADefenseCharacter* C = GetDefensePawn()) C->StartFire(); }
void ADefensePlayerController::OnFireCompleted() { if (ADefenseCharacter* C = GetDefensePawn()) C->StopFire(); }
void ADefensePlayerController::OnAimStarted()    { if (ADefenseCharacter* C = GetDefensePawn()) C->StartAim(); }
void ADefensePlayerController::OnAimCompleted()  { if (ADefenseCharacter* C = GetDefensePawn()) C->StopAim(); }
void ADefensePlayerController::OnReload()        { if (ADefenseCharacter* C = GetDefensePawn()) C->Reload(); }

void ADefensePlayerController::OnPause()
{
	const ADefenseGameMode* GM = GetWorld()->GetAuthGameMode<ADefenseGameMode>();
	if (GM && GM->GetWaveState() == EDefenseWaveState::GameOver)
	{
		return;
	}
	SetPause(!IsGamePausedNow());
	if (ADefenseCharacter* C = GetDefensePawn())
	{
		C->StopFire();
	}
}

void ADefensePlayerController::OnRestart()
{
	ADefenseGameMode* GM = GetWorld()->GetAuthGameMode<ADefenseGameMode>();
	if (GM && (GM->GetWaveState() == EDefenseWaveState::GameOver || IsGamePausedNow()))
	{
		SetPause(false);
		GM->RestartGame();
	}
}

void ADefensePlayerController::OnQuit()
{
	if (IsGamePausedNow() || (GetDefensePawn() && GetDefensePawn()->IsDead()))
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
}
