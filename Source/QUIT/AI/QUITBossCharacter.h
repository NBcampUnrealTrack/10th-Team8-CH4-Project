// QUITBossCharacter.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "QUITBossCharacter.generated.h"

class AQUITCharacter;

/**
 * 부장 AI 캐릭터 (맵에 1명)
 * - 순찰 지점을 순서대로 돌다가, 보이는 회사원 중 가장 가까운 사람을 추적
 * - 잡으면 잔소리 스턴, 잡힌 사람은 잠시 동안 다시 안 쫓음 → 다른 사람 찾기
 * - 놓치면 마지막 위치 주변을 수색한 뒤 순찰로 복귀
 * - 간식을 먹으면 혈당 스파이크 스턴 (스턴 뒤 일정 시간 간식 면역)
 * - 행동은 QUITBossAIController + 비헤이비어 트리(BT)가 담당. 서버에서만 생각하고 이동은 자동 복제
 * - 액터 태그 "QuitBoss" 자동으로 붙음 (UI가 부장 찾을 때 사용)
 * - 담당: 종혁
 */
UCLASS()
class QUIT_API AQUITBossCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	/** 생성자: AI 컨트롤러 지정, 회전 방식, 메시 위치, 기본 속도, 태그 설정 */
	AQUITBossCharacter();

	/** 네트워크로 복제할 변수 등록 (혈당 스턴 상태) */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * 간식 먹이기 → 혈당 스파이크 스턴 (서버에서만 동작)
	 * - 스턴 중이거나 면역 시간이면 실패
	 * - 사용: 간식 아이템 (호준)
	 * @return 스턴이 걸렸으면 true (간식 소모 여부 판단용)
	 */
	UFUNCTION(BlueprintCallable, Category = "QUIT|Boss")
	bool ApplySugarStun();

	/** 혈당 스파이크 스턴 중인지 (모든 컴퓨터에서 같은 값. 멍하니 굳는 애니메이션용) */
	UFUNCTION(BlueprintPure, Category = "QUIT|Boss")
	bool IsSugarStunned() const { return bIsSugarStunned; }

	/**
	 * 이 회사원을 쫓을 수 있는지 (서버)
	 * - 유효함 + 스턴 중 아님 + 최근에 잡은 사람 아님
	 * @param Player  확인할 회사원
	 */
	bool CanTarget(AQUITCharacter* Player) const;

	/**
	 * 회사원 잡기 (서버)
	 * - 잔소리 스턴을 걸고, 잡은 시간을 기록해서 한동안 다시 안 쫓음
	 * - 잡힌 사람 사원증에 NagStunName 표시
	 * @param Player  잡은 회사원
	 */
	void CatchPlayer(AQUITCharacter* Player);

	/**
	 * 추적 · 순찰 속도 전환 (서버)
	 * @param bChasing  true = 추적 속도, false = 순찰 속도
	 */
	void SetChasing(bool bChasing);

	/**
	 * 다음 순찰 지점 위치 가져오기 (서버). 배치한 순서대로 돌고 끝나면 처음으로
	 * @param OutLocation  다음 순찰 지점 위치
	 * @return 순찰 지점이 하나도 없으면 false
	 */
	bool GetNextPatrolLocation(FVector& OutLocation);

protected:
	/** 혈당 스파이크 스턴 끝 (서버, 타이머) */
	void EndSugarStun();

	/**
	 * 테스트용 화면 메시지 (bDebugBossLog 켰을 때만)
	 * @param Message  표시할 내용
	 */
	void PrintBossDebug(const FString& Message) const;

private:
	// ----- 순찰 -----

	/**
	 * 순찰 지점 목록 (레벨에 배치한 부장에서 직접 지정)
	 * - 레벨에 Target Point를 놓고, 부장 Details → QUIT → Boss → Patrol Points에 순서대로 추가
	 */
	UPROPERTY(EditInstanceOnly, Category = "QUIT|Boss")
	TArray<TObjectPtr<AActor>> PatrolPoints;

	/** 다음에 갈 순찰 지점 번호 */
	int32 PatrolIndex = 0;

	// ----- 속도 -----

	/** 순찰 속도 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	float PatrolSpeed = 300.f;

	/** 추적 속도 (회사원 600보다 조금 느리게 해서 도망칠 수 있게) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	float ChaseSpeed = 550.f;

	// ----- 잔소리 -----

	/** 잡힌 회사원 잔소리 스턴 시간(초) (기획서 3초) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	float NagStunDuration = 3.f;

	/** 잡힌 회사원 사원증에 보일 스턴 이름 (기본: 잔소리 스턴) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	FText NagStunName;

	/** 잡은 회사원을 다시 쫓기까지 기다리는 시간(초). 계속 스턴에 묶이는 것 방지 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	float RecatchCooldown = 5.f;

	// ----- 간식 -----

	/** 혈당 스파이크 스턴 시간(초) (기획서 5초) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	float SugarStunDuration = 5.f;

	/** 혈당 스턴이 끝난 뒤 간식이 안 통하는 시간(초) (기획서 10초) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	float SugarImmuneDuration = 10.f;

	/** 테스트용: 체크하면 잡기 · 간식 스턴 등을 화면에 표시 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	bool bDebugBossLog = false;

	// ----- 상태 -----

	/** 혈당 스파이크 스턴 중인지 (서버가 바꾸고 모두에게 복제) */
	UPROPERTY(Replicated)
	bool bIsSugarStunned = false;

	/** 이 시각까지 간식 면역 (서버) */
	float SugarImmuneUntil = -100.f;

	/** 혈당 스턴 종료 타이머 (서버) */
	FTimerHandle SugarStunTimer;

	/** 회사원별 마지막으로 잡은 시각 (서버) */
	TMap<TWeakObjectPtr<AQUITCharacter>, float> LastCatchTimes;
};