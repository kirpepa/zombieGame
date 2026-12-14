#include "MagicProjectile.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MageGameMode.h"
#include "MagePlayer.h"
#include "MageZombie.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float BlastRadius = 455.0f;
constexpr float BlastDamage = 56.0f;
constexpr float FireBurstDuration = 0.62f;
constexpr float FrostBurstDuration = 0.58f;
constexpr int32 SparkCount = 10;
const FName TintParameter(TEXT("Tint"));
const FName GlowParameter(TEXT("Glow"));
const FName OpacityParameter(TEXT("Opacity"));
const FLinearColor FireColor(1.0f, 0.12f, 0.025f);
const FLinearColor EmberColor(1.0f, 0.6f, 0.13f);
const FLinearColor IceColor(0.055f, 0.65f, 1.0f);
const FLinearColor IceAccent(0.34f, 0.2f, 1.0f);

UMaterialInstanceDynamic* MakeGlow(UStaticMeshComponent* Mesh, UMaterialInterface* Material,
    const FLinearColor& Color, float Glow, float Opacity = 1.0f)
{
    if (!Material)
    {
        return nullptr;
    }
    UMaterialInstanceDynamic* Instance = Mesh->CreateDynamicMaterialInstance(0, Material);
    Instance->SetVectorParameterValue(TintParameter, Color);
    Instance->SetScalarParameterValue(GlowParameter, Glow);
    Instance->SetScalarParameterValue(OpacityParameter, Opacity);
    return Instance;
}

void DisableVisualCollision(UStaticMeshComponent* Mesh)
{
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
}

void SetFlashColor(UPointLightComponent* Light, const FLinearColor& Color, float Radius)
{
    Light->SetLightColor(Color);
    Light->SetAttenuationRadius(Radius);
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetCastShadows(false);
}
}

AMagicProjectile::AMagicProjectile()
{
    PrimaryActorTick.bCanEverTick = true;
    InitialLifeSpan = 2.35f;

    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("ProjectileCollision"));
    Collision->InitSphereRadius(14.0f);
    Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Collision->SetCollisionObjectType(ECC_WorldDynamic);
    Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
    Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
    Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    Collision->SetGenerateOverlapEvents(false);
    Collision->SetCanEverAffectNavigation(false);
    SetRootComponent(Collision);
    Collision->OnComponentHit.AddDynamic(this, &AMagicProjectile::OnImpact);

    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    ProjectileMovement->SetUpdatedComponent(Collision);
    ProjectileMovement->InitialSpeed = 1950.0f;
    ProjectileMovement->MaxSpeed = 1950.0f;
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->ProjectileGravityScale = 0.0f;

    static const ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Core"));
    Core->SetupAttachment(Collision);
    Core->SetStaticMesh(Sphere.Object);
    Core->SetRelativeScale3D(FVector(0.27f));
    DisableVisualCollision(Core);

    Shell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell"));
    Shell->SetupAttachment(Collision);
    Shell->SetStaticMesh(Sphere.Object);
    Shell->SetRelativeScale3D(FVector(0.5f));
    DisableVisualCollision(Shell);

    Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("OrbLight"));
    Light->SetupAttachment(Collision);
    SetFlashColor(Light, FireColor, 435.0f);
    Light->SetIntensity(2600.0f);

    for (int32 Index = 0; Index < SparkCount; ++Index)
    {
        UStaticMeshComponent* Spark = CreateDefaultSubobject<UStaticMeshComponent>(
            FName(*FString::Printf(TEXT("Spark%d"), Index)));
        Spark->SetupAttachment(Collision);
        Spark->SetStaticMesh(Sphere.Object);
        DisableVisualCollision(Spark);
        Sparks.Add(Spark);
    }
}

void AMagicProjectile::Configure(AMagePlayer* Caster, UMaterialInterface* GlowMaterial,
    UMaterialInterface* VeilMaterial, USoundBase* HitSound)
{
    Collision->IgnoreActorWhenMoving(Caster, true);
    Glow = GlowMaterial;
    Veil = VeilMaterial;
    ImpactSound = HitSound;
}

void AMagicProjectile::BeginPlay()
{
    Super::BeginPlay();
    MakeGlow(Core, Glow, EmberColor, 10.0f);
    if (Veil)
    {
        MakeGlow(Shell, Veil, FireColor, 4.0f, 0.22f);
    }
    else
    {
        Shell->SetVisibility(false);
    }

    for (int32 Index = 0; Index < Sparks.Num(); ++Index)
    {
        MakeGlow(Sparks[Index], Glow, Index % 2 == 0 ? FireColor : EmberColor, 5.0f);
    }
    Tick(0.0f);
}

