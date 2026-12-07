#include "DefenseGameMode.h"

#include "DefenseCharacter.h"
#include "DefenseEnemy.h"
#include "DefenseHUD.h"
#include "DefensePlayerController.h"
#include "DefenseSaveGame.h"
#include "DefenseSpawnPoint.h"
#include "DefenseZombie.h"
#include "Camera/CameraActor.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"

ADefenseGameMode::ADefenseGameMode()
{
	PrimaryActorTick.bCanEverTick = true;

	DefaultPawnClass = ADefenseCharacter::StaticClass();
	PlayerControllerClass = ADefensePlayerController::StaticClass();
	HUDClass = ADefenseHUD::StaticClass();
	EnemyClass = ADefenseZombie::StaticClass();
}

void ADefenseGameMode::RunMapProbe()
{
	// Development aid (-DefenseProbe): reports floor heights under every camera
	// in the level and where the player ended up, to help lay out new maps.
	for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
	{
		const FVector Loc = It->GetActorLocation();
		FHitResult Down, Up;
		const bool bDown = GetWorld()->LineTraceSingleByChannel(Down, Loc, Loc - FVector(0, 0, 3000), ECC_Visibility);
		const bool bUp = GetWorld()->LineTraceSingleByChannel(Up, Loc, Loc + FVector(0, 0, 3000), ECC_Visibility);
		FNavLocation Nav;
		const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		const bool bOnNav = bDown && NavSys && NavSys->ProjectPointToNavigation(Down.ImpactPoint, Nav, FVector(100, 100, 200));
		UE_LOG(LogTemp, Display, TEXT("DefenseProbe %s cam=%s floor=%s ceil=%.0f nav=%d"),
			*It->GetActorNameOrLabel(), *Loc.ToCompactString(),
			bDown ? *Down.ImpactPoint.ToCompactString() : TEXT("none"),
			bUp ? Up.ImpactPoint.Z : -1.f, bOnNav ? 1 : 0);
	}
	if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		int32 Reachable = 0, Total = 0;
		for (TActorIterator<ADefenseSpawnPoint> It(GetWorld()); It; ++It)
		{
			const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), It->GetActorLocation(), P->GetActorLocation());
			const bool bOk = Path && Path->IsValid() && !Path->IsPartial();
			++Total;
			Reachable += bOk ? 1 : 0;
			UE_LOG(LogTemp, Display, TEXT("DefenseProbe spawn %s at %s reachable=%d"), *It->GetActorNameOrLabel(), *It->GetActorLocation().ToCompactString(), bOk ? 1 : 0);
		}
		UE_LOG(LogTemp, Display, TEXT("DefenseProbe player=%s reachable spawns %d/%d"), *P->GetActorLocation().ToCompactString(), Reachable, Total);
	}
}

