#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "QTGameMode.generated.h"

class AActor;
class AQTGameState;
class AQTPlayerState;
class AQUITCharacter;
class AItemPickup;
class UItemDefinition;

struct FQTMatchResult;

/** 서버가 미션 아이템 스폰 전까지 보관하는 작업 정보 **/
USTRUCT()
struct FQTMissionItemRespawnJob
{
	GENERATED_BODY()

	int32 job_id = INDEX_NONE;

	UPROPERTY()
	TObjectPtr<UItemDefinition> item_definition = nullptr;

	UPROPERTY()
	TSubclassOf<AItemPickup> pickup_class;

	FTransform spawn_transform = FTransform::Identity;
};

// 서버 GameMode가 이번 매치 동안만 보관하는 이탈자의 게이지 기록.
struct FQTReconnectProgress
{
	int32 anger_gauge = 0;
	bool quit_ready = false;
	double quit_ready_time = -1.0;
	FString player_name;

	int32 missions_completed = 0;
	int32 body_slam_attempts = 0;
	int32 body_slam_hits = 0;
	int32 boss_stuns_received = 0;
};

/** 서버용. 플레이어 매치 **/
UCLASS()
class QUIT_API AQTGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AQTGameMode();


		/** 서버에 도착한 로그인 요청의 기존 판정 결과와 방 상태를 진단함. 입장 규칙은 변경하지 않음 **/
	virtual void PreLogin(
		const FString& Options,
		const FString& Address,
		const FUniqueNetIdRepl& UniqueId,
		FString& ErrorMessage
	) override;

	
	/** 플레이어 입장 후 현 인원과 매치 시작 조건을 확인 **/
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** 플레이어가 나가면 보유 중인 사직서를 떨어뜨리고, 시작 예약과 남은 인원을 다시 확인 **/
	virtual void Logout(AController* Exiting) override;

	/** 서버에서 플레이어 폰을 만든 뒤 사직서 줍기 신호를 연결함 **/
	virtual void RestartPlayer(AController* NewPlayer) override;

	/** 서버 전용. 준비 상태가 바뀌면 시작 예약을 다시 판정함 **/
	void notify_player_ready_changed();

	// 소유 PlayerState가 보낸 실행 식별값을 서버에 등록하고, 기록이 있으면 복원한다.
	bool register_reconnect_player(AQTPlayerState* in_player, const FString& in_reconnect_id);

	/** 서버 전용. 플레이어가 가까운 사직서를 줍는지 판정함 **/
	UFUNCTION(BlueprintCallable, Category = "QT|Letter")
	bool try_pick_letter(APlayerController* in_player_controller, AActor* in_letter_actor);

	/** 서버 전용. 출구에 도착한 플레이어의 퇴사 성공을 판정하고 매치를 종료함 **/
	UFUNCTION(BlueprintCallable, Category = "QT|Exit")
	bool report_player_on_exit(APlayerController* in_player_controller);

	/** 서버 전용. 박치기 적중 시 사직서 보유자의 낙하 여부를 판정함 **/
	void report_player_skill_hit(
		APlayerController* in_attacker_controller,
		APlayerController* in_victim_controller
	);

	/** 서버 전용. 진행 중인 매치에서 플레이어에게 점수를 지급함 **/
	UFUNCTION(BlueprintCallable, Category = "QT|Gauge")
	bool add_anger_gauge(
		AQTPlayerState* in_player,
		int32 in_amount,
		FName in_mission_id
	);

	/**
	 * 서버 전용. 아이템 필요 미션의 성공 확정 시 호출할 API.
	 * 요구 ID의 미션 아이템을 소모하고 설정된 시간 뒤 원래 위치 스폰을 예약함.
	 */
	bool report_mission_item_completed(
		AQTPlayerState* in_player,
		FName in_required_item_id
	);