void AMagicProjectile::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Age = GetGameTimeSinceCreation();
    const float Breathing = FMath::Sin(Age * 36.0f);
    Core->SetRelativeScale3D(FVector(0.27f + 0.035f * Breathing));
    Shell->SetRelativeScale3D(FVector(0.50f + 0.05f * Breathing));
    Light->SetIntensity(2250.0f + 380.0f * Breathing);

    for (int32 Index = 0; Index < Sparks.Num(); ++Index)
    {
        const float Progress = static_cast<float>(Index) / Sparks.Num();
        const float Angle = Age * 22.0f + Index * 2.39f;
        const float Orbit = FMath::Lerp(6.0f, 32.0f, Progress);
        const float SparkSize = FMath::Lerp(0.10f, 0.025f, Progress);
        Sparks[Index]->SetRelativeLocation(FVector(-19.0f - Progress * 145.0f,
            FMath::Cos(Angle) * Orbit, FMath::Sin(Angle) * Orbit));
        Sparks[Index]->SetRelativeScale3D(FVector(SparkSize * 2.9f, SparkSize, SparkSize));
    }
}

void AMagicProjectile::OnImpact(UPrimitiveComponent* HitComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
    if (bImpacted || OtherActor == GetOwner())
    {
        return;
    }
    bImpacted = true;

    AActor* Caster = GetOwner();
    AMageGameMode* GameMode = GetWorld()->GetAuthGameMode<AMageGameMode>();
    AMageZombie* DirectTarget = Cast<AMageZombie>(OtherActor);
    if (DirectTarget && DirectTarget->ReceiveDirectHit(Caster) && GameMode)
    {
        GameMode->RegisterHit(true);
    }

    const FVector Impact = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : GetActorLocation();
    const FVector Outward = Hit.ImpactNormal.IsNearlyZero() ? -GetActorForwardVector() : FVector(Hit.ImpactNormal);
    const FVector BlastCenter = Impact + Outward * 8.0f;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(FireballBlast), false, this);
    TArray<FOverlapResult> Overlaps;
    GetWorld()->OverlapMultiByObjectType(Overlaps, BlastCenter, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
        FCollisionShape::MakeSphere(BlastRadius), Query);

    FCollisionObjectQueryParams Walls(ECC_WorldStatic);
    Walls.AddObjectTypesToQuery(ECC_WorldDynamic);
    TSet<AMageZombie*> CheckedZombies;
    for (const FOverlapResult& Overlap : Overlaps)
    {
        AMageZombie* Zombie = Cast<AMageZombie>(Overlap.GetActor());
        if (!Zombie || Zombie == DirectTarget || !Zombie->IsAlive() || CheckedZombies.Contains(Zombie))
        {
            continue;
        }
        CheckedZombies.Add(Zombie);

        const FVector ZombieLocation = Zombie->GetActorLocation();
        const float Strength = 1.0f - FVector::Distance(ZombieLocation, BlastCenter) / BlastRadius;
        if (Strength > 0.0f && !GetWorld()->LineTraceTestByObjectType(BlastCenter, ZombieLocation, Walls, Query)
            && Zombie->ReceiveBlast(BlastDamage * Strength, Caster) && GameMode)
        {
            GameMode->RegisterHit(false);
        }
    }

    AMagicSpellBurst::Spawn(GetWorld(), Caster, BlastCenter, FRotator::ZeroRotator, Glow, Veil, false, BlastRadius);
    if (ImpactSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, Impact);
    }
    Destroy();
}

AMagicSpellBurst::AMagicSpellBurst()
{
    PrimaryActorTick.bCanEverTick = true;

    Pulse = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pulse"));
    SetRootComponent(Pulse);
    static const ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Pulse->SetStaticMesh(Sphere.Object);
    DisableVisualCollision(Pulse);

    Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("FlashLight"));
    Light->SetupAttachment(Pulse);
}

