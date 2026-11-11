// BTTask_QUITGetPatrolPoint.cpp

#include "AI/BTTask_QUITGetPatrolPoint.h"

#include "AI/QUITBossAIController.h"
#include "AI/QUITBossCharacter.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_QUITGetPatrolPoint::UBTTask_QUITGetPatrolPoint()
{
	NodeName = TEXT("QUIT Get Patrol Point");
}

EBTNodeResult::Type UBTTask_QUITGetPatrolPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AI = OwnerComp.GetAIOwner();
	AQUITBossCharacter* Boss = AI ? Cast<AQUITBossCharacter>(AI->GetPawn()) : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!Boss || !BB) return EBTNodeResult::Failed;

	FVector NextLocation;
	if (!Boss->GetNextPatrolLocation(NextLocation))
	{
		return EBTNodeResult::Failed; // 순찰 지점이 없음
	}

	BB->SetValueAsVector(AQUITBossAIController::KeyPatrolLocation, NextLocation);
	return EBTNodeResult::Succeeded;
}