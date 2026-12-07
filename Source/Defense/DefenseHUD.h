#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DefenseHUD.generated.h"

class UFont;
class UTexture2D;

/** Canvas-drawn HUD, so the project runs with no widget assets. */
UCLASS()
class DEFENSE_API ADefenseHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	/** Optional fonts. Empty = engine defaults. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|HUD")
	TObjectPtr<UFont> SmallFont;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|HUD")
	TObjectPtr<UFont> BigFont;

	/** Optional crosshair texture; empty = drawn lines. */
	UPROPERTY(EditDefaultsOnly, Category = "Defense|HUD")
	TObjectPtr<UTexture2D> CrosshairTexture;

private:
	void DrawCrosshair(const class ADefenseCharacter* Player, float CX, float CY);
	void DrawTextAt(const FString& Text, float X, float Y, UFont* Font, float Scale, const FLinearColor& Color, float AlignX = 0.f);
	void DrawCenterMessage(const FString& Big, const FString& Small, const FLinearColor& Color);
};
