// BTTask_QUITEndSearch.cpp

#include "AI/BTTask_QUITEndSearch.h"

#include "AI/QUITBossAIController.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_QUITEndSearch::UBTTask_QUITEndSearch()
{
	NodeName = TEXT("QUIT End Search");
}

EBTNodeResult::Type UBTTask_QUITEndSearch::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent())
	{
		BB->SetValueAsBool(AQUITBossAIController::KeyIsSearching, false);
	}
	return EBTNodeResult::Succeeded;
}