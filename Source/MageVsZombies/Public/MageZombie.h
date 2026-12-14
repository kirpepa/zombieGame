#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MageZombie.generated.h"

class AMagePlayer;
class AMageZombie;
class UAnimMontage;
class UBehaviorTree;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USoundBase;
class USphereComponent;
class UStaticMeshComponent;
enum class EZombieBehaviorBranch : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FZombieDied, AMageZombie*, Zombie, AActor*, Source);

UCLASS()
class MAGEVSZOMBIES_API AMageZombie : public ACharacter
{
	GENERATED_BODY()

public:
	AMageZombie();

	UFUNCTION(BlueprintPure, Category = "Zombie")
	bool IsAlive() const { return Health > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Zombie")
	float GetHealth() const { return Health; }

	bool ReceiveDirectHit(AActor* Source);
	bool ReceiveBlast(float Damage, AActor* Source);
	bool ReceiveFrost(float Damage, float FreezeSeconds, AActor* Source);

	bool CanRunBehaviorBranch(EZombieBehaviorBranch Branch) const;
	void RunBehaviorBranch(EZombieBehaviorBranch Branch);

	UPROPERTY(BlueprintAssignable, Category = "Zombie")
	FZombieDied OnDied;

	UPROPERTY(EditAnywhere, Category = "Zombie|AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombie|AI", meta = (ClampMin = "0.0"))
	float AggroRadius = 1080.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombie|AI", meta = (ClampMin = "0.0"))
	float RoarRadius = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombie|AI", meta = (ClampMin = "1.0"))
	float MeleeRange = 145.0f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Movement", meta = (ClampMin = "1.0"))
	float WalkSpeed = 165.0f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Movement", meta = (ClampMin = "1.0"))
	float SprintSpeed = 405.0f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Movement", meta = (ClampMin = "1.0"))
	float SlowWalkSpeed = 105.0f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
	float MeleeDamage = 22.0f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.0"))
	float MeleeRecovery = 0.38f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.05"))
	float BlastStaggerSeconds = 0.46f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.1"))
	float RoarSeconds = 0.72f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Combat")
	FName AttackHandSocket;

	UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.01", ClampMax = "0.95"))
	float ClawWindowStart = 0.385f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Combat", meta = (ClampMin = "0.02", ClampMax = "0.99"))
	float ClawWindowEnd = 0.48f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zombie|Combat")
	TObjectPtr<USphereComponent> HandHitbox;

	UPROPERTY(EditAnywhere, Category = "Zombie|Animation")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(EditAnywhere, Category = "Zombie|Animation")
	TObjectPtr<UAnimMontage> DeathMontage;

	UPROPERTY(EditAnywhere, Category = "Zombie|Animation")
	TObjectPtr<UAnimMontage> RoarMontage;

	UPROPERTY(EditAnywhere, Category = "Zombie|Animation", meta = (ClampMin = "0.1"))
	float AttackPlayRate = 1.65f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Animation", meta = (ClampMin = "0.1"))
	float RoarPlayRate = 2.65f;

	UPROPERTY(EditAnywhere, Category = "Zombie|Effects")
	TObjectPtr<UMaterialInterface> AttackTelegraphMaterial;

	UPROPERTY(EditAnywhere, Category = "Zombie|Audio")
	TObjectPtr<USoundBase> RoarSound;

	UPROPERTY(EditAnywhere, Category = "Zombie|Audio")
	TObjectPtr<USoundBase> MeleeHitSound;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleClawOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep,
		const FHitResult& SweepResult);

	AMagePlayer* FindLivingPlayer() const;
	bool HasClearClawPath(const AActor& Target) const;
	void AttachClawToMesh();
	void FaceTarget(const AActor& Target);
	void StopPursuit();
	void Pursue(AMagePlayer& Target, float Speed);
	void BeginRoar(AMagePlayer& Target);
	void BeginMelee();
	float PlayTimedMontage(UAnimMontage* Montage, float PlayRate);
	void ShowTelegraph(float Radius, const FLinearColor& Color, float Opacity, float Duration);
	void HideTelegraph();
	void OpenClawWindow();
	void CloseClawWindow();
	void TryClawHit(AActor* OtherActor);
	void FinishMelee();
	void InterruptActions();
	void Die(AActor* Source);

	UPROPERTY(VisibleInstanceOnly, Category = "Zombie|Combat")
	float Health = 100.0f;

	UPROPERTY(VisibleAnywhere, Category = "Zombie|Effects")
	TObjectPtr<UStaticMeshComponent> AttackTelegraph;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TelegraphInstance;

	double PauseUntil = 0.0;
	double FrostUntil = 0.0;
	double RoarUntil = 0.0;
	double NextMeleeAt = 0.0;
	double NextPathAttempt = 0.0;
	bool bProvokedBySpell = false;
	bool bChargeSuppressed = false;
	bool bCharging = false;
	bool bHasRoared = false;
	bool bInMelee = false;
	bool bConnectedThisAttack = false;

	FTimerHandle OpenClawTimer;
	FTimerHandle CloseClawTimer;
	FTimerHandle FinishMeleeTimer;
	FTimerHandle TelegraphTimer;
};
