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

	const float Now = Boss->GetWorld()->GetTimeSeconds();

	// 0) 층 이동 예약이 있고 엘리베이터 앞이면 순간이동
	if (Boss->TryUseElevator())
	{
		// 새 층 순찰 지점으로 바로 출발 (옛 층 위치로 걸어가려 하지 않게)
		FVector NextLocation;
		if (Boss->GetNextPatrolLocation(NextLocation))
		{
			BB->SetValueAsVector(AQUITBossAIController::KeyPatrolLocation, NextLocation);
		}
	}

	// 1) 사직서 든 사람이 최우선 (안 보여도 위치를 알고 쫓음)
	if (AQUITCharacter* Holder = Boss->FindLetterHolder())
	{
		Boss->StartLetterRush(); // 처음 한 번만 켜짐

		// 스턴 중이거나 방금 잡은 사람이면 잠깐 평소대로 (풀리면 다시 이리로 옴)
		if (Boss->CanTarget(Holder))
		{
			const int32 BossFloor = Boss->GetCurrentFloor();
			const int32 HolderFloor = Boss->GetFloorAt(Holder->GetActorLocation());

			// 1-a) 다른 층 → 엘리베이터로 가서 그 층으로
			if (BossFloor != INDEX_NONE && HolderFloor != INDEX_NONE && BossFloor != HolderFloor)
			{
				Boss->RequestFloor(HolderFloor);

				FVector ElevatorLocation;
				if (Boss->HasPendingFloor() && Boss->GetElevatorLocation(BossFloor, ElevatorLocation))
				{
					// 추적 대상은 비우고 순찰 칸에 엘리베이터 위치를 넣어서 그쪽으로 걸어가게 함
					BB->ClearValue(AQUITBossAIController::KeyTargetActor);
					BB->SetValueAsBool(AQUITBossAIController::KeyIsSearching, false);
					BB->SetValueAsVector(AQUITBossAIController::KeyPatrolLocation, ElevatorLocation);
					Boss->SetChasing(true); // 서둘러 감
					return;
				}
				// 엘리베이터 지점이 없으면 아래 평소 로직으로
			}
			// 1-b) 같은 층 → 바로 추적
			else
			{
				Boss->RequestFloor(BossFloor); // 남아 있던 층 이동 예약 취소
				BB->SetValueAsObject(AQUITBossAIController::KeyTargetActor, Holder);
				BB->SetValueAsVector(AQUITBossAIController::KeyLastKnownLocation, Holder->GetActorLocation());
				BB->SetValueAsBool(AQUITBossAIController::KeyIsSearching, false);
				BossAI->LastSeenTargetTime = Now;
				Boss->SetChasing(true);
				return;
			}
		}
	}

	// 2) 보이는 회사원 중 쫓을 수 있는 가장 가까운 사람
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

	// 2-a) 보이는 대상이 있음 → 추적
	if (Nearest)
	{
		BB->SetValueAsObject(AQUITBossAIController::KeyTargetActor, Nearest);
		BB->SetValueAsVector(AQUITBossAIController::KeyLastKnownLocation, Nearest->GetActorLocation());
		BB->SetValueAsBool(AQUITBossAIController::KeyIsSearching, false);
		BossAI->LastSeenTargetTime = Now;
		Boss->SetChasing(true);
		return;
	}

	// 3) 안 보이는데 쫓던 대상이 있음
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