// BTTask_QUITEndSearch.h

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_QUITEndSearch.generated.h"

/**
 * [BT 태스크] 부장: 수색 끝 (IsSearching = false) → 순찰로 복귀
 * - 수색 Sequence 맨 마지막에 둠
 */
UCLASS()
class QUIT_API UBTTask_QUITEndSearch : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** 생성자: 노드 이름 */
	UBTTask_QUITEndSearch();

protected:
	/** 실행: 수색 상태 끄기 */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};