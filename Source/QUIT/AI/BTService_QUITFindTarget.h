// BTService_QUITFindTarget.h

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_QUITFindTarget.generated.h"

/**
 * [BT 서비스] 부장: 쫓을 회사원 찾기
 * - 일정 간격으로 시야에 보이는 회사원 중 가장 가까운 사람을 TargetActor에 넣음
 * - 쫓던 사람이 안 보인 지 LoseTargetTime이 지나면 놓침 → IsSearching = true (수색 시작)
 * - 쫓던 사람이 스턴 · 최근에 잡힌 사람이 되면 바로 포기 (수색 안 함)
 * - BT 맨 위 Selector에 붙여서 항상 돌게 함
 */
UCLASS()
class QUIT_API UBTService_QUITFindTarget : public UBTService
{
	GENERATED_BODY()

public:
	/** 생성자: 노드 이름, 실행 간격 */
	UBTService_QUITFindTarget();

protected:
	/** 실행 간격마다 호출: 대상 찾기 · 놓침 판단 */
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	/** 쫓던 사람이 안 보인 뒤 놓쳤다고 판단하는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "QUIT")
	float LoseTargetTime = 3.f;
};