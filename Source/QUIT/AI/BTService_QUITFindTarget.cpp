// BTService_QUITFindTarget.cpp

#include "AI/BTService_QUITFindTarget.h"

#include "AI/QUITBossAIController.h"
#include "AI/QUITBossCharacter.h"
#include "Character/QUITCharacter.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTService_QUITFindTarget::UBTService_QUITFindTarget()
{
	NodeName = TEXT("QUIT Find Target");
	Interval = 0.2f;
	RandomDeviation = 0.f;
}

void UBTService_QUITFindTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AQUITBossAIController* BossAI = Cast<AQUITBossAIController>(OwnerComp.GetAIOwner());
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!BossAI || !BB) return;

	AQUITBossCharacter* Boss = Cast<AQUITBossCharacter>(BossAI->GetPawn());
	if (!Boss) return;

	if (BB->GetValueAsBool(AQUITBossAIController::KeyIsSugarStunned)) return; // 혈당 스턴 중엔 아무것도 안 함

	// 보이는 회사원 중 쫓을 수 있는 가장 가까운 사람
	TArray<AQUITCharacter*> Visible;
	BossAI->GetVisiblePlayers(Visible);

	AQUITCharacter* Nearest = nullptr;
	float NearestDistSq = TNumericLimits<float>::Max();
	for (AQUITCharacter* Player : Visible)
	{
		if (!Boss->CanTarget(Player)) continue;

		const float DistSq = FVector::DistSquared(Boss->GetActorLocation(), Player->GetActorLocation());
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = Player;
		}
	}

	const float Now = Boss->GetWorld()->GetTimeSeconds();

	// 1) 보이는 대상이 있음 → 추적
	if (Nearest)
	{
		BB->SetValueAsObject(AQUITBossAIController::KeyTargetActor, Nearest);
		BB->SetValueAsVector(AQUITBossAIController::KeyLastKnownLocation, Nearest->GetActorLocation());
		BB->SetValueAsBool(AQUITBossAIController::KeyIsSearching, false);
		BossAI->LastSeenTargetTime = Now;
		Boss->SetChasing(true);
		return;
	}

	// 2) 안 보이는데 쫓던 대상이 있음
	AQUITCharacter* Current = Cast<AQUITCharacter>(BB->GetValueAsObject(AQUITBossAIController::KeyTargetActor));
	if (!Current) return;

	// 쫓던 사람이 스턴 · 최근에 잡힌 사람 → 바로 포기하고 순찰
	if (!Boss->CanTarget(Current))
	{
		BB->ClearValue(AQUITBossAIController::KeyTargetActor);
		Boss->SetChasing(false);
		return;
	}

	// 일정 시간 안 보이면 놓침 → 마지막 위치 주변 수색
	if (Now - BossAI->LastSeenTargetTime > LoseTargetTime)
	{
		BB->ClearValue(AQUITBossAIController::KeyTargetActor);
		BB->SetValueAsBool(AQUITBossAIController::KeyIsSearching, true);
		Boss->SetChasing(false);
	}
}