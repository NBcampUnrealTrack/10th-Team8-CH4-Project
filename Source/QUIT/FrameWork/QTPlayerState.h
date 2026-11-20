#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "QTPlayerState.generated.h"

class UItemDefinition;
class AItemPickup;

/** 플레이어별 게이지와 최초 퇴사 가능 시각 **/
UCLASS()
class QUIT_API AQTPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	/** 플레이어별 복제 속성(서버/클라) **/
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 클라 로컬. 자기 PlayerState가 준비되면 로컬 닉네임을 서버에 전달함 **/
	virtual void ClientInitialize(AController* in_controller) override;

	/** 로컬 플레이어. 대기실에서 선택한 닉네임을 서버에 제출함 **/
	void submit_local_nickname(const FString& in_nickname);

	/** 자기 준비/준비 취소를 서버에 요청함 **/
	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "QT|Lobby")
	void server_set_ready(bool in_ready);

	/** 서버/클라: 이 플레이어의 준비 상태를 조회함 **/
	UFUNCTION(BlueprintPure, Category = "QT|Lobby")
	bool is_ready() const;

	/** 서버 전용. 양수의 분노 게이지. MAX = 100 **/
	void auth_add_anger_gauge(int32 in_amount);

	/** 서버 전용. 처음 퇴사 가능 상태가 될 때의 서버 시각을 저장 **/
	void auth_set_quit_ready(double in_ready_server_time);

	/** 서버,클라: 조회하는 현재 게이지. 누적 점수 **/
	UFUNCTION(BlueprintPure, Category = "QT|Gauge")
	int32 get_anger_gauge() const;

	/** 서버,클라: 조회하는 퇴사 가능 여부. 도달 시 true **/
	UFUNCTION(BlueprintPure, Category = "QT|Gauge")
	bool is_quit_ready() const;

	/** 서버,클라: 최초 기준치 도달 서버 시각. 미도달이면 -1 **/
	UFUNCTION(BlueprintPure, Category = "QT|Gauge")
	double get_quit_ready_time() const;

	// 서버에서 이탈 당시 게이지와 최초 100 도달 시각만 복원한다.
	bool auth_restore_reconnect_progress(int32 in_gauge, bool in_quit_ready, double in_quit_ready_time);

	/** 서버 전용. 확정된 미션 완료를 한 번 기록함 **/
	void auth_record_mission_completed();

	/** 서버 전용. 유효한 몸통박치기 시도를 한 번 기록함 **/
	void auth_record_body_slam_attempt();

	/** 서버 전용. 몸통박치기로 한 명 이상 맞힌 시도를 한 번 기록함 **/
	void auth_record_body_slam_hit();

	/** 서버 전용. 부장에게 실제 적용받은 스턴을 한 번 기록함 **/
	void auth_record_boss_stun_received();

	/** 서버 전용. 같은 매치에 재접속한 플레이어의 통계만 복원함 **/
	bool auth_restore_match_stats(int32 in_missions_completed, int32 in_body_slam_attempts, int32 in_body_slam_hits, int32 in_boss_stuns_received);

	/** 서버/클라: 결과 생성용 통계 조회 **/
	UFUNCTION(BlueprintPure, Category = "QT|Result")
	int32 get_missions_completed() const;

	UFUNCTION(BlueprintPure, Category = "QT|Result")
	int32 get_body_slam_attempts() const;

	UFUNCTION(BlueprintPure, Category = "QT|Result")
	int32 get_body_slam_hits() const;

	UFUNCTION(BlueprintPure, Category = "QT|Result")
	int32 get_boss_stuns_received() const;

	/** 서버 전용. 빈 칸에 일반 또는 미션 아이템 하나를 저장함 **/
	bool auth_store_item(UItemDefinition* in_item_definition, AItemPickup* in_source_pickup = nullptr);

	/** 서버 전용. 맵 액터 제거에 실패했을 때 방금 저장한 아이템을 되돌림 **/
	void auth_undo_item_store(UItemDefinition* in_item_definition);

	/** 서버 전용. 일반 아이템의 재등장 대기를 시작함 **/
	bool auth_begin_general_item_drop();

	/** 서버 전용. 재등장 실패 시 보유를 유지하고 대기만 끝냄 **/
	void auth_cancel_general_item_drop();

	/** 서버 전용. 재등장 성공 시 일반 아이템 칸을 비움 **/
	void auth_complete_general_item_drop();

	/** 서버 전용. 일반 아이템을 주운 액터의 클래스를 조회함 **/
	TSubclassOf<AItemPickup> get_general_item_pickup_class() const;

	/** 서버 전용. 일반 아이템을 주운 액터의 원래 위치를 조회함 **/
	FTransform get_general_item_spawn_transform() const;

	/** 서버,클라: 일반 아이템 재등장 대기 여부. 실제 값은 서버에서만 사용함 **/
	bool is_general_item_drop_pending() const;

	/** 서버,클라: 현재 일반 아이템 칸을 조회함 **/
	UFUNCTION(BlueprintPure, Category = "QT|Item")
	UItemDefinition* get_general_item() const;

	/** 서버,클라: 현재 미션 아이템 칸을 조회함 **/
	UFUNCTION(BlueprintPure, Category = "QT|Item")
	UItemDefinition* get_mission_item() const;

	/** 해당 MissionId의 미션 아이템을 보유 중이면 true. 판정에는 서버에서 호출함 **/
	UFUNCTION(BlueprintPure, Category = "QT|Item")
	bool has_mission_item(FName in_mission_id) const;

	/** 서버 전용. 방금 사용한 일반 아이템을 칸에서 제거함 **/
	bool auth_consume_general_item(UItemDefinition* in_expected_item);

	/** 서버 전용. 요구 ID의 미션 아이템을 소모하고 재스폰 정보 반환 **/
	bool auth_take_mission_item(
		FName in_required_item_id,
		UItemDefinition*& out_item_definition,
		TSubclassOf<AItemPickup>& out_pickup_class,
		FTransform& out_spawn_transform
	);

	// 서버 GameMode가 Logout에서 등록된 식별값을 조회한다.
	const FString& auth_get_reconnect_id() const;

