#include "MageGameMode.h"
#include "MagePlayer.h"
#include "MageZombie.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

AMageGameMode::AMageGameMode()
{
    DefaultPawnClass = AMagePlayer::StaticClass();
    PlayerControllerClass = AMageArenaController::StaticClass();
    HUDClass = AMageHUD::StaticClass();
}

void AMageGameMode::BeginPlay()
{
    Super::BeginPlay();
    StartTime = GetWorld()->GetTimeSeconds();
    if (ArenaAmbience)
    {
        UGameplayStatics::SpawnSound2D(this, ArenaAmbience, 0.6f);
    }
    GetWorldTimerManager().SetTimer(ReinforcementTimer, this, &AMageGameMode::SpawnReinforcements, 15.0f, true);
}

void AMageGameMode::RegisterHit(bool bKilled)
{
    if (IsGameOver())
    {
        return;
    }
    ++Hits;
    Score += 10;
    if (bKilled)
    {
        ++Kills;
        Score += 40;
    }
}

void AMageGameMode::PlayerDied()
{
    if (!IsGameOver())
    {
        DeathTime = GetWorld()->GetTimeSeconds();
        GetWorldTimerManager().ClearTimer(ReinforcementTimer);
    }
}

float AMageGameMode::GetSurvivalSeconds() const
{
    return static_cast<float>((IsGameOver() ? DeathTime : GetWorld()->GetTimeSeconds()) - StartTime);
}

void AMageGameMode::SpawnReinforcements()
{
    const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!ReinforcementClass || !Pawn)
    {
        return;
    }

    int32 Active = 0;
    for (TActorIterator<AMageZombie> It(GetWorld()); It; ++It)
    {
        Active += It->IsAlive() ? 1 : 0;
    }

    const FVector Portals[] = {
        { -2080, -1630, 100 }, { 2080, 1650, 100 }, { -2080, 1600, 100 }, { 2080, -1620, 100 },
        { 0, -1760, 100 }, { 0, 1750, 100 }, { -2150, 0, 100 }, { 2190, 0, 100 }
    };
    const int32 TargetCount = FMath::Min(15, 8 + static_cast<int32>(GetSurvivalSeconds() / 30.0f));
    int32 Remaining = FMath::Clamp(TargetCount - Active, 0, 3);
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

    for (int32 Attempt = 0; Attempt < UE_ARRAY_COUNT(Portals) && Remaining > 0; ++Attempt)
    {
        const FVector Location = Portals[NextSpawn];
        NextSpawn = (NextSpawn + 1) % UE_ARRAY_COUNT(Portals);
        const FVector ToPlayer = Pawn->GetActorLocation() - Location;
        if (ToPlayer.SizeSquared2D() < FMath::Square(850.0f))
        {
            continue;
        }
        if (GetWorld()->SpawnActor<AMageZombie>(ReinforcementClass, Location, FRotator(0, ToPlayer.Rotation().Yaw, 0), Params))
        {
            --Remaining;
        }
    }
}

void AMageArenaController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AMageArenaController::RestartArena);
}

void AMageArenaController::BeginPlay()
{
    Super::BeginPlay();
    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);
    bShowMouseCursor = false;
    if (PlayerCameraManager)
    {
        PlayerCameraManager->ViewPitchMin = -62.0f;
        PlayerCameraManager->ViewPitchMax = 40.0f;
    }
}

void AMageArenaController::BeginPlayingState()
{
    Super::BeginPlayingState();
    SetControlRotation(FRotator(-10.0f, GetControlRotation().Yaw, 0.0f));
}

void AMageArenaController::RestartArena()
{
    const AMageGameMode* Mode = GetWorld()->GetAuthGameMode<AMageGameMode>();
    if (Mode && Mode->IsGameOver())
    {
        UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/Arena"));
    }
}

