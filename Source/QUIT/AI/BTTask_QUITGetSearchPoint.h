// BTTask_QUITGetSearchPoint.h

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_QUITGetSearchPoint.generated.h"

/**
 * [BT 태스크] 부장: 수색할 위치를 SearchLocation에 넣기
 * - 마지막으로 본 위치(LastKnownLocation) 주변 SearchRadius 안의 갈 수 있는 랜덤 위치
 * - NavMesh가 없으면 마지막으로 본 위치 그대로
 */
UCLASS()
class QUIT_API UBTTask_QUITGetSearchPoint : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** 생성자: 노드 이름 */
	UBTTask_QUITGetSearchPoint();

protected:
	/** 실행: 수색 위치를 블랙보드에 저장 */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	/** 마지막으로 본 위치에서 얼마나 떨어진 곳까지 둘러볼지 */
	UPROPERTY(EditAnywhere, Category = "QUIT")
	float SearchRadius = 500.f;
};