void ADefenseGameMode::BeginPlay()
{
	Super::BeginPlay();

	BestWave = UDefenseSaveGame::LoadBestWave();
	WaveState = EDefenseWaveState::Intermission;
	IntermissionRemaining = FirstIntermission;

	if (FParse::Param(FCommandLine::Get(), TEXT("DefenseProbe")))
	{
		FTimerHandle Probe;
		GetWorldTimerManager().SetTimer(Probe, this, &ADefenseGameMode::RunMapProbe, 20.f, false);
	}

	// Development aid (-DefenseViewShot): screenshots of the first-person view at hip,
	// aiming, firing and reloading.
	if (FParse::Param(FCommandLine::Get(), TEXT("DefenseViewShot")))
	{
		FTimerHandle View;
		GetWorldTimerManager().SetTimer(View, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
			ADefenseCharacter* C = PC ? Cast<ADefenseCharacter>(PC->GetPawn()) : nullptr;
			if (!C)
			{
				return;
			}
			C->SetCanBeDamaged(false);
			const int32 Step = ViewShotStep++;
			auto Shot = [&](const TCHAR* Name)
			{
				PC->ConsoleCommand(TEXT("HighResShot 1"));
				UE_LOG(LogTemp, Display, TEXT("DefenseViewShot %s"), Name);
			};
			switch (Step)
			{
			case 8:  Shot(TEXT("hip")); break;
			case 9:  C->StartAim(); break;
			case 12: Shot(TEXT("aim")); break;
			case 13: C->StartFire(); break;
			case 14: Shot(TEXT("aim-fire")); C->StopFire(); break;
			case 15: C->StopAim(); C->StartFire(); break;
			case 16: Shot(TEXT("hip-fire")); C->StopFire(); break;
			case 17: C->Reload(); break;
			case 18: Shot(TEXT("reload")); break;
			default: break;
			}
		}), 0.5f, true);
	}

	// Development aid (-DefenseShot): invulnerable player turns to face the nearest
	// zombie once it is close and takes screenshots (Saved/Screenshots).
	if (FParse::Param(FCommandLine::Get(), TEXT("DefenseShot")))
	{
		FTimerHandle Shot;
		GetWorldTimerManager().SetTimer(Shot, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
			APawn* P = PC ? PC->GetPawn() : nullptr;
			if (!P)
			{
				return;
			}
			P->SetCanBeDamaged(false);
			const ADefenseEnemy* Nearest = nullptr;
			float Best = 900.f;
			for (TActorIterator<ADefenseEnemy> It(GetWorld()); It; ++It)
			{
				const float D = FVector::Dist(It->GetActorLocation(), P->GetActorLocation());
				if (!It->IsDead() && D < Best)
				{
					Best = D;
					Nearest = *It;
				}
			}
			if (Nearest && ShotsTaken < 3)
			{
				FVector Eye;
				FRotator EyeRot;
				P->GetActorEyesViewPoint(Eye, EyeRot);
				PC->SetControlRotation((Nearest->GetActorLocation() + FVector(0, 0, 20.f) - Eye).Rotation());
				if (++ShotDelay % 2 == 0)
				{
					PC->ConsoleCommand(TEXT("HighResShot 1"));
					UE_LOG(LogTemp, Display, TEXT("DefenseShot %d at distance %.0f"), ShotsTaken, Best);
					++ShotsTaken;
				}
			}
		}), 0.7f, true);
	}

	// Presentation aid (-DefensePptShot): scripted screenshots for slides.
	if (FParse::Param(FCommandLine::Get(), TEXT("DefensePptShot")))
	{
		FTimerHandle Ppt;
		GetWorldTimerManager().SetTimer(Ppt, this, &ADefenseGameMode::RunPptShot, 0.25f, true);
	}

	if (Music)
	{
		UGameplayStatics::SpawnSound2D(this, Music, 0.5f, 1.f, 0.f, nullptr, true, false);
	}
}

void ADefenseGameMode::PptShot(const FString& Name)
{
	// Hard cap: a slide deck needs about ten pictures, never more.
	constexpr int32 MaxPptShots = 10;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PC && PptShotCount >= MaxPptShots)
	{
		UE_LOG(LogTemp, Display, TEXT("DefensePptShot cap reached, quitting"));
		PptPhase = 6;
		PC->ConsoleCommand(TEXT("quit"));
		return;
	}
	if (PC)
	{
		const FString File = FString::Printf(TEXT("Ppt_%02d_%s"), ++PptShotCount, *Name);
		PC->ConsoleCommand(FString::Printf(TEXT("HighResShot 1 filename=%s"), *File));
		UE_LOG(LogTemp, Display, TEXT("DefensePptShot %s"), *File);
	}
}

