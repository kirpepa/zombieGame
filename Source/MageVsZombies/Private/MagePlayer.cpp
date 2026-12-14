#include "MagePlayer.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MageGameMode.h"
#include "MageZombie.h"
#include "MagicProjectile.h"
#include "TimerManager.h"

AMagePlayer::AMagePlayer()
{
    GetCapsuleComponent()->InitCapsuleSize(36.0f, 92.0f);
    GetCapsuleComponent()->SetGenerateOverlapEvents(true);
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = 405.0f;
    GetCharacterMovement()->MaxAcceleration = 1900.0f;
    GetCharacterMovement()->BrakingDecelerationWalking = 1850.0f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 54.0f));
    CameraBoom->SocketOffset = FVector(0.0f, 64.0f, 32.0f);
    CameraBoom->TargetArmLength = 400.0f;
    CameraBoom->ProbeSize = 14.0f;
    CameraBoom->bUsePawnControlRotation = true;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    Camera->SetFieldOfView(83.0f);
}

void AMagePlayer::BeginPlay()
{
    Super::BeginPlay();
    Health = MaxHealth;
}

void AMagePlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AMagePlayer::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AMagePlayer::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AMagePlayer::Turn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AMagePlayer::LookUp);
    PlayerInputComponent->BindAction(TEXT("Fireball"), IE_Pressed, this, &AMagePlayer::CastFireball);
    PlayerInputComponent->BindAction(TEXT("Frost"), IE_Pressed, this, &AMagePlayer::CastFrost);
}

void AMagePlayer::MoveForward(float Value)
{
    if (IsAlive() && ActiveSpell == ESpell::None)
    {
        AddMovementInput(GetActorForwardVector(), Value);
    }
}

void AMagePlayer::MoveRight(float Value)
{
    if (IsAlive() && ActiveSpell == ESpell::None)
    {
        AddMovementInput(GetActorRightVector(), Value);
    }
}

void AMagePlayer::Turn(float Value)
{
    if (IsAlive() && GetGameTimeSinceCreation() > 0.22f)
    {
        AddControllerYawInput(Value);
    }
}

void AMagePlayer::LookUp(float Value)
{
    if (IsAlive() && GetGameTimeSinceCreation() > 0.22f)
    {
        AddControllerPitchInput(Value);
    }
}

float AMagePlayer::GetFireballCooldownRemaining() const
{
    return FMath::Max(0.0f, FireballReadyTime - GetWorld()->GetTimeSeconds());
}

float AMagePlayer::GetFrostCooldownRemaining() const
{
    return FMath::Max(0.0f, FrostReadyTime - GetWorld()->GetTimeSeconds());
}

void AMagePlayer::CastFireball()
{
    BeginCast(ESpell::Fireball, FireballMontage, FireballCastSound,
        FireballCooldown, FireballReleaseFraction, 0.32f);
}

void AMagePlayer::CastFrost()
{
    BeginCast(ESpell::Frost, FrostMontage, FrostCastSound,
        FrostCooldown, FrostReleaseFraction, 0.48f);
}

void AMagePlayer::BeginCast(ESpell Spell, UAnimMontage* Montage, USoundBase* CastSound,
    float Cooldown, float ReleaseFraction, float DefaultReleaseDelay)
{
    float& ReadyAt = Spell == ESpell::Fireball ? FireballReadyTime : FrostReadyTime;
    const float Now = GetWorld()->GetTimeSeconds();
    if (!IsAlive() || ActiveSpell != ESpell::None || Now < ReadyAt)
    {
        return;
    }

    ActiveSpell = Spell;
    bSpellReleased = false;
    ReadyAt = Now + Cooldown;
    GetCharacterMovement()->StopMovementImmediately();
    if (CastSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, CastSound, GetActorLocation());
    }

    const float MontageLength = Montage ? PlayAnimMontage(Montage) : 0.0f;
    const float ReleaseDelay = MontageLength > 0.0f ? MontageLength * ReleaseFraction : DefaultReleaseDelay;
    GetWorldTimerManager().SetTimer(ReleaseTimer, this, &AMagePlayer::OnSpellRelease, ReleaseDelay);
    const float RecoveryDelay = MontageLength > 0.0f ? MontageLength : ReleaseDelay + 0.24f;
    GetWorldTimerManager().SetTimer(RecoveryTimer, this, &AMagePlayer::EndCast, RecoveryDelay);
}

void AMagePlayer::OnSpellRelease()
{
    if (!IsAlive() || ActiveSpell == ESpell::None || bSpellReleased)
    {
        return;
    }

    bSpellReleased = true;
    GetWorldTimerManager().ClearTimer(ReleaseTimer);
    if (ActiveSpell == ESpell::Fireball)
    {
        ReleaseFireball();
    }
    else
    {
        ReleaseFrost();
    }
}

void AMagePlayer::EndCast()
{
    OnSpellRelease();
    ActiveSpell = ESpell::None;
}

FVector AMagePlayer::GetSpellOrigin() const
{
    const FVector Origin = GetActorLocation() + FVector(0.0f, 0.0f, 31.0f);
    const FVector DesiredOrigin = !SpellOriginSocket.IsNone() && GetMesh()->DoesSocketExist(SpellOriginSocket)
        ? GetMesh()->GetSocketLocation(SpellOriginSocket)
        : Origin + GetActorForwardVector() * 48.0f + GetActorRightVector() * 25.0f;

    FCollisionObjectQueryParams Walls(ECC_WorldStatic);
    Walls.AddObjectTypesToQuery(ECC_WorldDynamic);
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellOrigin), false, this);
    return GetWorld()->SweepSingleByObjectType(Hit, Origin, DesiredOrigin, FQuat::Identity, Walls,
        FCollisionShape::MakeSphere(14.0f), Query) ? Hit.Location : DesiredOrigin;
}

