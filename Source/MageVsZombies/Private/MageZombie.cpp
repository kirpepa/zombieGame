#include "MageZombie.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MagePlayer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Navigation/PathFollowingComponent.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "ZombieBehavior.h"

AMageZombie::AMageZombie()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AMageZombieAI::StaticClass();
	bUseControllerRotationYaw = false;

	GetCapsuleComponent()->InitCapsuleSize(36.0f, 88.0f);
	GetCapsuleComponent()->SetCanEverAffectNavigation(false);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCanEverAffectNavigation(false);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0f, 510.0f, 0.0f);
	Movement->MaxAcceleration = 1300.0f;
	Movement->BrakingDecelerationWalking = 1200.0f;
	Movement->MaxWalkSpeed = WalkSpeed;

	HandHitbox = CreateDefaultSubobject<USphereComponent>(TEXT("ClawHitbox"));
	HandHitbox->SetupAttachment(GetCapsuleComponent());
	HandHitbox->SetRelativeLocation(FVector(88.0f, 15.0f, 15.0f));
	HandHitbox->InitSphereRadius(38.0f);
	HandHitbox->SetCollisionObjectType(ECC_WorldDynamic);
	HandHitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	HandHitbox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	HandHitbox->SetGenerateOverlapEvents(true);
	HandHitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HandHitbox->SetCanEverAffectNavigation(false);
	HandHitbox->OnComponentBeginOverlap.AddDynamic(this, &AMageZombie::HandleClawOverlap);

	AttackTelegraph = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AttackTelegraph"));
	AttackTelegraph->SetupAttachment(GetCapsuleComponent());
	AttackTelegraph->SetCastShadow(false);
	AttackTelegraph->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttackTelegraph->SetGenerateOverlapEvents(false);
	AttackTelegraph->SetCanEverAffectNavigation(false);
	AttackTelegraph->SetHiddenInGame(true);
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> TelegraphMesh(TEXT("/Engine/BasicShapes/Cylinder"));
	if (TelegraphMesh.Succeeded())
	{
		AttackTelegraph->SetStaticMesh(TelegraphMesh.Object);
	}
}

void AMageZombie::BeginPlay()
{
	Super::BeginPlay();
	Health = FMath::Max(1.0f, MaxHealth);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	AttachClawToMesh();
	if (AttackTelegraphMaterial)
	{
		TelegraphInstance = AttackTelegraph->CreateDynamicMaterialInstance(0, AttackTelegraphMaterial);
	}
}

void AMageZombie::AttachClawToMesh()
{
	USkeletalMeshComponent* Mesh = GetMesh();
	FName Hand = AttackHandSocket;
	if (!Mesh->DoesSocketExist(Hand))
	{
		for (int32 Index = 0; Index < Mesh->GetNumBones(); ++Index)
		{
			const FName Bone = Mesh->GetBoneName(Index);
			FString Name = Bone.ToString().ToLower();
			Name.ReplaceInline(TEXT("_"), TEXT(""));
			Name.ReplaceInline(TEXT(" "), TEXT(""));
			if (Name.EndsWith(TEXT("righthand")) || Name.EndsWith(TEXT("rhand")) ||
				Name.EndsWith(TEXT("handr")) || Name.EndsWith(TEXT("wristr")))
			{
				Hand = Bone;
				break;
			}
		}
	}

	if (Mesh->DoesSocketExist(Hand))
	{
		HandHitbox->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Hand);
	}
}

bool AMageZombie::ReceiveDirectHit(AActor* Source)
{
	if (!IsAlive())
	{
		return false;
	}

	Die(Source);
	return true;
}

bool AMageZombie::ReceiveBlast(float Damage, AActor*)
{
	if (!IsAlive() || Damage <= 0.0f)
	{
		return false;
	}

	// A shockwave can stagger an already wounded zombie, but only a direct hit may finish it.
	Health = FMath::Max(1.0f, Health - Damage);
	const double Now = GetWorld()->GetTimeSeconds();
	PauseUntil = FMath::Max(PauseUntil, Now + BlastStaggerSeconds);
	bProvokedBySpell = true;
	if (Now >= FrostUntil)
	{
		bChargeSuppressed = false;
		bCharging = true;
	}
	InterruptActions();
	return true;
}

bool AMageZombie::ReceiveFrost(float Damage, float FreezeSeconds, AActor* Source)
{
	if (!IsAlive())
	{
		return false;
	}

	Health = FMath::Max(0.0f, Health - FMath::Max(0.0f, Damage));
	if (!IsAlive())
	{
		Die(Source);
		return true;
	}

	bProvokedBySpell = true;
	bChargeSuppressed = true;
	bCharging = false;
	FrostUntil = FMath::Max(FrostUntil, GetWorld()->GetTimeSeconds() + FMath::Max(0.0f, FreezeSeconds));
	PauseUntil = FMath::Max(PauseUntil, FrostUntil);
	InterruptActions();
	return true;
}

AMagePlayer* AMageZombie::FindLivingPlayer() const
{
	AMagePlayer* Player = Cast<AMagePlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
	return Player && Player->IsAlive() ? Player : nullptr;
}

