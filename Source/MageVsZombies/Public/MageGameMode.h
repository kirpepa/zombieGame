#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "MageGameMode.generated.h"

class AMageZombie;
class USoundBase;

UCLASS()
class MAGEVSZOMBIES_API AMageGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AMageGameMode();
    void RegisterHit(bool bKilled);
    void PlayerDied();

    int32 GetScore() const { return Score; }
    int32 GetKills() const { return Kills; }
    int32 GetHits() const { return Hits; }
    float GetSurvivalSeconds() const;
    bool IsGameOver() const { return DeathTime >= 0.0; }

    UPROPERTY(EditDefaultsOnly, Category = "Arena")
    TSubclassOf<AMageZombie> ReinforcementClass;

    UPROPERTY(EditDefaultsOnly, Category = "Arena")
    TObjectPtr<USoundBase> ArenaAmbience;

protected:
    virtual void BeginPlay() override;

private:
    void SpawnReinforcements();

    FTimerHandle ReinforcementTimer;
    double StartTime = 0.0;
    double DeathTime = -1.0;
    int32 Score = 0;
    int32 Kills = 0;
    int32 Hits = 0;
    int32 NextSpawn = 0;
};

UCLASS()
class MAGEVSZOMBIES_API AMageArenaController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void SetupInputComponent() override;
    virtual void BeginPlayingState() override;
    virtual void BeginPlay() override;

private:
    void RestartArena();
};

UCLASS()
class MAGEVSZOMBIES_API AMageHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};
