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
 * - 누군가 사직서를 처음 주우면 그때부터 끝까지 빨라지고, 사직서 든 사람을 최우선으로 추적 (안 보여도)
 * - 층 이동: 한 층에 MinFloorStayTime 이상 있으면 회사원이 가장 많은 층으로 엘리베이터 이동 (부장 혼자 순간이동)
 *   사직서 든 사람이 다른 층에 있으면 바로 그 층으로 이동
 * - 행동은 QUITBossAIController + 비헤이비어 트리(BT)가 담당. 서버에서만 생각하고 이동은 자동 복제
 * - 액터 태그 "QuitBoss" 자동으로 붙음 (UI가 부장 찾을 때 사용)
 * - 담당: 종혁
 */
UCLASS()
class QUIT_API AQUITBossCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	/** 생성자: AI 컨트롤러 지정, 회전 방식, 메시 위치, 기본 속도, 태그, 층 위치 기본값 설정 */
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
	 * 추적 · 순찰 속도 전환 (서버). 사직서 모드면 LetterSpeedMultiplier배
	 * @param bChasing  true = 추적 속도, false = 순찰 속도
	 */
	void SetChasing(bool bChasing);

	/**
	 * 다음 순찰 위치 가져오기 (서버)
	 * - 층 이동 예약이 있으면 → 지금 층 엘리베이터 지점
	 * - 한 층에 MinFloorStayTime 이상 있었으면 → 사람 많은 층 확인 후 필요하면 층 이동 예약
	 * - 아니면 지금 층에 있는 순찰 지점을 순서대로 (다른 층 지점은 건너뜀)
	 * @param OutLocation  다음에 갈 위치
	 * @return 갈 곳이 하나도 없으면 false
	 */
	bool GetNextPatrolLocation(FVector& OutLocation);

	// ----- 사직서 모드 -----

	/**
	 * 지금 사직서를 들고 있는 회사원 찾기 (서버)
	 * - 회사원 쪽 HasLetter()로 확인
	 * @return 아무도 안 들고 있으면 nullptr
	 */
	AQUITCharacter* FindLetterHolder() const;

	/**
	 * 사직서 모드 시작 (서버). 한 번 켜지면 게임 끝까지 유지
	 * - 순찰 · 추적 속도가 LetterSpeedMultiplier배가 됨
	 * - 이미 켜져 있으면 아무것도 안 함
	 */
	void StartLetterRush();

	/** 사직서 모드인지 (누군가 사직서를 한 번이라도 주웠는지) */
	bool IsLetterRush() const { return bLetterRush; }

	// ----- 층 이동 -----

	/**
	 * 위치가 몇 층인지 (FloorCenters 중 가장 가까운 점. 높이는 안 보고 X · Y만 봄)
	 * @param Location  확인할 위치
	 * @return 0 = B1, 1 = 1층, 2 = 2층, 3 = 3층. 층 정보가 없으면 -1
	 */
	int32 GetFloorAt(const FVector& Location) const;

	/** 부장이 지금 몇 층인지 (-1 = 모름) */
	int32 GetCurrentFloor() const { return GetFloorAt(GetActorLocation()); }

	/**
	 * 다른 층으로 가겠다고 예약 (서버)
	 * - 예약하면 순찰 대신 지금 층 엘리베이터 지점으로 감 → 도착하면 TryUseElevator가 순간이동
	 * - 지금 층을 넣으면 예약 취소
	 * @param Floor  갈 층 (엘리베이터 지점이 없는 층이면 무시)
	 */
	void RequestFloor(int32 Floor);

	/** 층 이동 예약이 있는지 */
	bool HasPendingFloor() const { return PendingFloor != INDEX_NONE; }

	/**
	 * 그 층의 엘리베이터 지점 위치
	 * @param Floor        층 (0 = B1 ~ 3 = 3층)
	 * @param OutLocation  엘리베이터 지점 위치
	 * @return 그 층에 엘리베이터 지점이 없으면 false
	 */
	bool GetElevatorLocation(int32 Floor, FVector& OutLocation) const;

	/**
	 * 엘리베이터 타기 시도 (서버, BT 서비스가 자주 호출)
	 * - 예약이 있고 지금 층 엘리베이터 지점에 ElevatorUseRadius 안으로 들어오면 → 예약한 층 엘리베이터 지점으로 순간이동
	 * @return 순간이동했으면 true
	 */
	bool TryUseElevator();

protected:
	/** 혈당 스파이크 스턴 끝 (서버, 타이머) */
	void EndSugarStun();

	/** 회사원이 가장 많은 층 (같으면 지금 층 유지) */
	int32 FindBusiestFloor() const;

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
	 * - 여러 층 지점을 한 목록에 넣어도 됨 (지금 층 지점만 골라서 돎)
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

	/**
	 * 사직서 모드 속도 배율 (순찰 · 추적 둘 다 곱함)
	 * - 1.15면 추적 550 → 632.5 (회사원 600보다 빨라짐, 구르기로 피해야 함)
	 * - 회사원보다 느리게 하려면 1.09 이하
	 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss")
	float LetterSpeedMultiplier = 1.15f;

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

	// ----- 층 이동 -----

	/**
	 * 층마다 가운데 위치 (0 = B1, 1 = 1층, 2 = 2층, 3 = 3층)
	 * - 기본값은 MainMap 값 (승현 님 BP_QuitHUD의 FloorCenters와 같은 값)
	 * - 맵에서 층 위치가 바뀌면 여기도 같이 고칠 것
	 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss|Floor")
	TArray<FVector> FloorCenters;

	/**
	 * 층마다 엘리베이터 앞 지점 (0 = B1, 1 = 1층, 2 = 2층, 3 = 3층 순서)
	 * - 레벨에 Target Point를 엘리베이터 트리거 박스 바로 바깥 NavMesh 위에 놓고 순서대로 넣기
	 * - 엘리베이터가 없는 층은 칸을 비워 두기 (None)
	 * - 전부 비워 두면 층 이동 안 함 (예전처럼 한 층만 순찰)
	 */
	UPROPERTY(EditInstanceOnly, Category = "QUIT|Boss|Floor")
	TArray<TObjectPtr<AActor>> FloorElevatorPoints;

	/** 한 층에 머무는 최소 시간(초). 지나면 순찰 지점을 고를 때마다 사람 많은 층 확인 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss|Floor")
	float MinFloorStayTime = 20.f;

	/** 엘리베이터 지점에서 이 거리 안에 들어오면 탐 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Boss|Floor")
	float ElevatorUseRadius = 150.f;

	/** 테스트용: 체크하면 잡기 · 간식 스턴 · 층 이동 등을 화면에 표시 */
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

	/** 사직서 모드인지 (서버. 한 번 켜지면 안 꺼짐) */
	bool bLetterRush = false;

	/** 지금 추적 중인지 (서버. 사직서 모드가 켜질 때 속도를 다시 계산하려고 기억) */
	bool bIsChasing = false;

	/** 가려고 예약한 층 (서버. -1 = 예약 없음) */
	int32 PendingFloor = INDEX_NONE;

	/** 지금 층에 도착한 시각 (서버. 게임 시작 = 0) */
	float FloorArrivedTime = 0.f;
};