void ADefenseGameMode::RunPptShot()
{
	constexpr float Dt = 0.25f;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	ADefenseCharacter* C = PC ? Cast<ADefenseCharacter>(PC->GetPawn()) : nullptr;
	if (!C)
	{
		return;
	}
	C->SetCanBeDamaged(false);
	PptTimer += Dt;

	auto SetHUDVisible = [PC](bool bVisible)
	{
		if (PC->MyHUD)
		{
			PC->MyHUD->bShowHUD = bVisible;
		}
	};

	FVector Eye;
	FRotator EyeRot;
	C->GetActorEyesViewPoint(Eye, EyeRot);
	auto IsVisible = [&](const ADefenseEnemy* E)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DefensePptLOS), false, C);
		FHitResult Hit;
		const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Eye, E->GetActorLocation() + FVector(0, 0, 40.f), ECC_Visibility, Params);
		return !bHit || Hit.GetActor() == E;
	};
	auto FindTarget = [&](float MaxDist, bool bNeedVisible) -> ADefenseEnemy*
	{
		ADefenseEnemy* Best = nullptr;
		float BestDist = MaxDist;
		for (TActorIterator<ADefenseEnemy> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), Eye);
			if (!It->IsDead() && D < BestDist && (!bNeedVisible || IsVisible(*It)))
			{
				BestDist = D;
				Best = *It;
			}
		}
		return Best;
	};
	auto Face = [&](const ADefenseEnemy* E, float Height)
	{
		PC->SetControlRotation((E->GetActorLocation() + FVector(0, 0, Height) - Eye).Rotation());
	};

	switch (PptPhase)
	{
	case 0: // Warm up (shaders, streaming, exposure) while the first intermission is held open.
		IntermissionRemaining = FMath::Max(IntermissionRemaining, 5.f);
		if (PptTimer >= 6.f)
		{
			for (TActorIterator<ACameraActor> It(GetWorld()); It && PptCameras.Num() < 3; ++It)
			{
				PptCameras.Add(*It);
			}
			UE_LOG(LogTemp, Display, TEXT("DefensePptShot %d level cameras"), PptCameras.Num());
			PptPhase = 1;
			PptIndex = 0;
			PptSub = 0;
			PptTimer = 0.f;
		}
		break;

	case 1: // Backgrounds: level cameras (or the player's view turned around) with the HUD hidden.
	{
		IntermissionRemaining = FMath::Max(IntermissionRemaining, 5.f);
		const int32 Count = PptCameras.Num() > 0 ? PptCameras.Num() : 3;
		if (PptIndex >= Count)
		{
			PC->SetViewTarget(C);
			SetHUDVisible(true);
			PptPhase = 2;
			PptTimer = 0.f;
			break;
		}
		if (PptSub == 0)
		{
			SetHUDVisible(false);
			if (PptCameras.Num() > 0)
			{
				if (AActor* Cam = PptCameras[PptIndex].Get())
				{
					PC->SetViewTarget(Cam);
				}
			}
			else
			{
				PC->SetControlRotation(FRotator(-4.f, EyeRot.Yaw + 120.f, 0.f));
			}
			PptSub = 1;
			PptTimer = 0.f;
		}
		else if (PptTimer >= 3.f)
		{
			PptShot(FString::Printf(TEXT("background_%d"), PptIndex + 1));
			++PptIndex;
			PptSub = 0;
		}
		break;
	}

	case 2: // Title screen ("DEFENSE / Next wave in"), then let the wave start.
		if (PptTimer >= 2.5f && PptSub != 2)
		{
			PptShot(TEXT("title"));
			PptSub = 2;
		}
		else if (PptSub == 2 && PptTimer >= 3.f)
		{
			IntermissionRemaining = 1.f;
			PptPhase = 3;
			PptSub = 0;
			PptTimer = 0.f;
		}
		else if (PptSub != 2)
		{
			IntermissionRemaining = FMath::Max(IntermissionRemaining, 3.f);
		}
		break;

	case 3: // Zombie appearing: face the nearest visible zombie, shoot it far, then close.
	{
		if (WaveState != EDefenseWaveState::InWave)
		{
			break;
		}
		ADefenseEnemy* T = FindTarget(2600.f, true);
		if (T)
		{
			Face(T, 30.f);
			const float D = FVector::Dist(T->GetActorLocation(), Eye);
			if (PptSub == 0 && D < 1800.f)
			{
				PptSub = 1; // wait one tick so the turn has rendered
			}
			else if (PptSub == 1)
			{
				PptShot(TEXT("zombie_far"));
				PptSub = 2;
			}
			else if (PptSub == 2 && D < 650.f)
			{
				PptShot(TEXT("zombie_near"));
				PptSub = 3;
			}
			else if (PptSub == 3)
			{
				PptPhase = 4;
				PptSub = 0;
				PptIndex = 0;
				PptTimer = 0.f;
				PptKillsSeen = Kills;
			}
		}
		if (PptTimer > 60.f)
		{
			SetHUDVisible(true);
			PptPhase = 4;
			PptSub = 0;
			PptIndex = 0;
			PptTimer = 0.f;
			PptKillsSeen = Kills;
		}
		break;
	}

	case 4: // Combat: aim at the head of the nearest visible zombie and fire until the wave is clear.
	{
		if (WaveState == EDefenseWaveState::Intermission && Wave >= 1)
		{
			C->StopFire();
			C->StopAim();
			if (PptTarget.IsValid())
			{
				Face(PptTarget.Get(), -20.f);
			}
			PptPhase = 5;
			PptTimer = 0.f;
			break;
		}
		if (C->GetAmmo() == 0)
		{
			C->Reload();
		}
		if (PptKillShots < 1 && Kills > PptKillsSeen)
		{
			PptShot(FString::Printf(TEXT("fight_kill_%d"), PptKillShots + 1));
			++PptKillShots;
		}
		PptKillsSeen = Kills;

		ADefenseEnemy* T = FindTarget(3000.f, true);
		if (!T)
		{
			if (PptIndex == 1)
			{
				C->StopFire();
				PptIndex = 0;
			}
			break;
		}
		PptTarget = T;
		Face(T, 62.f);
		// PptSub: 0 aim, 1 aimed-fire shot taken, 2 switched to hip, 3 hip-fire shot taken.
		if (PptSub == 0)
		{
			C->StartAim();
			PptSub = 1;
			PptTimer = 0.f;
		}
		if (PptIndex == 0 && PptTimer >= 0.6f)
		{
			C->StartFire();
			PptIndex = 1;
		}
		if (PptSub == 1 && PptIndex == 1 && PptTimer >= 1.1f)
		{
			PptShot(TEXT("fight_aim"));
			PptSub = 2;
		}
		else if (PptSub == 2 && PptTimer >= 2.5f)
		{
			C->StopAim();
			PptSub = 3;
		}
		else if (PptSub == 3 && PptTimer >= 3.5f)
		{
			PptShot(TEXT("fight_hip"));
			PptSub = 4;
		}
		if (PptTimer > 150.f)
		{
			PptPhase = 5;
			PptTimer = 0.f;
		}
		break;
	}

	case 5: // Wave cleared message (one shot), then quit.
		if (PptSub < 9 && PptTimer >= 1.25f)
		{
			PptShot(TEXT("clear"));
			PptSub = 11;
		}
		else if (PptSub == 11 && PptTimer >= 3.f)
		{
			UE_LOG(LogTemp, Display, TEXT("DefensePptShot done"));
			PC->ConsoleCommand(TEXT("quit"));
			PptPhase = 6;
		}
		break;

	default:
		break;
	}
}

void ADefenseGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	switch (WaveState)
	{
	case EDefenseWaveState::Intermission:
		IntermissionRemaining -= DeltaSeconds;
		if (IntermissionRemaining <= 0.f)
		{
			StartNextWave();
		}
		break;

	case EDefenseWaveState::InWave:
	{
		TimeSinceWaveStart += DeltaSeconds;
		const int32 MaxAlive = BaseMaxAlive + Wave;
		const float Now = GetWorld()->GetTimeSeconds();

		// Recount living enemies once a second so a wave can't stall if one fell out of the world.
		if (Now >= NextRecountTime)
		{
			NextRecountTime = Now + 1.f;
			int32 Living = 0;
			for (TActorIterator<ADefenseEnemy> It(GetWorld()); It; ++It)
			{
				if (!It->IsDead())
				{
					++Living;
				}
			}
			EnemiesAlive = Living;
			if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0))
			{
				float Closest = TNumericLimits<float>::Max();
				FVector ClosestLoc = FVector::ZeroVector;
				for (TActorIterator<ADefenseEnemy> It(GetWorld()); It; ++It)
				{
					const float D = FVector::Dist(It->GetActorLocation(), P->GetActorLocation());
					if (D < Closest)
					{
						Closest = D;
						ClosestLoc = It->GetActorLocation();
					}
				}
				UE_LOG(LogTemp, Verbose, TEXT("Defense: %d alive, closest %.0f at %s, player at %s"), Living, Closest, *ClosestLoc.ToCompactString(), *P->GetActorLocation().ToCompactString());
			}
			if (EnemiesAlive == 0 && EnemiesToSpawn == 0)
			{
				WaveState = EDefenseWaveState::Intermission;
				IntermissionRemaining = Intermission;
				break;
			}
		}

		if (EnemiesToSpawn > 0 && EnemiesAlive < MaxAlive && Now >= NextSpawnTime)
		{
			if (SpawnEnemy())
			{
				--EnemiesToSpawn;
				++EnemiesAlive;
			}
			NextSpawnTime = Now + FMath::Max(0.35f, 1.4f - 0.08f * Wave);
		}
		break;
	}

	case EDefenseWaveState::GameOver:
	default:
		break;
	}
}

