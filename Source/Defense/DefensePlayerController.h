#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DefensePlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/** 키 입력을 코드에서 생성 (입력 에셋 불필요) */
UCLASS()
class DEFENSE_API ADefensePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	bool IsGamePausedNow() const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> LookAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> CrouchAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> FireAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> AimAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> ReloadAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> PauseAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> RestartAction;
	UPROPERTY(EditDefaultsOnly, Category = "Input") TObjectPtr<UInputAction> QuitAction;

private:
	void BuildDefaultInput();
	class ADefenseCharacter* GetDefensePawn() const;

	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnJumpStarted();
	void OnJumpCompleted();
	void OnCrouch();
	void OnSprintStarted();
	void OnSprintCompleted();
	void OnFireStarted();
	void OnFireCompleted();
	void OnAimStarted();
	void OnAimCompleted();
	void OnReload();
	void OnPause();
	void OnRestart();
	void OnQuit();
};
