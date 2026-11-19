#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "QTTypes.h"
#include "QTGameState.generated.h"

class AQTPlayerState;

/** 매치 상태가 바뀌었을 때 **/
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FQTOnMatchPhaseChanged,
	EQTMatchPhase,
	in_phase
);

/** 플레이어 게이지가 바뀌었을 때 **/
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FQTOnAngerGaugeChanged,
	AQTPlayerState*,
	in_player,
	int32,
	in_gauge
);

/** 플레이어가 처음 퇴사 가능해졌을 때 **/
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FQTOnQuitReady,
	AQTPlayerState*,
	in_player
);

/** 종료 상태와 결과가 모두 준비되었을 때 **/
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FQTOnMatchEnded,
	FQTMatchResult,
	in_result
);

/** 서버·클라에서 사직서가 처음 풀렸을 때 **/
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FQTOnLetterReleased);

/** 서버·클라에서 사직서 보유자가 변경되었을 때 **/
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FQTOnLetterHolderChanged,
	AQTPlayerState*,
	in_old_holder,
	AQTPlayerState*,
	in_new_holder
);

/** 복제된 매치 상태·시간·결과를 제공 **/
UCLASS()
class QUIT_API AQTGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	/** 매치 상태 변경 시 서버·클라에서 발생함 **/
	UPROPERTY(BlueprintAssignable, Category = "QT|Event")
	FQTOnMatchPhaseChanged on_match_phase_changed;

	/** 플레이어의 게이지 변경 시 서버·클라에서 발생함 **/
	UPROPERTY(BlueprintAssignable, Category = "QT|Event")
	FQTOnAngerGaugeChanged on_anger_gauge_changed;

	/** 플레이어가 처음 퇴사 가능해질 때 서버·클라에서 발생함 **/
	UPROPERTY(BlueprintAssignable, Category = "QT|Event")
	FQTOnQuitReady on_quit_ready;

	/** 종료 상태와 결과가 모두 준비되면 한 번 발생함. 결과 화면은 이 이벤트를 구독함 **/
	UPROPERTY(BlueprintAssignable, Category = "QT|Event")
	FQTOnMatchEnded on_match_ended;

	/** 서버·클라에서 사직서가 처음 풀렸을 때 발생함 **/
	UPROPERTY(BlueprintAssignable, Category = "QT|Event")
	FQTOnLetterReleased on_letter_released;

	/** **공유용** [UI] 서버·클라에서 사직서 보유자가 바뀌면 이전·새 보유자를 알림 **/
	UPROPERTY(BlueprintAssignable, Category = "QT|Event")
	FQTOnLetterHolderChanged on_letter_holder_changed;

	/** 매치 상태·시각·결과를 복제 **/
	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& OutLifetimeProps
	) const override;

	/** 서버 전용. 매치 상태를 변경하고 호스트의 변경 알림을 직접 실행함 **/
	void auth_set_match_phase(EQTMatchPhase in_phase);

	/** 서버 전용. 시작·종료 서버 시각을 설정함 **/
	void auth_set_match_times(
		double in_start_server_time,
		double in_end_server_time
	);

	/** 서버 전용. 확정된 매치 결과를 저장함 **/
	void auth_set_match_result(const FQTMatchResult& in_result);

	/** 서버 전용. 사직서를 처음 풀고 등장 위치 상태로 변경함 **/
	void auth_set_letter_released();

	/** 서버·클라에서 매치 상태를 조회: 현재 진행상태 **/
	UFUNCTION(BlueprintPure, Category = "QT|Match")
	EQTMatchPhase get_match_phase() const;

	/** 서버·클라에서 플레이에 남은 초 **/
	UFUNCTION(BlueprintPure, Category = "QT|Match")
	double get_remaining_time() const;

	/** 서버·클라에서 경과 비율을 계산 반환값은 0부터 1까지 **/
	UFUNCTION(BlueprintPure, Category = "QT|Match")
	double get_elapsed_ratio() const;

	/** 서버·클라에서 최종 결과를 조회 **/
	UFUNCTION(BlueprintPure, Category = "QT|Match")
	FQTMatchResult get_match_result() const;

	/** 서버·클라에서 사직서 풀림 여부를 조회 **/
	UFUNCTION(BlueprintPure, Category = "QT|Letter")
	bool is_letter_released() const;

	/** 서버·클라에서 사직서 상태를 조회 **/
	UFUNCTION(BlueprintPure, Category = "QT|Letter")
	EQTLetterState get_letter_state() const;

	/** 서버 전용. 줍기가 확정되면 보유자와 상태를 기록함 **/
	void auth_set_letter_held(AQTPlayerState* in_holder);

	/** 서버 전용. 보유 중인 사직서를 떨어뜨려 보유자 해제 **/
	void auth_set_letter_dropped();

	/** 서버/클라에서 사직서 보유자를 조회함 **/
	UFUNCTION(BlueprintPure, Category = "QT|Letter")
	AQTPlayerState* get_letter_holder() const;

	/** PlayerState 게이지 변경 노티**/
	void notify_anger_gauge_changed(AQTPlayerState* in_player, int32 in_gauge);

	/** PlayerState의 최초 퇴사 가능 상태 노티 **/
	void notify_quit_ready(AQTPlayerState* in_player); 7777

