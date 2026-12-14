#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MagePlayer.generated.h"

class UAnimMontage;
class UCameraComponent;
class UMaterialInterface;
class USoundBase;
class USpringArmComponent;

UCLASS()
class MAGEVSZOMBIES_API AMagePlayer : public ACharacter
{
    GENERATED_BODY()

public:
    AMagePlayer();
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintPure, Category = "Health")
    bool IsAlive() const { return Health > 0.0f; }

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetHealth() const { return Health; }

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetMaxHealth() const { return MaxHealth; }

    UFUNCTION(BlueprintPure, Category = "Magic")
    float GetFireballCooldownRemaining() const;

    UFUNCTION(BlueprintPure, Category = "Magic")
    float GetFrostCooldownRemaining() const;

    UFUNCTION(BlueprintPure, Category = "Magic")
    float GetFireballCooldown() const { return FireballCooldown; }

    UFUNCTION(BlueprintPure, Category = "Magic")
    float GetFrostCooldown() const { return FrostCooldown; }

    // Called at the release frame by the cast montage's animation notify.
    UFUNCTION(BlueprintCallable, Category = "Magic")
    void OnSpellRelease();

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "1.0"))
    float MaxHealth = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Animation")
    TObjectPtr<UAnimMontage> FireballMontage;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Animation")
    TObjectPtr<UAnimMontage> FrostMontage;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Animation")
    TObjectPtr<UAnimMontage> DeathMontage;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Animation")
    FName SpellOriginSocket;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Animation", meta = (ClampMin = "0.05", ClampMax = "0.95"))
    float FireballReleaseFraction = 0.52f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Animation", meta = (ClampMin = "0.05", ClampMax = "0.95"))
    float FrostReleaseFraction = 0.57f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Balance", meta = (ClampMin = "0.1"))
    float FireballCooldown = 0.95f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Balance", meta = (ClampMin = "0.1"))
    float FrostCooldown = 3.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Balance", meta = (ClampMin = "100.0"))
    float FrostRange = 690.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Balance", meta = (ClampMin = "5.0", ClampMax = "75.0"))
    float FrostHalfAngle = 39.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Balance", meta = (ClampMin = "0.0"))
    float FrostDamage = 38.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Balance", meta = (ClampMin = "0.1"))
    float FrostFreezeSeconds = 1.65f;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Effects")
    TObjectPtr<UMaterialInterface> SpellGlowMaterial;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Effects")
    TObjectPtr<UMaterialInterface> SpellVeilMaterial;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Effects")
    TObjectPtr<USoundBase> FireballCastSound;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Effects")
    TObjectPtr<USoundBase> FireballImpactSound;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Effects")
    TObjectPtr<USoundBase> FrostCastSound;

    UPROPERTY(EditDefaultsOnly, Category = "Magic|Effects")
    TObjectPtr<USoundBase> FrostImpactSound;

private:
    enum class ESpell : uint8
    {
        None,
        Fireball,
        Frost
    };

    void Turn(float Value);
    void LookUp(float Value);
    void MoveForward(float Value);
    void MoveRight(float Value);
    void CastFireball();
    void CastFrost();
    void BeginCast(ESpell Spell, UAnimMontage* Montage, USoundBase* CastSound,
        float Cooldown, float ReleaseFraction, float DefaultReleaseDelay);
    void EndCast();
    FVector GetSpellOrigin() const;
    void ReleaseFireball();
    void ReleaseFrost();
    void Die();

    ESpell ActiveSpell = ESpell::None;
    bool bSpellReleased = false;
    float Health = 100.0f;
    float FireballReadyTime = 0.0f;
    float FrostReadyTime = 0.0f;
    FTimerHandle ReleaseTimer;
    FTimerHandle RecoveryTimer;
    FTimerHandle DeathPoseTimer;
};
