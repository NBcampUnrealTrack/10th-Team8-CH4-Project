#pragma once

#include "CoreMinimal.h"
#include "QTTypes.generated.h"

/** 서버가 변경하고 서버·클라에서 조회하는 매치 진행 상태 **/
UENUM(BlueprintType)
enum class EQTMatchPhase : uint8
{
	/** 참가 인원을 기다리는 상태 **/
	WaitingToStart,

	/** 매치가 진행 중인 상태 **/
	Playing,

	/** 승패가 확정된 상태 **/
	Ended
};

/** 매치 종료 원인 **/
UENUM(BlueprintType)
enum class EQTMatchEndReason : uint8
{
	/** 확정된 종료 결과가 없는 상태 **/
	None,

	/** 제한 시간 종료. 전원 패비/순위만 기록 **/
	TimeUp,

	/** 플레이어의 퇴사 성공으로 종료. **/
	Quit
};

/** 사직서 상태. **/
UENUM(BlueprintType)
enum class EQTLetterState : uint8
{
	/** 사직서가 아직 풀리지 않은 상태 **/
	Locked,

	/** 사직서가 등장 위치에 있는 상태 **/
	AtSpawn,

	/** 사직서가 바닥에 떨어진 상태 **/
	Dropped,

	/** 플레이어가 사직서를 보유한 상태 **/
	Held
};

/** 플레이어 한 명의 확정된 매치 결과 **/
USTRUCT(BlueprintType)
struct QUIT_API FQTPlayerResult
{
	GENERATED_BODY()

	/** 결과 생성 시점의 플레이어 ID **/
	UPROPERTY(BlueprintReadOnly, Category="QT|Result")
	int32 player_id = INDEX_NONE;

	/** 결과 생성 시점의 표시 이름. 닉네임 연동 전에는 PlayerState 이름을 사용한다 **/
	UPROPERTY(BlueprintReadOnly, Category="QT|Result")
	FString player_name;

	/** 1부터 시작하는 확정 순위 **/
	UPROPERTY(BlueprintReadOnly, Category="QT|Result")
	int32 rank = 0;

	/** 최종 분노 게이지 **/
	UPROPERTY(BlueprintReadOnly, Category="QT|Result")
	int32 anger_gauge = 0;

	/** 게이지 기준치 도달 여부 **/
	UPROPERTY(BlueprintReadOnly, Category="QT|Result")
	bool quit_ready = false;

	/** 최초 기준치 도달 서버 시각. 미도달이면 -1이다 **/
	UPROPERTY(BlueprintReadOnly, Category="QT|Result")
	double quit_ready_time = -1.0;

	/** 실제 퇴사 성공 여부. **/
	UPROPERTY(BlueprintReadOnly, Category="QT|Result")
	bool quit_success = false;

	/** 완료한 미션 횟수. 반복 완료도 각각 센다 **/
	UPROPERTY(BlueprintReadOnly, Category = "QT|Result")
	int32 missions_completed = 0;

	/** 몸통박치기 유효 시도 횟수 **/
	UPROPERTY(BlueprintReadOnly, Category = "QT|Result")
	int32 body_slam_attempts = 0;

	/** 몸통박치기로 한 명 이상 맞힌 시도 횟수 **/
	UPROPERTY(BlueprintReadOnly, Category = "QT|Result")
	int32 body_slam_hits = 0;

	/** 부장에게 실제로 적용받은 스턴 횟수 **/
	UPROPERTY(BlueprintReadOnly, Category = "QT|Result")
	int32 boss_stuns_received = 0;

};

/**  매치 최종 결과 **/
USTRUCT(BlueprintType)
struct QUIT_API FQTMatchResult
{
	GENERATED_BODY()

	/** 종료 이유. None이면 아직 확정된 결과가 없다 **/
	UPROPERTY(BlueprintReadOnly, Category = "QT|Result")
	EQTMatchEndReason end_reason = EQTMatchEndReason::None;

	/** 승자의 PlayerId. 결과 생성 전은 INDEX_NONE **/
	UPROPERTY(BlueprintReadOnly, Category = "QT|Result")
	int32 winner_player_id = INDEX_NONE;

	/** 확정 순위 오름차순의 플레이어별 결과 **/
	UPROPERTY(BlueprintReadOnly, Category = "QT|Result")
	TArray<FQTPlayerResult> rankings;
};
