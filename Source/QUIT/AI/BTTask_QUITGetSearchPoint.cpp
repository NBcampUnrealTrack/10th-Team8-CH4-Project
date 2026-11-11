// BTTask_QUITGetSearchPoint.cpp

#include "AI/BTTask_QUITGetSearchPoint.h"

#include "AI/QUITBossAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "NavigationSystem.h"

UBTTask_QUITGetSearchPoint::UBTTask_QUITGetSearchPoint()
{
	NodeName = TEXT("QUIT Get Search Point");
}

EBTNodeResult::Type UBTTask_QUITGetSearchPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!BB) return EBTNodeResult::Failed;

	const FVector Origin = BB->GetValueAsVector(AQUITBossAIController::KeyLastKnownLocation);
	FVector SearchLocation = Origin;

	// NavMesh 위에서 마지막 위치 주변의 갈 수 있는 랜덤 지점
	if (UNavigationSystemV1* NavSys = UNavigationSystemV1::GetNavigationSystem(OwnerComp.GetWorld()))
	{
		FNavLocation RandomPoint;
		if (NavSys->GetRandomReachablePointInRadius(Origin, SearchRadius, RandomPoint))
		{
			SearchLocation = RandomPoint.Location;
		}
	}

	BB->SetValueAsVector(AQUITBossAIController::KeySearchLocation, SearchLocation);
	return EBTNodeResult::Succeeded;
}