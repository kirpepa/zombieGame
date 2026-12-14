#pragma once

#include "AIController.h"
#include "BehaviorTree/BTDecorator.h"
#include "BehaviorTree/BTTaskNode.h"
#include "ZombieBehavior.generated.h"

class UBehaviorTree;

UENUM()
enum class EZombieBehaviorBranch : uint8
{
	Dead,
	Reaction,
	Roar,
	Melee,
	Sprint,
	Walk,
	Idle
};

UCLASS()
class MAGEVSZOMBIES_API AMageZombieAI : public AAIController
{
	GENERATED_BODY()

public:
	static void PopulateBehaviorTree(UBehaviorTree* Tree);

protected:
	virtual void OnPossess(APawn* InPawn) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UBehaviorTree> FallbackTree;
};

UCLASS()
class MAGEVSZOMBIES_API UBTDecorator_ZombieCondition : public UBTDecorator
{
	GENERATED_BODY()

public:
	void Configure(EZombieBehaviorBranch InBranch, const TCHAR* InName);

protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;

private:
	UPROPERTY(EditAnywhere, Category = "Condition")
	EZombieBehaviorBranch Branch = EZombieBehaviorBranch::Idle;
};

UCLASS()
class MAGEVSZOMBIES_API UBTTask_ZombieAction : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_ZombieAction();
	void Configure(EZombieBehaviorBranch InBranch, const TCHAR* InName);

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

private:
	UPROPERTY(EditAnywhere, Category = "Action")
	EZombieBehaviorBranch Branch = EZombieBehaviorBranch::Idle;
};
