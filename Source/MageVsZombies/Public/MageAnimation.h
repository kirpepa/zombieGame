#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MageAnimation.generated.h"

UCLASS(Transient, Blueprintable)
class MAGEVSZOMBIES_API UMageAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Locomotion")
    float ForwardSpeed = 0;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Locomotion")
    float SideSpeed = 0;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Locomotion")
    float GroundSpeed = 0;
};

UCLASS(meta = (DisplayName = "Release Mage Spell"))
class MAGEVSZOMBIES_API UMageSpellReleaseNotify : public UAnimNotify
{
    GENERATED_BODY()

public:
    virtual void Notify(USkeletalMeshComponent* MeshComponent, UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference) override;
};