protected:
	/** 기본 인원 4명 -> BP의 Class Default에서 수정해서 테스트하세요 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "1"))
	int32 min_players_to_start = 4;

	/** 방에 동시에 참가할 수 있는 최대 인원. 시작 최소 인원과 별개 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "1"))
	int32 max_players_in_room = 4;


	/** 매치 시작 대기 시간 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "0.01"))
	float start_delay = 3.0f;

	/** 매치 제한 시간이며 기본값은 720초. 서버가 종료 시각을 정할 때 사용 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "1.0"))
	double match_duration = 720.0;

	/** 최소 인원 충족 및 전원 준비 여부를 확인하고 시작 타이머를 관리함 **/
	void try_start_match();

	/** 현 인원이 최소 인원 이상이고 전원 준비했는지 확인함 **/
	bool are_all_players_ready();

	/** 시작 직전에 인원과 준비 상태를 다시 확인하고 Waiting -> Playing 변경 **/
	void start_match();

	/** 진행 중인 매치의 제한 시간이 끝났는지 확인 **/
	void check_match_timer();

	/** 서버 전용. 진행 중인 매치에서 사직서가 풀리는 경과 비율 **/
	UPROPERTY(
		EditDefaultsOnly,
		Category = "QT|Settings",
		meta = (ClampMin = "0.0", ClampMax = "1.0")
	)
	float letter_release_ratio = 0.3f;

	/** 서버에서 캐릭터의 사직서 줍기 요청을 받아 GameMode 판정으로 연결함 **/
	UFUNCTION()
	void on_letter_pick_requested(AQUITCharacter* in_character, AActor* in_letter_actor);

	/** 서버에서 캐릭터의 박치기 적중 신호를 받아 낙하 판정으로 연결함 **/
	UFUNCTION()
	void on_body_slam_hit(
		AQUITCharacter* in_attacker,
		AQUITCharacter* in_victim
	);

	/** 서버에서 일반·미션 아이템 E키 줍기 요청을 처리함 **/
	UFUNCTION()
	void on_item_pick_requested(
		AQUITCharacter* in_character,
		AActor* in_item_actor
	);

	/** 서버에서 G키 신호를 받아 일반 아이템 등장을 예약함 **/
	UFUNCTION()
	void on_drop_item_pressed(AQUITCharacter* in_character);

	/** 서버에서 Q키 신호를 받아 일반 아이템 효과를 실행함 **/
	UFUNCTION()
	void on_use_item_pressed(AQUITCharacter* in_character);

	/** 서버에서 기다린 뒤 일반 아이템을 원래 위치에 다시 생성함 **/
	void finish_general_item_drop(TWeakObjectPtr<AQTPlayerState> in_player_state);

	/** 서버에서 예약한 미션 아이템을 원래 위치에 다시 생성함 **/
	void finish_mission_item_respawn(int32 in_job_id);

	/** 서버 전용. 로컬 호스트의 닉네임을 PlayerState 이름에 반영함 **/
	void apply_local_nickname(AController* in_controller);

	/** 테스트용 일반 아이템 원위치 등장 대기 시간 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "0.01"))
	float general_item_respawn_delay = 0.1f;

	/** 미션 완료로 소모한 아이템의 원위치 등장 대기 시간 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "0.01"))
	float mission_item_respawn_delay = 0.1f;

	/** 스폰 전까지 DA 참조를 유지하고 각 아이템의 원래 위치를 보관함 **/
	UPROPERTY()
	TArray<FQTMissionItemRespawnJob> pending_mission_item_respawns;

	/** 동시에 여러 미션 아이템이 소모되어도 작업을 구분하기 위한 번호 **/
	int32 next_mission_item_respawn_job_id = 0;

	/** 서버가 줍기 성공 시 기억하는 맵의 사직서 액터 **/
	TWeakObjectPtr<AActor> letter_actor;

	// 연결 중인 식별값과 PlayerState. 소유 중인 다른 플레이어의 식별값 사용을 거부한다.
	TMap<FString, TWeakObjectPtr<AQTPlayerState>> active_reconnect_players;

	// 이탈자 기록은 서버 메모리에서만 유지하고 새 매치가 시작되면 비운다.
	TMap<FString, FQTReconnectProgress> pending_reconnect_progress;

	/** 제한 시간 확인 간격 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "0.01"))
	float timer_check_interval = 0.1f;

	/** 진행 중인 매치의 시간 확인 타이머 **/
	FTimerHandle match_timer_handle;

	/** 예약된 매치 시작 타이머 **/
	FTimerHandle start_timer_handle;

	/** 시간 종료 시 현 플레이어들의 순위 표시 **/
	FQTMatchResult build_time_up_result(AQTGameState* in_game_state);
};