void ADefenseGameMode::StartNextWave()
{
	++Wave;
	WaveState = EDefenseWaveState::InWave;
	TimeSinceWaveStart = 0.f;
	EnemiesToSpawn = BaseEnemiesPerWave + ExtraEnemiesPerWave * (Wave - 1);
	NextSpawnTime = 0.f;
	UE_LOG(LogTemp, Log, TEXT("Defense: wave %d started (%d enemies)"), Wave, EnemiesToSpawn);

	if (ADefenseCharacter* Player = Cast<ADefenseCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Player->OnWaveStarted(Wave);
	}
	if (WaveStartSound)
	{
		UGameplayStatics::PlaySound2D(this, WaveStartSound);
	}
}

bool ADefenseGameMode::SpawnEnemy()
{
	FVector Location;
	if (!EnemyClass || !FindSpawnLocation(Location))
	{
		return false;
	}

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const FRotator Facing = Player ? (Player->GetActorLocation() - Location).Rotation() : FRotator::ZeroRotator;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

	ADefenseEnemy* Enemy = GetWorld()->SpawnActor<ADefenseEnemy>(EnemyClass, Location + FVector(0.f, 0.f, 100.f), FRotator(0.f, Facing.Yaw, 0.f), Params);
	if (!Enemy)
	{
		return false;
	}
	Enemy->ApplyWaveScaling(Wave);
	UE_LOG(LogTemp, Verbose, TEXT("Defense: spawned enemy at %s"), *Location.ToString());
	return true;
}