void AMagicSpellBurst::Spawn(UWorld* World, AActor* Caster, const FVector& Position, const FRotator& Rotation,
    UMaterialInterface* Glow, UMaterialInterface* Veil, bool bFrost, float Range, float HalfAngle)
{
    const FTransform Transform(Rotation, Position);
    AMagicSpellBurst* Burst = World->SpawnActorDeferred<AMagicSpellBurst>(StaticClass(), Transform,
        Caster, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (Burst)
    {
        Burst->GlowMaterial = Glow;
        Burst->VeilMaterial = Veil;
        Burst->bFrostEffect = bFrost;
        Burst->EffectRange = Range;
        Burst->ConeHalfAngle = HalfAngle;
        Burst->FinishSpawning(Transform);
    }
}

void AMagicSpellBurst::BeginPlay()
{
    Super::BeginPlay();
    const FLinearColor MainColor = bFrostEffect ? IceColor : FireColor;
    const FLinearColor AccentColor = bFrostEffect ? IceAccent : EmberColor;
    SetFlashColor(Light, MainColor, bFrostEffect ? 680.0f : 850.0f);
    if (bFrostEffect || !VeilMaterial)
    {
        Pulse->SetVisibility(false);
    }
    else
    {
        PulseMaterial = MakeGlow(Pulse, VeilMaterial, MainColor, 3.2f, 0.19f);
    }

    FRandomStream Random(GetUniqueID());
    const int32 Count = bFrostEffect ? 39 : 30;
    FCollisionObjectQueryParams Walls(ECC_WorldStatic);
    Walls.AddObjectTypesToQuery(ECC_WorldDynamic);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(BurstVisual), false, this);
    Query.AddIgnoredActor(GetOwner());
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const float ConeAngle = Random.FRandRange(-ConeHalfAngle, ConeHalfAngle);
        const FVector Direction = bFrostEffect
            ? FRotator(Random.FRandRange(-9.0f, 12.0f), ConeAngle, 0.0f).Vector()
            : Random.VRand();
        const float Width = Random.FRandRange(0.04f, bFrostEffect ? 0.17f : 0.11f);
        float Travel = EffectRange * Random.FRandRange(bFrostEffect ? 0.52f : 0.31f, 1.0f);

        FHitResult Cover;
        const FVector End = GetActorLocation() + GetActorRotation().RotateVector(Direction) * Travel;
        if (GetWorld()->LineTraceSingleByObjectType(Cover, GetActorLocation(), End, Walls, Query))
        {
            Travel = FMath::Max(0.0f, Cover.Distance - 20.0f);
        }
        if (Travel < 24.0f)
        {
            continue;
        }

        UStaticMeshComponent* ShardMesh = NewObject<UStaticMeshComponent>(this);
        ShardMesh->SetupAttachment(Pulse);
        ShardMesh->SetStaticMesh(Pulse->GetStaticMesh());
        ShardMesh->SetRelativeRotation(Direction.Rotation());
        DisableVisualCollision(ShardMesh);
        ShardMesh->RegisterComponent();
        ShardMeshes.Add(ShardMesh);
        Shards.Add({ Direction, Travel, Width, Random.FRandRange(0.0f, 0.14f) });

        const bool bAccent = Index % 3 == 0;
        TObjectPtr<UMaterialInstanceDynamic>& Material = bAccent ? AccentGlow : PrimaryGlow;
        if (Material)
        {
            ShardMesh->SetMaterial(0, Material);
        }
        else
        {
            Material = MakeGlow(ShardMesh, GlowMaterial, bAccent ? AccentColor : MainColor, 7.0f);
        }
    }
    Tick(0.0f);
}

void AMagicSpellBurst::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Elapsed += DeltaSeconds;
    const float Duration = bFrostEffect ? FrostBurstDuration : FireBurstDuration;
    const float Progress = Elapsed / Duration;
    if (Progress >= 1.0f)
    {
        Destroy();
        return;
    }

    const float Remaining = 1.0f - Progress;
    Light->SetIntensity((bFrostEffect ? 4400.0f : 10500.0f) * Remaining * Remaining);
    if (PrimaryGlow)
    {
        PrimaryGlow->SetScalarParameterValue(GlowParameter, 7.5f * Remaining);
    }
    if (AccentGlow)
    {
        AccentGlow->SetScalarParameterValue(GlowParameter, 9.0f * Remaining);
    }
    if (PulseMaterial)
    {
        const float Radius = FMath::Lerp(0.4f, EffectRange / 50.0f, 1.0f - Remaining * Remaining);
        Pulse->SetWorldScale3D(FVector(Radius, Radius, Radius * 0.45f));
        PulseMaterial->SetScalarParameterValue(OpacityParameter, 0.24f * Remaining * Remaining);
    }

    for (int32 Index = 0; Index < Shards.Num(); ++Index)
    {
        const FShard& Shard = Shards[Index];
        UStaticMeshComponent* Mesh = ShardMeshes[Index];
        const float ShardProgress = FMath::Clamp((Progress - Shard.Delay) / (1.0f - Shard.Delay), 0.0f, 1.0f);
        const float Spread = 1.0f - FMath::Square(1.0f - ShardProgress);
        const float Width = Shard.Width * FMath::Sin(UE_PI * ShardProgress);
        const float Streak = Width * (bFrostEffect ? 5.6f : 3.4f);
        const FQuat Rotation = GetActorQuat();
        Mesh->SetWorldLocation(GetActorLocation() + Rotation.RotateVector(Shard.Direction) * (Shard.Travel * Spread));
        Mesh->SetWorldScale3D(FVector(Streak, Width, Width));
    }
}
