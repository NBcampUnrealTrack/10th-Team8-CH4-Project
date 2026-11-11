// BTTask_QUITCatchTarget.cpp

#include "AI/BTTask_QUITCatchTarget.h"

#include "AI/QUITBossAIController.h"
#include "AI/QUITBossCharacter.h"
#include "Character/QUITCharacter.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_QUITCatchTarget::UBTTask_QUITCatchTarget()
{
	NodeName = TEXT("QUIT Catch Target");
}

EBTNodeResult::Type UBTTask_QUITCatchTarget::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AI = OwnerComp.GetAIOwner();
	AQUITBossCharacter* Boss = AI ? Cast<AQUITBossCharacter>(AI->GetPawn()) : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!Boss || !BB) return EBTNodeResult::Failed;

	AQUITCharacter* Target = Cast<AQUITCharacter>(BB->GetValueAsObject(AQUITBossAIController::KeyTargetActor));
	if (!Boss->CanTarget(Target))
	{
		BB->ClearValue(AQUITBossAIController::KeyTargetActor);
		return EBTNodeResult::Failed;
	}

	if (FVector::Dist2D(Boss->GetActorLocation(), Target->GetActorLocation()) > CatchRange)
	{
		return EBTNodeResult::Failed; // 아직 멀음 → 다시 쫓기
	}

	Boss->CatchPlayer(Target);

	// 잡은 뒤엔 다른 사람 찾기
	BB->ClearValue(AQUITBossAIController::KeyTargetActor);
	Boss->SetChasing(false);
	return EBTNodeResult::Succeeded;
}