protected:
	/** 서버/클라에서 매치 상태 변경을 알리고, 결과 준비 여부 **/
	UFUNCTION()
	void on_rep_match_phase();

	/** 서버/클라에서 매치 결과 복제 후 종료 이벤트 발생 가능 여부 **/
	UFUNCTION()
	void on_rep_match_result();

	/** 서버/클라에서 사직서 풀림 상태가 복제되면 알림 **/
	UFUNCTION()
	void on_rep_letter_released();

	/** 서버/클라에서 사직서 보유자 복제 또는 서버 변경 후 이전,새 보유자를 알림 **/
	UFUNCTION()
	void on_rep_letter_holder();

	/** 서버/클라에서 종료 상태와 확정 결과가 모두 준비되면 한 번 노티 **/
	void try_broadcast_match_ended();

	/** 서버가 변경, 클라이언트에 복제하는 매치 상태 **/
	UPROPERTY(ReplicatedUsing = on_rep_match_phase)
	EQTMatchPhase match_phase = EQTMatchPhase::WaitingToStart;

	/** 서버가 변경, 클라이언트에 복제하는 매치 시작 서버 시각 **/
	UPROPERTY(Replicated)
	double match_start_server_time = -1.0;

	/** 서버가 변경, 클라이언트에 복제하는 매치 종료 서버 시각 **/
	UPROPERTY(Replicated)
	double match_end_server_time = -1.0;

	/** 서버가 변경, 클라이언트에 복제하는 최종 결과 **/
	UPROPERTY(ReplicatedUsing = on_rep_match_result)
	FQTMatchResult match_result;

	/** 서버가 변경, 클라이언트에 복제하는 사직서 풀림 여부 **/
	UPROPERTY(ReplicatedUsing = on_rep_letter_released)
	bool letter_released = false;

	/** 서버가 변경, 클라이언트에 복제하는 사직서 !!!!상태!!!! **/
	UPROPERTY(Replicated)
	EQTLetterState letter_state = EQTLetterState::Locked;

	/** 서버가 변경, 클라이언트에 복제하는 사직서 !!!!보유자!!!! **/
	UPROPERTY(ReplicatedUsing = on_rep_letter_holder)
	TObjectPtr<AQTPlayerState> letter_holder = nullptr;

	/** 종료 이벤트를 현재 실행 중인 서버/클라에 이미 전달했는지 나타냄 **/
	bool match_ended_notified = false;

	/** 서버/클라 로컬에서 이전에 알린 보유자를 기억하며 복제하지 않음 **/
	UPROPERTY(Transient)
	TObjectPtr<AQTPlayerState> cached_letter_holder = nullptr;
};
