// BTTask_QUITCatchTarget.h

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_QUITCatchTarget.generated.h"

/**
 * [BT 태스크] 부장: 쫓던 회사원 잡기
 * - TargetActor가 CatchRange 안에 있으면 잔소리 스턴을 걸고 TargetActor 비우기
 * - 너무 멀면 실패 (다시 쫓아감)
 * - 추적 Sequence에서 Move To 다음에 둠
 */
UCLASS()
class QUIT_API UBTTask_QUITCatchTarget : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** 생성자: 노드 이름 */
	UBTTask_QUITCatchTarget();

protected:
	/** 실행: 거리 확인 후 잡기 */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	/**
	 * 잡을 수 있는 거리 (부장 중심 ↔ 회사원 중심)
	 * - Move To는 캡슐 두께까지 포함해서 멈추므로 Acceptable Radius보다 넉넉하게
	 */
	UPROPERTY(EditAnywhere, Category = "QUIT")
	float CatchRange = 200.f;
};