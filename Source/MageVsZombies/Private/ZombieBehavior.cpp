#include "ZombieBehavior.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/Composites/BTComposite_Selector.h"
#include "MageZombie.h"

void AMageZombieAI::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	const AMageZombie* Zombie = Cast<AMageZombie>(InPawn);
	if (!Zombie)
	{
		return;
	}

	if (Zombie->BehaviorTree && Zombie->BehaviorTree->RootNode)
	{
		RunBehaviorTree(Zombie->BehaviorTree);
		return;
	}

	if (!FallbackTree)
	{
		FallbackTree = NewObject<UBehaviorTree>(this, TEXT("ZombieRuntimeBehavior"));
		PopulateBehaviorTree(FallbackTree);
	}
	RunBehaviorTree(FallbackTree);
}

void AMageZombieAI::PopulateBehaviorTree(UBehaviorTree* Tree)
{
	if (!Tree || Tree->RootNode)
	{
		return;
	}

	struct FBranch
	{
		EZombieBehaviorBranch Kind;
		const TCHAR* Condition;
		const TCHAR* Action;
	};
	const FBranch Branches[] =
	{
		{ EZombieBehaviorBranch::Dead, TEXT("Health depleted"), TEXT("Stay down") },
		{ EZombieBehaviorBranch::Reaction, TEXT("Frozen or staggered"), TEXT("Stop and recover") },
		{ EZombieBehaviorBranch::Roar, TEXT("Player in roar range"), TEXT("Roar before charging") },
		{ EZombieBehaviorBranch::Melee, TEXT("Player in claw range"), TEXT("Play claw attack") },
		{ EZombieBehaviorBranch::Sprint, TEXT("Charge allowed"), TEXT("Sprint via navigation") },
		{ EZombieBehaviorBranch::Walk, TEXT("Player detected"), TEXT("Walk via navigation") },
		{ EZombieBehaviorBranch::Idle, nullptr, TEXT("Wait in place") }
	};

	UBTComposite_Selector* Selector = NewObject<UBTComposite_Selector>(Tree);
	Tree->RootNode = Selector;
	for (const FBranch& Branch : Branches)
	{
		FBTCompositeChild& Child = Selector->Children.AddDefaulted_GetRef();
		UBTTask_ZombieAction* Action = NewObject<UBTTask_ZombieAction>(Tree);
		Action->Configure(Branch.Kind, Branch.Action);
		Child.ChildTask = Action;

		if (Branch.Condition)
		{
			UBTDecorator_ZombieCondition* Condition = NewObject<UBTDecorator_ZombieCondition>(Tree);
			Condition->Configure(Branch.Kind, Branch.Condition);
			Child.Decorators.Add(Condition);
		}
	}
}

void UBTDecorator_ZombieCondition::Configure(EZombieBehaviorBranch InBranch, const TCHAR* InName)
{
	Branch = InBranch;
	NodeName = InName;
}

bool UBTDecorator_ZombieCondition::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp,
	uint8* NodeMemory) const
{
	const AAIController* Controller = OwnerComp.GetAIOwner();
	const AMageZombie* Zombie = Controller ? Cast<AMageZombie>(Controller->GetPawn()) : nullptr;
	return Zombie && Zombie->CanRunBehaviorBranch(Branch);
}

UBTTask_ZombieAction::UBTTask_ZombieAction()
{
	NodeName = TEXT("Zombie action");
	bTickIntervals = true;
	INIT_TASK_NODE_NOTIFY_FLAGS();
}

void UBTTask_ZombieAction::Configure(EZombieBehaviorBranch InBranch, const TCHAR* InName)
{
	Branch = InBranch;
	NodeName = InName;
}

EBTNodeResult::Type UBTTask_ZombieAction::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* Controller = OwnerComp.GetAIOwner();
	AMageZombie* Zombie = Controller ? Cast<AMageZombie>(Controller->GetPawn()) : nullptr;
	if (!Zombie)
	{
		return EBTNodeResult::Failed;
	}

	Zombie->RunBehaviorBranch(Branch);
	const float RecheckSeconds = Branch == EZombieBehaviorBranch::Dead ? 0.6f : 0.09f;
	SetNextTickTime(NodeMemory, RecheckSeconds);
	return EBTNodeResult::InProgress;
}

void UBTTask_ZombieAction::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
}
