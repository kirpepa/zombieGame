#include "MageAnimation.h"
#include "MagePlayer.h"
#include "Components/SkeletalMeshComponent.h"

void UMageAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);
    if (const APawn* Character = TryGetPawnOwner())
    {
        const FVector Velocity = Character->GetVelocity();
        const FVector DirectionalVelocity = Character->GetActorRotation().UnrotateVector(Velocity);
        GroundSpeed = Velocity.Size2D();
        ForwardSpeed = DirectionalVelocity.X;
        SideSpeed = DirectionalVelocity.Y;
    }
}

void UMageSpellReleaseNotify::Notify(USkeletalMeshComponent* MeshComponent, UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComponent, Animation, EventReference);
    if (AMagePlayer* Player = MeshComponent ? Cast<AMagePlayer>(MeshComponent->GetOwner()) : nullptr)
    {
        Player->OnSpellRelease();
    }
}