protected:
	/** 서버 전용 RPC. 소유 클라이언트가 고른 닉네임을 서버에 전달함 **/
	UFUNCTION(Server, Reliable)
	void server_set_nickname(const FString& in_nickname);

	// 소유 클라이언트가 이번 실행의 식별값을 서버에 제출한다.
	UFUNCTION(Server, Reliable)
	void server_submit_reconnect_id(const FString& in_reconnect_id);

	/** 서버,클라: 게이지 변경을 GameState로. 서버는 변경 직후 직 호출 **/
	UFUNCTION()
	void on_rep_anger_gauge();

	/** 서버,클라: 최초 퇴사 가능 상태를 GameState로. 서버는 변경 직후 직접 호출 **/
	UFUNCTION()
	void on_rep_quit_ready();

	/** 서버가 변경하고 모든 클라이언트에 복제하는 로비 준비 상태 **/
	UPROPERTY(ReplicatedUsing = on_rep_ready)
	bool ready = false;

	UFUNCTION()
	void on_rep_ready();

	/** 서버 변경, 클라이언트에 복제하는 누적 게이지 **/
	UPROPERTY(ReplicatedUsing = on_rep_anger_gauge)
	int32 anger_gauge = 0;

	/** 서버 변경, 클라이언트에 복제하는 퇴사 가능 여부 **/
	UPROPERTY(ReplicatedUsing = on_rep_quit_ready)
	bool quit_ready = false;

	/** 최초 기준치 도달 서버 시각. 미도달이면 -1 **/
	UPROPERTY(Replicated)
	double quit_ready_time = -1.0;

	/** 서버가 저장하고 클라이언트에 복제하는 일반 아이템 한 칸 **/
	UPROPERTY(Replicated)
	TObjectPtr<UItemDefinition> general_item = nullptr;

	/** 서버가 저장하고 클라이언트에 복제하는 미션 아이템 한 칸 **/
	UPROPERTY(Replicated)
	TObjectPtr<UItemDefinition> mission_item = nullptr;

	/** 일반 아이템을 주운 맵 액터의 클래스. 서버에서만 사용함 **/
	UPROPERTY()
	TSubclassOf<AItemPickup> general_item_pickup_class;

	/** 일반 아이템을 주운 맵 액터의 원래 위치. 서버에서만 사용함 **/
	FTransform general_item_spawn_transform;

	/** 재등장 대기 중 같은 칸의 G 처리를 막음. 서버에서만 사용함 **/
	bool general_item_drop_pending = false;

	/** 미션 아이템을 주운 맵 액터의 클래스. 서버에서만 사용함 **/
	UPROPERTY()
	TSubclassOf<AItemPickup> mission_item_pickup_class;

	/** 미션 아이템을 주운 맵 액터의 원래 위치. 서버에서만 사용함 **/
	FTransform mission_item_spawn_transform;

	/** 클라 로컬. 초기화가 여러 번 호출되어도 닉네임 요청은 한 번만 보냄 **/
	bool nickname_submission_sent = false;

	// 서버에서 최초 닉네임 제출과 경기 중 변경 요청을 구분한다.
	bool initial_nickname_submitted = false;

	// 서버에 등록된 식별값. 복제하거나 로그에 출력하지 않는다.
	FString server_reconnect_id;

	/** 이번 매치의 결과 통계. 서버에서 누적하고 결과 생성 시 FQTPlayerResult에 복사한다 **/
	int32 missions_completed = 0;
	int32 body_slam_attempts = 0;
	int32 body_slam_hits = 0;
	int32 boss_stuns_received = 0;
};