bool ADefenseGameMode::FindSpawnLocation(FVector& OutLocation) const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector PlayerLoc = Player ? Player->GetActorLocation() : FVector::ZeroVector;

	// 1) Spawn points placed in the level. On big maps only the ones around the player
	//    are used, and points the player can't see are preferred.
	FVector EyeLoc = PlayerLoc;
	if (Player)
	{
		FRotator EyeRot;
		Player->GetActorEyesViewPoint(EyeLoc, EyeRot);
	}
	auto IsHidden = [&](const FVector& Point)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DefenseSpawnLOS), false, Player);
		return GetWorld()->LineTraceTestByChannel(EyeLoc, Point + FVector(0, 0, 120.f), ECC_Visibility, Params);
	};

	// Only use points a zombie can actually walk from (full nav path to the player).
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const bool bHasNav = Nav && Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) != nullptr;
	auto IsReachable = [&](const FVector& Point)
	{
		if (!bHasNav)
		{
			return true;
		}
		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), Point, PlayerLoc);
		return Path && Path->IsValid() && !Path->IsPartial();
	};

	TArray<const ADefenseSpawnPoint*> InRangeHidden, InRange, Beyond, Any;
	for (TActorIterator<ADefenseSpawnPoint> It(GetWorld()); It; ++It)
	{
		Any.Add(*It);
		const float Dist = FVector::Dist(It->GetActorLocation(), PlayerLoc);
		if (Dist < MinSpawnDistance * 0.5f)
		{
			continue;
		}
		if (Dist <= MaxSpawnDistance * 1.5f)
		{
			if (!IsReachable(It->GetActorLocation()))
			{
				continue;
			}
			InRange.Add(*It);
			if (IsHidden(It->GetActorLocation()))
			{
				InRangeHidden.Add(*It);
			}
		}
		else
		{
			Beyond.Add(*It);
		}
	}

	auto PickPoint = [&](const TArray<const ADefenseSpawnPoint*>& Pool)
	{
		const ADefenseSpawnPoint* Point = Pool[FMath::RandRange(0, Pool.Num() - 1)];
		OutLocation = Point->GetActorLocation() + FVector(FMath::FRandRange(-80.f, 80.f), FMath::FRandRange(-80.f, 80.f), 0.f);
		return true;
	};
	if (InRangeHidden.Num() > 0)
	{
		return PickPoint(InRangeHidden);
	}
	if (InRange.Num() > 0)
	{
		return PickPoint(InRange);
	}

	// 2) Random nav point that is reachable from the player, out of sight if possible.
	if (bHasNav)
	{
		FVector Fallback = FVector::ZeroVector;
		bool bHaveFallback = false;
		for (int32 Attempt = 0; Attempt < 16; ++Attempt)
		{
			FNavLocation NavLoc;
			if (Nav->GetRandomReachablePointInRadius(PlayerLoc, MaxSpawnDistance, NavLoc)
				&& FVector::Dist(NavLoc.Location, PlayerLoc) >= MinSpawnDistance * 0.6f)
			{
				if (IsHidden(NavLoc.Location))
				{
					OutLocation = NavLoc.Location;
					return true;
				}
				Fallback = NavLoc.Location;
				bHaveFallback = true;
			}
		}
		if (bHaveFallback)
		{
			OutLocation = Fallback;
			return true;
		}
	}

	// 3) Far spawn points (nearest reachable first), then any spawn point at all.
	Beyond.Sort([&](const ADefenseSpawnPoint& A, const ADefenseSpawnPoint& B)
	{
		return FVector::DistSquared(A.GetActorLocation(), PlayerLoc) < FVector::DistSquared(B.GetActorLocation(), PlayerLoc);
	});
	for (const ADefenseSpawnPoint* Point : Beyond)
	{
		if (IsReachable(Point->GetActorLocation()))
		{
			OutLocation = Point->GetActorLocation();
			return true;
		}
	}
	if (Any.Num() > 0)
	{
		return PickPoint(Any);
	}

	// 3) Last resort: a ring point dropped onto whatever ground is there.
	for (int32 Attempt = 0; Attempt < 8; ++Attempt)
	{
		const float Angle = FMath::FRandRange(0.f, 2.f * PI);
		const float Radius = FMath::FRandRange(MinSpawnDistance, MaxSpawnDistance);
		const FVector Probe = PlayerLoc + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.f);
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Probe + FVector(0, 0, 2000.f), Probe - FVector(0, 0, 4000.f), ECC_Visibility))
		{
			OutLocation = Hit.ImpactPoint;
			return true;
		}
	}
	return false;
}

void ADefenseGameMode::OnEnemyKilled(ADefenseEnemy* Enemy, int32 Points)
{
	if (WaveState == EDefenseWaveState::GameOver)
	{
		return;
	}
	EnemiesAlive = FMath::Max(0, EnemiesAlive - 1);
	++Kills;
	Score += Points;

	if (WaveState == EDefenseWaveState::InWave && EnemiesAlive == 0 && EnemiesToSpawn == 0)
	{
		WaveState = EDefenseWaveState::Intermission;
		IntermissionRemaining = Intermission;
		Score += 250 * Wave; // Wave clear bonus.
		if (WaveClearedSound)
		{
			UGameplayStatics::PlaySound2D(this, WaveClearedSound);
		}
	}
}

void ADefenseGameMode::OnPlayerDied(ADefenseCharacter* Player)
{
	WaveState = EDefenseWaveState::GameOver;
	UE_LOG(LogTemp, Log, TEXT("Defense: player died on wave %d"), Wave);
	const int32 Survived = FMath::Max(0, Wave - 1);
	if (Survived > BestWave)
	{
		BestWave = Survived;
		UDefenseSaveGame::SaveBestWave(BestWave);
	}
	if (GameOverSound)
	{
		UGameplayStatics::PlaySound2D(this, GameOverSound);
	}
}

void ADefenseGameMode::RestartGame()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}
