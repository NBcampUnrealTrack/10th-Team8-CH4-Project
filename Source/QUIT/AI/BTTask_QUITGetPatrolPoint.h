// BTTask_QUITGetPatrolPoint.h

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_QUITGetPatrolPoint.generated.h"

/**
 * [BT 태스크] 부장: 다음 순찰 지점을 PatrolLocation에 넣기
 * - 부장에 지정한 Patrol Points를 순서대로 사용
 * - 순찰 지점이 없으면 실패
 */
UCLASS()
class QUIT_API UBTTask_QUITGetPatrolPoint : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** 생성자: 노드 이름 */
	UBTTask_QUITGetPatrolPoint();

protected:
	/** 실행: 다음 순찰 위치를 블랙보드에 저장 */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};