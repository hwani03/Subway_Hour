#include "DefenseHUD.h"

#include "CanvasItem.h"
#include "DefenseCharacter.h"
#include "DefenseGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FLinearColor White(1.f, 1.f, 1.f, 0.92f);
	const FLinearColor Dim(1.f, 1.f, 1.f, 0.55f);
	const FLinearColor Accent(1.f, 0.72f, 0.25f, 1.f);
	const FLinearColor Danger(0.95f, 0.22f, 0.18f, 1.f);
	const FLinearColor Panel(0.f, 0.f, 0.f, 0.45f);
}

void ADefenseHUD::DrawTextAt(const FString& Text, float X, float Y, UFont* Font, float Scale, const FLinearColor& Color, float AlignX)
{
	if (!Canvas)
	{
		return;
	}
	float W = 0.f, H = 0.f;
	Canvas->StrLen(Font, Text, W, H);
	FCanvasTextItem Item(FVector2D(X - W * Scale * AlignX, Y), FText::FromString(Text), Font, Color);
	Item.Scale = FVector2D(Scale, Scale);
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Canvas->DrawItem(Item);
}

void ADefenseHUD::DrawCenterMessage(const FString& Big, const FString& Small, const FLinearColor& Color)
{
	UFont* BF = BigFont ? BigFont.Get() : GEngine->GetLargeFont();
	UFont* SF = SmallFont ? SmallFont.Get() : GEngine->GetMediumFont();
	const float S = Canvas->ClipY / 1080.f;
	const float CX = Canvas->ClipX * 0.5f;
	const float Y = Canvas->ClipY * 0.3f;
	DrawTextAt(Big, CX, Y, BF, 2.6f * S, Color, 0.5f);
	if (!Small.IsEmpty())
	{
		DrawTextAt(Small, CX, Y + 80.f * S, SF, 1.3f * S, White, 0.5f);
	}
}

void ADefenseHUD::DrawCrosshair(const ADefenseCharacter* Player, float CX, float CY)
{
	const float S = Canvas->ClipY / 1080.f;

	if (CrosshairTexture)
	{
		const float Size = 32.f * S;
		DrawTexture(CrosshairTexture, CX - Size * 0.5f, CY - Size * 0.5f, Size, Size, 0, 0, 1, 1, White);
	}
	else if (Player->GetAimAlpha() < 0.95f)
	{
		// Gap grows with spread, so movement and spraying are visible.
		const float Gap = (6.f + Player->GetCurrentSpreadDegrees() * 9.f) * S;
		const float Len = 9.f * S;
		const FLinearColor C(1.f, 1.f, 1.f, 0.9f * (1.f - Player->GetAimAlpha()));
		DrawLine(CX - Gap - Len, CY, CX - Gap, CY, C, 2.f);
		DrawLine(CX + Gap, CY, CX + Gap + Len, CY, C, 2.f);
		DrawLine(CX, CY - Gap - Len, CX, CY - Gap, C, 2.f);
		DrawLine(CX, CY + Gap, CX, CY + Gap + Len, C, 2.f);
	}
	else
	{
		DrawRect(White, CX - 1.5f * S, CY - 1.5f * S, 3.f * S, 3.f * S);
	}

	// Hit marker.
	const float T = Player->GetHitMarkerTime();
	if (T > 0.f)
	{
		const FLinearColor C = Player->WasLastHitKill() ? Danger : (Player->WasLastHitHead() ? Accent : White);
		const float A = 7.f * S, B = 15.f * S;
		const float Thick = Player->WasLastHitKill() ? 3.f : 2.f;
		DrawLine(CX - B, CY - B, CX - A, CY - A, C, Thick);
		DrawLine(CX + A, CY - A, CX + B, CY - B, C, Thick);
		DrawLine(CX - B, CY + B, CX - A, CY + A, C, Thick);
		DrawLine(CX + A, CY + A, CX + B, CY + B, C, Thick);
	}
}

void ADefenseHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}

	const ADefenseCharacter* Player = Cast<ADefenseCharacter>(GetOwningPawn());
	const ADefenseGameMode* GM = GetWorld()->GetAuthGameMode<ADefenseGameMode>();
	if (!Player || !GM)
	{
		return;
	}

	UFont* SF = SmallFont ? SmallFont.Get() : GEngine->GetMediumFont();
	UFont* BF = BigFont ? BigFont.Get() : GEngine->GetLargeFont();
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float S = H / 1080.f;
	const float Margin = 40.f * S;

	// Damage flash.
	if (Player->GetDamageFlash() > 0.f)
	{
		DrawRect(FLinearColor(0.7f, 0.f, 0.f, 0.35f * Player->GetDamageFlash()), 0.f, 0.f, W, H);
	}

	if (!Player->IsDead())
	{
		DrawCrosshair(Player, W * 0.5f, H * 0.5f);
	}

	// ---- Health (bottom left) ----
	{
		const float BarW = 320.f * S, BarH = 14.f * S;
		const float X = Margin, Y = H - Margin - BarH;
		const float Frac = FMath::Clamp(Player->GetHealth() / FMath::Max(Player->GetMaxHealth(), 1.f), 0.f, 1.f);
		DrawRect(Panel, X - 4.f * S, Y - 4.f * S, BarW + 8.f * S, BarH + 8.f * S);
		DrawRect(Frac > 0.3f ? White : Danger, X, Y, BarW * Frac, BarH);
		DrawTextAt(FString::Printf(TEXT("HP %d"), FMath::CeilToInt(Player->GetHealth())), X, Y - 40.f * S, SF, 1.4f * S, White);
	}

	// ---- Ammo (bottom left, stacked above health) ----
	// The first-person rifle fills the bottom right (hip) and bottom centre (aim), so the far-left column is the only
	// corner that stays clear in every pose.
	{
		const FLinearColor AmmoColor = Player->GetAmmo() == 0 ? Danger : (Player->GetAmmo() <= 8 ? Accent : White);
		const FString AmmoText = FString::Printf(TEXT("%d"), Player->GetAmmo());
		const float AmmoScale = 2.2f * S;
		const float AmmoY = H - Margin - 190.f * S;
		float AmmoW = 0.f, AmmoH = 0.f;
		GetTextSize(AmmoText, AmmoW, AmmoH, BF, AmmoScale);
		DrawTextAt(AmmoText, Margin, AmmoY, BF, AmmoScale, AmmoColor);
		DrawTextAt(FString::Printf(TEXT("/ %d"), Player->GetReserveAmmo()), Margin + AmmoW + 12.f * S, AmmoY + AmmoH - 40.f * S, SF, 1.4f * S, Dim);
		if (Player->IsReloading())
		{
			DrawTextAt(TEXT("RELOADING"), Margin, AmmoY - 34.f * S, SF, 1.1f * S, Accent);
		}
		else if (Player->GetAmmo() == 0 && Player->GetReserveAmmo() == 0)
		{
			DrawTextAt(TEXT("NO AMMO"), Margin, AmmoY - 34.f * S, SF, 1.1f * S, Danger);
		}
	}

	// ---- Wave / score (top) ----
	{
		const FString WaveText = GM->GetWave() > 0 ? FString::Printf(TEXT("WAVE %d"), GM->GetWave()) : TEXT("GET READY");
		DrawTextAt(WaveText, W * 0.5f, Margin, BF, 1.4f * S, White, 0.5f);
		if (GM->GetWaveState() == EDefenseWaveState::InWave)
		{
			DrawTextAt(FString::Printf(TEXT("%d enemies left"), GM->GetEnemiesRemaining()), W * 0.5f, Margin + 50.f * S, SF, 1.1f * S, Dim, 0.5f);
		}
		DrawTextAt(FString::Printf(TEXT("SCORE %d"), GM->GetScore()), W - Margin, Margin, SF, 1.3f * S, White, 1.f);
		DrawTextAt(FString::Printf(TEXT("KILLS %d   BEST WAVE %d"), GM->GetKills(), GM->GetBestWave()), W - Margin, Margin + 34.f * S, SF, 1.0f * S, Dim, 1.f);
	}

	// ---- Center messages ----
	if (GM->GetWaveState() == EDefenseWaveState::GameOver)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), 0.f, 0.f, W, H);
		DrawCenterMessage(TEXT("YOU DIED"),
			FString::Printf(TEXT("Survived %d waves  -  Score %d  -  Enter: restart   F10: quit"), FMath::Max(0, GM->GetWave() - 1), GM->GetScore()),
			Danger);
	}
	else if (UGameplayStatics::IsGamePaused(this))
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), 0.f, 0.f, W, H);
		DrawCenterMessage(TEXT("PAUSED"), TEXT("P / Esc: resume   Enter: restart   F10: quit"), White);
	}
	else if (GM->GetWaveState() == EDefenseWaveState::Intermission)
	{
		const int32 Secs = FMath::CeilToInt(GM->GetIntermissionRemaining());
		const FString Big = GM->GetWave() == 0 ? TEXT("DEFENSE") : FString::Printf(TEXT("WAVE %d CLEARED"), GM->GetWave());
		DrawCenterMessage(Big, FString::Printf(TEXT("Next wave in %d"), Secs), Accent);
		if (GM->GetWave() == 0)
		{
			DrawTextAt(TEXT("WASD move   Mouse aim   LMB fire   RMB aim down sights   R reload   Shift sprint   C crouch   Space jump   P pause"),
				W * 0.5f, H * 0.3f + 130.f * S, SF, 0.95f * S, Dim, 0.5f);
		}
	}
	else if (GM->GetTimeSinceWaveStart() < 2.f)
	{
		DrawCenterMessage(FString::Printf(TEXT("WAVE %d"), GM->GetWave()), TEXT(""), Accent);
	}
}