bool AMageZombie::CanRunBehaviorBranch(EZombieBehaviorBranch Branch) const
{
	if (Branch == EZombieBehaviorBranch::Dead)
	{
		return !IsAlive();
	}
	if (!IsAlive())
	{
		return false;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Branch == EZombieBehaviorBranch::Reaction)
	{
		return Now < PauseUntil;
	}

	const AMagePlayer* Target = FindLivingPlayer();
	if (Branch == EZombieBehaviorBranch::Idle)
	{
		return true;
	}
	if (!Target)
	{
		return false;
	}

	const FVector Offset = Target->GetActorLocation() - GetActorLocation();
	const float DistanceSquared = Offset.SizeSquared2D();
	const bool bPlayerInAggro = DistanceSquared <= FMath::Square(AggroRadius);
	switch (Branch)
	{
	case EZombieBehaviorBranch::Roar:
		return Now < RoarUntil || (!bInMelee && !bChargeSuppressed && !bHasRoared && !bCharging &&
			bPlayerInAggro && DistanceSquared <= FMath::Square(RoarRadius) && HasClearClawPath(*Target));
	case EZombieBehaviorBranch::Melee:
		return bInMelee || (DistanceSquared <= FMath::Square(MeleeRange) && FMath::Abs(Offset.Z) <= 135.0f &&
			HasClearClawPath(*Target));
	case EZombieBehaviorBranch::Sprint:
		return bCharging && (bPlayerInAggro || bProvokedBySpell);
	case EZombieBehaviorBranch::Walk:
		return bPlayerInAggro || bProvokedBySpell;
	default:
		return false;
	}
}

void AMageZombie::RunBehaviorBranch(EZombieBehaviorBranch Branch)
{
	AMagePlayer* Target = FindLivingPlayer();
	switch (Branch)
	{
	case EZombieBehaviorBranch::Dead:
	case EZombieBehaviorBranch::Reaction:
		StopPursuit();
		break;
	case EZombieBehaviorBranch::Roar:
		if (!bHasRoared && Target)
		{
			BeginRoar(*Target);
		}
		break;
	case EZombieBehaviorBranch::Melee:
		if (!bInMelee && Target)
		{
			StopPursuit();
			FaceTarget(*Target);
			if (GetWorld()->GetTimeSeconds() >= NextMeleeAt)
			{
				BeginMelee();
			}
		}
		break;
	case EZombieBehaviorBranch::Sprint:
		if (Target)
		{
			Pursue(*Target, SprintSpeed);
		}
		break;
	case EZombieBehaviorBranch::Walk:
		if (Target)
		{
			Pursue(*Target, bChargeSuppressed ? SlowWalkSpeed : WalkSpeed);
		}
		break;
	case EZombieBehaviorBranch::Idle:
		StopPursuit();
		if (!bProvokedBySpell)
		{
			bCharging = false;
			bHasRoared = false;
		}
		break;
	}
}

bool AMageZombie::HasClearClawPath(const AActor& Target) const
{
	const FVector HeightOffset(0.0f, 0.0f, 28.0f);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ZombieClawPath), false, this);
	Query.AddIgnoredActor(&Target);
	return !GetWorld()->LineTraceTestByChannel(GetActorLocation() + HeightOffset,
		Target.GetActorLocation() + HeightOffset, ECC_Visibility, Query);
}

void AMageZombie::FaceTarget(const AActor& Target)
{
	const FVector Offset = Target.GetActorLocation() - GetActorLocation();
	if (Offset.SizeSquared2D() > UE_SMALL_NUMBER)
	{
		SetActorRotation(FRotator(0.0f, Offset.Rotation().Yaw, 0.0f));
	}
}

void AMageZombie::StopPursuit()
{
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		if (AI->GetPathFollowingComponent()->GetStatus() != EPathFollowingStatus::Idle)
		{
			AI->StopMovement();
		}
	}
	GetCharacterMovement()->StopMovementImmediately();
	NextPathAttempt = 0.0;
}

void AMageZombie::Pursue(AMagePlayer& Target, float Speed)
{
	GetCharacterMovement()->MaxWalkSpeed = Speed;
	AAIController* AI = Cast<AAIController>(GetController());
	const double Now = GetWorld()->GetTimeSeconds();
	if (!AI || Now < NextPathAttempt ||
		AI->GetPathFollowingComponent()->GetStatus() == EPathFollowingStatus::Moving)
	{
		return;
	}

	// The path following component tracks the actor goal and updates the route while it moves.
	NextPathAttempt = Now + 0.33;
	const float ArrivalDistance = FMath::Max(12.0f, MeleeRange * 0.55f);
	AI->MoveToActor(&Target, ArrivalDistance, false, true, false);
}

