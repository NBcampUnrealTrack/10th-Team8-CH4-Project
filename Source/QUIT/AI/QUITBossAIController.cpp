// QUITBossAIController.cpp

#include "AI/QUITBossAIController.h"

#include "Character/QUITCharacter.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"

const FName AQUITBossAIController::KeyTargetActor(TEXT("TargetActor"));
const FName AQUITBossAIController::KeyPatrolLocation(TEXT("PatrolLocation"));
const FName AQUITBossAIController::KeySearchLocation(TEXT("SearchLocation"));
const FName AQUITBossAIController::KeyLastKnownLocation(TEXT("LastKnownLocation"));
const FName AQUITBossAIController::KeyIsSearching(TEXT("IsSearching"));
const FName AQUITBossAIController::KeyIsSugarStunned(TEXT("IsSugarStunned"));

/** 생성자: 시야 감지 */
AQUITBossAIController::AQUITBossAIController()
{
	AIPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception"));
	SetPerceptionComponent(*AIPerception);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = SightRadius;
	SightConfig->LoseSightRadius = LoseSightRadius;
	SightConfig->PeripheralVisionAngleDegrees = SightHalfAngle;

	// 팀 구분이 없으니 모두 감지
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	AIPerception->ConfigureSense(*SightConfig);
	AIPerception->SetDominantSense(SightConfig->GetSenseImplementation());
}

/** 조종 시작: BP에서 바꾼 시야 값 적용 + BT 실행 */
void AQUITBossAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// 생성자 시점엔 BP 값이 안 들어와 있으므로 여기서 다시 적용
	SightConfig->SightRadius = SightRadius;
	SightConfig->LoseSightRadius = LoseSightRadius;
	SightConfig->PeripheralVisionAngleDegrees = SightHalfAngle;
	AIPerception->ConfigureSense(*SightConfig);

	if (BehaviorTree)
	{
		RunBehaviorTree(BehaviorTree); // BT에 지정된 블랙보드도 같이 사용됨
	}
}

/** 혈당 스턴 → 블랙보드 반영 */
void AQUITBossAIController::SetSugarStunned(bool bStunned)
{
	UBlackboardComponent* BB = GetBlackboardComponent();
	if (!BB) return;

	BB->SetValueAsBool(KeyIsSugarStunned, bStunned);

	if (bStunned)
	{
		StopMovement();
		BB->ClearValue(KeyTargetActor);
		BB->SetValueAsBool(KeyIsSearching, false);
	}
}

/** 시야에 보이는 회사원 목록 */
void AQUITBossAIController::GetVisiblePlayers(TArray<AQUITCharacter*>& OutPlayers) const
{
	OutPlayers.Reset();

	TArray<AActor*> Perceived;
	AIPerception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), Perceived);

	for (AActor* Actor : Perceived)
	{
		if (AQUITCharacter* Player = Cast<AQUITCharacter>(Actor))
		{
			OutPlayers.Add(Player);
		}
	}
}