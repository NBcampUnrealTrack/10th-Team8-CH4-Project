// QUITBossAIController.h

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "QUITBossAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UBehaviorTree;
class AQUITCharacter;

/**
 * 부장 AI 컨트롤러 (서버에만 존재)
 * - 시야 감지(AI Perception Sight)로 회사원 찾기
 * - 빙의하면 비헤이비어 트리(BT) 실행
 * - 블랙보드 키 이름은 아래 Key... 상수와 똑같이 만들어야 함
 */
UCLASS()
class QUIT_API AQUITBossAIController : public AAIController
{
	GENERATED_BODY()

public:
	/** 생성자: 시야 감지 컴포넌트 생성 */
	AQUITBossAIController();

	// ----- 블랙보드 키 이름 (블랙보드 에셋에 같은 이름 · 타입으로 만들 것) -----

	/** 쫓는 회사원 (Object, Base Class: Actor) */
	static const FName KeyTargetActor;
	/** 다음 순찰 위치 (Vector) */
	static const FName KeyPatrolLocation;
	/** 다음 수색 위치 (Vector) */
	static const FName KeySearchLocation;
	/** 마지막으로 본 회사원 위치 (Vector) */
	static const FName KeyLastKnownLocation;
	/** 수색 중인지 (Bool) */
	static const FName KeyIsSearching;
	/** 혈당 스턴 중인지 (Bool) */
	static const FName KeyIsSugarStunned;

	/**
	 * 혈당 스턴 상태를 블랙보드에 반영 (부장 캐릭터가 호출)
	 * - true면 멈추고 추적 · 수색 취소
	 * @param bStunned  혈당 스턴 중인지
	 */
	void SetSugarStunned(bool bStunned);

	/**
	 * 지금 시야에 보이는 회사원 목록
	 * @param OutPlayers  보이는 회사원들
	 */
	void GetVisiblePlayers(TArray<AQUITCharacter*>& OutPlayers) const;

	/** 쫓던 회사원을 마지막으로 본 시각 (놓침 판단용, BT 서비스가 사용) */
	float LastSeenTargetTime = -100.f;

protected:
	/**
	 * 부장 캐릭터를 조종하기 시작할 때
	 * - 시야 설정 적용, 비헤이비어 트리 실행
	 */
	virtual void OnPossess(APawn* InPawn) override;

private:
	/** 시야 감지 컴포넌트 */
	UPROPERTY(VisibleAnywhere, Category = "QUIT|Boss AI")
	TObjectPtr<UAIPerceptionComponent> AIPerception;

	/** 시야 설정 */
	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	/** 실행할 비헤이비어 트리 (BP에서 BT_QUITBoss 지정) */
	UPROPERTY(EditDefaultsOnly, Category = "QUIT|Boss AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	/** 볼 수 있는 거리 */
	UPROPERTY(EditDefaultsOnly, Category = "QUIT|Boss AI")
	float SightRadius = 1500.f;

	/** 이미 본 대상을 놓치는 거리 (SightRadius보다 조금 크게) */
	UPROPERTY(EditDefaultsOnly, Category = "QUIT|Boss AI")
	float LoseSightRadius = 1700.f;

	/** 시야 각도 (한쪽 기준. 45면 앞쪽 총 90도) */
	UPROPERTY(EditDefaultsOnly, Category = "QUIT|Boss AI")
	float SightHalfAngle = 45.f;
};