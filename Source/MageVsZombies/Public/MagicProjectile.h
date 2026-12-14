#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MagicProjectile.generated.h"

class AMagePlayer;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UPrimitiveComponent;
class UProjectileMovementComponent;
class USoundBase;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class MAGEVSZOMBIES_API AMagicProjectile : public AActor
{
    GENERATED_BODY()

public:
    AMagicProjectile();
    virtual void Tick(float DeltaSeconds) override;

    void Configure(AMagePlayer* Caster, UMaterialInterface* GlowMaterial,
        UMaterialInterface* VeilMaterial, USoundBase* HitSound);

protected:
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void OnImpact(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    UPROPERTY(VisibleAnywhere, Category = "Projectile")
    TObjectPtr<USphereComponent> Collision;

    UPROPERTY(VisibleAnywhere, Category = "Projectile")
    TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

    UPROPERTY(VisibleAnywhere, Category = "Effects")
    TObjectPtr<UStaticMeshComponent> Core;

    UPROPERTY(VisibleAnywhere, Category = "Effects")
    TObjectPtr<UStaticMeshComponent> Shell;

    UPROPERTY(VisibleAnywhere, Category = "Effects")
    TObjectPtr<UPointLightComponent> Light;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Sparks;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Glow;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> Veil;

    UPROPERTY()
    TObjectPtr<USoundBase> ImpactSound;

    bool bImpacted = false;
};

UCLASS()
class MAGEVSZOMBIES_API AMagicSpellBurst : public AActor
{
    GENERATED_BODY()

public:
    AMagicSpellBurst();
    virtual void Tick(float DeltaSeconds) override;

    static void Spawn(UWorld* World, AActor* Caster, const FVector& Position, const FRotator& Rotation,
        UMaterialInterface* Glow, UMaterialInterface* Veil, bool bFrost, float Range,
        float HalfAngle = 0.0f);

protected:
    virtual void BeginPlay() override;

private:
    struct FShard
    {
        FVector Direction;
        float Travel;
        float Width;
        float Delay;
    };

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Pulse;

    UPROPERTY()
    TObjectPtr<UPointLightComponent> Light;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> ShardMeshes;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> GlowMaterial;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> VeilMaterial;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> PrimaryGlow;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> AccentGlow;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> PulseMaterial;

    TArray<FShard> Shards;
    float Elapsed = 0.0f;
    float EffectRange = 0.0f;
    float ConeHalfAngle = 0.0f;
    bool bFrostEffect = false;
};