void AMageHUD::DrawHUD()
{
    Super::DrawHUD();
    const AMageGameMode* Mode = GetWorld()->GetAuthGameMode<AMageGameMode>();
    const AMagePlayer* Mage = Cast<AMagePlayer>(GetOwningPawn());
    if (!Canvas || !Mode || !Mage)
    {
        return;
    }

    const float W = Canvas->ClipX;
    const float H = Canvas->ClipY;
    UFont* Font = GEngine->GetSmallFont();
    const FLinearColor Panel(0.018f, 0.035f, 0.055f, 0.86f);
    const FLinearColor Text(0.87f, 0.92f, 0.98f);
    const FLinearColor Muted(0.50f, 0.65f, 0.76f);
    const FLinearColor Ice(0.21f, 0.80f, 1.0f);
    const FLinearColor Fire(1.0f, 0.44f, 0.16f);
    const int32 ElapsedSeconds = FMath::Max(0, FMath::FloorToInt(Mode->GetSurvivalSeconds()));
    const FString Time = FString::Printf(TEXT("%02d:%02d"), ElapsedSeconds / 60, ElapsedSeconds % 60);
    const float Health = FMath::Clamp(Mage->GetHealth() / FMath::Max(Mage->GetMaxHealth(), 1.0f), 0.0f, 1.0f);

    DrawRect(Panel, 28, 27, 214, 78);
    DrawText(TEXT("MAGE  /  HEALTH"), Muted, 41, 37, Font, 1.0f);
    DrawText(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Mage->GetHealth()),
        FMath::CeilToInt(Mage->GetMaxHealth())), Text, 41, 55, Font, 1.25f);
    DrawRect(FLinearColor(0.11f, 0.16f, 0.22f), 41, 84, 188, 5);
    DrawRect(FLinearColor(0.51f, 0.91f, 0.70f), 41, 84, 188 * Health, 5);

    DrawRect(Panel, W - 230, 27, 202, 97);
    DrawText(TEXT("SURVIVAL"), Muted, W - 217, 37, Font, 1.0f);
    DrawText(Time, Text, W - 217, 53, Font, 1.65f);
    DrawText(FString::Printf(TEXT("SCORE  %d     KILLS  %d"), Mode->GetScore(), Mode->GetKills()),
        Text, W - 217, 91, Font, 1.0f);

    if (Mode->IsGameOver())
    {
        const float X = W / 2.0f - 166;
        const float Y = H / 2.0f - 76;
        DrawRect(Panel, X, Y, 332, 157);
        DrawRect(Fire, X, Y, 332, 2);
        DrawText(TEXT("SURVIVAL ENDED"), Text, X + 25, Y + 23, Font, 2.0f);
        DrawText(FString::Printf(TEXT("%s     SCORE  %d     HITS  %d"), *Time, Mode->GetScore(), Mode->GetHits()),
            Muted, X + 26, Y + 70, Font, 1.2f);
        DrawText(TEXT("R   RESTART"), Ice, X + 26, Y + 115, Font, 1.15f);
        return;
    }

    const auto DrawSpell = [&](float X, const TCHAR* Label, const FLinearColor& Accent, float Remaining)
    {
        const float Y = H - 71;
        DrawRect(Panel, X, Y, 157, 43);
        DrawRect(Accent, X, Y, 2, 43);
        DrawText(Label, Accent, X + 10, Y + 7, Font, 1.0f);
        const FString State = Remaining > 0.05f ? FString::Printf(TEXT("%.1f s"), Remaining) : FString(TEXT("READY"));
        DrawText(State, Text, X + 10, Y + 22, Font, 1.0f);
    };

    DrawSpell(W / 2.0f - 163, TEXT("LMB   FIREBALL"), Fire, Mage->GetFireballCooldownRemaining());
    DrawSpell(W / 2.0f + 6, TEXT("RMB   FROST CONE"), Ice, Mage->GetFrostCooldownRemaining());

    if (ElapsedSeconds < 12)
    {
        DrawText(TEXT("WASD  MOVE    /    MOUSE  AIM"), Muted, 29, H - 46, Font, 1.0f);
    }

    const float CenterX = W / 2.0f;
    const float CenterY = H / 2.0f;
    DrawLine(CenterX - 7, CenterY, CenterX - 3, CenterY, Text, 1.25f);
    DrawLine(CenterX + 3, CenterY, CenterX + 7, CenterY, Text, 1.25f);
    DrawLine(CenterX, CenterY - 7, CenterX, CenterY - 3, Text, 1.25f);
    DrawLine(CenterX, CenterY + 3, CenterX, CenterY + 7, Text, 1.25f);
}