void AMageZombie::BeginRoar(AMagePlayer& Target)
{
	StopPursuit();
	FaceTarget(Target);
	bHasRoared = true;
	bCharging = true;
	const float HoldSeconds = FMath::Max(RoarSeconds, PlayTimedMontage(RoarMontage, RoarPlayRate));
	RoarUntil = GetWorld()->GetTimeSeconds() + HoldSeconds;
	ShowTelegraph(RoarRadius, FLinearColor(1.0f, 0.50f, 0.08f), 0.048f, HoldSeconds);
	if (RoarSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RoarSound, GetActorLocation());
	}
}

void AMageZombie::BeginMelee()
{
	bInMelee = true;
	bConnectedThisAttack = false;
	const float MontageDuration = PlayTimedMontage(AttackMontage, AttackPlayRate);
	const float Duration = MontageDuration > 0.0f ? MontageDuration : 0.95f;
	const float StartFraction = FMath::Clamp(ClawWindowStart, 0.01f, 0.97f);
	const float EndFraction = FMath::Clamp(ClawWindowEnd, StartFraction + 0.01f, 0.99f);
	NextMeleeAt = GetWorld()->GetTimeSeconds() + Duration + MeleeRecovery;
	ShowTelegraph(MeleeRange, FLinearColor(1.0f, 0.13f, 0.035f), 0.13f, Duration * StartFraction);

	FTimerManager& Timers = GetWorldTimerManager();
	Timers.SetTimer(OpenClawTimer, this, &AMageZombie::OpenClawWindow, Duration * StartFraction);
	Timers.SetTimer(CloseClawTimer, this, &AMageZombie::CloseClawWindow, Duration * EndFraction);
	Timers.SetTimer(FinishMeleeTimer, this, &AMageZombie::FinishMelee, Duration);
}

float AMageZombie::PlayTimedMontage(UAnimMontage* Montage, float PlayRate)
{
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	return (Montage && Anim) ? Anim->Montage_Play(Montage, PlayRate, EMontagePlayReturnType::Duration) : 0.0f;
}

void AMageZombie::ShowTelegraph(float Radius, const FLinearColor& Color, float Opacity, float Duration)
{
	if (!TelegraphInstance || Radius <= 0.0f)
	{
		return;
	}

	TelegraphInstance->SetVectorParameterValue(TEXT("Tint"), Color);
	TelegraphInstance->SetScalarParameterValue(TEXT("Glow"), 2.2f);
	TelegraphInstance->SetScalarParameterValue(TEXT("Opacity"), Opacity);
	const float Scale = Radius / 50.0f;
	AttackTelegraph->SetRelativeScale3D(FVector(Scale, Scale, 0.018f));
	const float Height = -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() + 2.2f;
	AttackTelegraph->SetRelativeLocation(FVector(0.0, 0.0, Height));
	AttackTelegraph->SetHiddenInGame(false);
	GetWorldTimerManager().SetTimer(TelegraphTimer, this, &AMageZombie::HideTelegraph, Duration);
}

void AMageZombie::HideTelegraph()
{
	AttackTelegraph->SetHiddenInGame(true);
}

void AMageZombie::OpenClawWindow()
{
	if (!bInMelee || !IsAlive())
	{
		return;
	}

	HandHitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TArray<AActor*> Overlapping;
	HandHitbox->GetOverlappingActors(Overlapping, AMagePlayer::StaticClass());
	for (AActor* Actor : Overlapping)
	{
		TryClawHit(Actor);
	}
}

void AMageZombie::CloseClawWindow()
{
	HandHitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMageZombie::HandleClawOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	TryClawHit(OtherActor);
}

void AMageZombie::TryClawHit(AActor* OtherActor)
{
	AMagePlayer* Player = Cast<AMagePlayer>(OtherActor);
	if (!IsAlive() || !bInMelee || bConnectedThisAttack ||
		HandHitbox->GetCollisionEnabled() == ECollisionEnabled::NoCollision ||
		!Player || !Player->IsAlive() || !HasClearClawPath(*Player))
	{
		return;
	}

	bConnectedThisAttack = true;
	const float AppliedDamage = UGameplayStatics::ApplyDamage(Player, MeleeDamage, GetController(), this, nullptr);
	if (AppliedDamage > 0.0f && MeleeHitSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, MeleeHitSound, HandHitbox->GetComponentLocation());
	}
}

void AMageZombie::FinishMelee()
{
	bInMelee = false;
	CloseClawWindow();
}

void AMageZombie::InterruptActions()
{
	StopPursuit();
	RoarUntil = 0.0;

	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(OpenClawTimer);
	Timers.ClearTimer(CloseClawTimer);
	Timers.ClearTimer(FinishMeleeTimer);
	Timers.ClearTimer(TelegraphTimer);
	HideTelegraph();
	FinishMelee();

	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		if (AttackMontage)
		{
			Anim->Montage_Stop(0.08f, AttackMontage);
		}
		if (RoarMontage)
		{
			Anim->Montage_Stop(0.10f, RoarMontage);
		}
	}
}

void AMageZombie::Die(AActor* Source)
{
	Health = 0.0f;
	InterruptActions();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (DeathMontage)
	{
		PlayAnimMontage(DeathMontage);
	}
	OnDied.Broadcast(this, Source);
}
