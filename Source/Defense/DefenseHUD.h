#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DefenseHUD.generated.h"

class UFont;
class UTexture2D;

/** 캔버스 HUD */
UCLASS()
class DEFENSE_API ADefenseHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	/** 폰트 (비우면 기본 폰트) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|HUD")
	TObjectPtr<UFont> SmallFont;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|HUD")
	TObjectPtr<UFont> BigFont;

	/** 조준선 텍스처 (비우면 선으로 그림) */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|HUD")
	TObjectPtr<UTexture2D> CrosshairTexture;

private:
	void DrawCrosshair(const class ADefenseCharacter* Player, float CX, float CY);
	void DrawTextAt(const FString& Text, float X, float Y, UFont* Font, float Scale, const FLinearColor& Color, float AlignX = 0.f);
	void DrawCenterMessage(const FString& Big, const FString& Small, const FLinearColor& Color);
};