void AMagePlayer::ReleaseFireball()
{
    const FVector Origin = GetSpellOrigin();
    const FVector CameraLocation = Camera->GetComponentLocation();
    const FVector CameraForward = Camera->GetForwardVector();

    FHitResult Hit;
    const FVector End = CameraLocation + CameraForward * 3600.0f;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(FireballAim), false, this);
    FCollisionObjectQueryParams Targets(ECC_WorldStatic);
    Targets.AddObjectTypesToQuery(ECC_WorldDynamic);
    Targets.AddObjectTypesToQuery(ECC_Pawn);
    GetWorld()->LineTraceSingleByObjectType(Hit, CameraLocation, End, Targets, Query);
    const FVector Aim = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : End;
    const FVector ToAim = (Aim - Origin).GetSafeNormal();
    const FVector Direction = FVector::DotProduct(ToAim, CameraForward) > 0.12f ? ToAim : CameraForward;
    const FTransform SpawnAt(Direction.Rotation(), Origin);
    AMagicProjectile* Projectile = GetWorld()->SpawnActorDeferred<AMagicProjectile>(AMagicProjectile::StaticClass(),
        SpawnAt, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (Projectile)
    {
        Projectile->Configure(this, SpellGlowMaterial, SpellVeilMaterial, FireballImpactSound);
        Projectile->FinishSpawning(SpawnAt);
    }
}

void AMagePlayer::ReleaseFrost()
{
    // The overlap is the broad phase. Angle, range and occlusion define the actual hit zone.
    const FVector Origin = GetSpellOrigin();
    const FVector Forward = GetActorForwardVector();
    const float MinimumDot = FMath::Cos(FMath::DegreesToRadians(FrostHalfAngle));
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(FrostCone), false, this);
    TArray<FOverlapResult> Overlaps;
    GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
        FCollisionShape::MakeSphere(FrostRange), Query);

    FCollisionObjectQueryParams Walls(ECC_WorldStatic);
    Walls.AddObjectTypesToQuery(ECC_WorldDynamic);
    AMageGameMode* GameMode = GetWorld()->GetAuthGameMode<AMageGameMode>();
    TSet<AMageZombie*> CheckedZombies;
    FVector SoundLocation = FVector::ZeroVector;
    float NearestHit = TNumericLimits<float>::Max();
    for (const FOverlapResult& Overlap : Overlaps)
    {
        AMageZombie* Zombie = Cast<AMageZombie>(Overlap.GetActor());
        if (!Zombie || !Zombie->IsAlive() || CheckedZombies.Contains(Zombie))
        {
            continue;
        }
        CheckedZombies.Add(Zombie);

        const FVector Displacement = Zombie->GetActorLocation() - Origin;
        const float PlanarDistance = Displacement.Size2D();
        if (FMath::Abs(Displacement.Z) > 160.0f || PlanarDistance > FrostRange
            || (PlanarDistance > 20.0f && FVector::DotProduct(Displacement.GetSafeNormal2D(), Forward) < MinimumDot)
            || GetWorld()->LineTraceTestByObjectType(Origin, Zombie->GetActorLocation(), Walls, Query))
        {
            continue;
        }

        if (Zombie->ReceiveFrost(FrostDamage, FrostFreezeSeconds, this))
        {
            if (GameMode)
            {
                GameMode->RegisterHit(!Zombie->IsAlive());
            }
            if (PlanarDistance < NearestHit)
            {
                NearestHit = PlanarDistance;
                SoundLocation = Zombie->GetActorLocation();
            }
        }
    }

    AMagicSpellBurst::Spawn(GetWorld(), this, Origin, Forward.Rotation(),
        SpellGlowMaterial, SpellVeilMaterial, true, FrostRange, FrostHalfAngle);
    if (FrostImpactSound && NearestHit < TNumericLimits<float>::Max())
    {
        UGameplayStatics::PlaySoundAtLocation(this, FrostImpactSound, SoundLocation);
    }
}

float AMagePlayer::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (!IsAlive() || DamageAmount <= 0.0f)
    {
        return 0.0f;
    }

    const float AppliedDamage = FMath::Clamp(
        Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser), 0.0f, Health);
    Health -= AppliedDamage;
    if (!IsAlive())
    {
        Die();
    }
    return AppliedDamage;
}

void AMagePlayer::Die()
{
    GetWorldTimerManager().ClearTimer(ReleaseTimer);
    GetWorldTimerManager().ClearTimer(RecoveryTimer);
    ActiveSpell = ESpell::None;

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->DisableMovement();
    ConsumeMovementInputVector();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
    {
        AnimInstance->StopAllMontages(0.08f);
    }
    if (DeathMontage)
    {
        const float Duration = PlayAnimMontage(DeathMontage);
        if (Duration > 0.05f && DeathMontage->bEnableAutoBlendOut)
        {
            GetWorldTimerManager().SetTimer(DeathPoseTimer, FTimerDelegate::CreateWeakLambda(this, [this]
            {
                GetMesh()->bPauseAnims = true;
            }), Duration - 0.04f, false);
        }
    }

    if (AMageGameMode* GameMode = GetWorld()->GetAuthGameMode<AMageGameMode>())
    {
        GameMode->PlayerDied();
    }
}
