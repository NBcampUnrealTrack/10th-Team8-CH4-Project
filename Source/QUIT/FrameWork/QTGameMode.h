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

struct FQTMatchResult;

/** 서버용. 플레이어 매치 **/
UCLASS()
class QUIT_API AQTGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AQTGameMode();

	/** 플레이어 입장 후 현재 인원과 매치 시작 조건을 확인**/
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** 서버에서 플레이어 폰을 만든 뒤 사직서 줍기 신호를 연결함 **/
	virtual void RestartPlayer(AController* NewPlayer) override;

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

protected:
	/** 기본 인원 4명 -> BP의 Class Default 에서 수정해서 테스트하세요 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "1"))
	int32 min_players_to_start = 4;

	/**	매치 카운트 다운  **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "0.01"))
	float start_delay = 3.0f;

	/** 매치 제한 시간이며 기본값은 720초. 서버가 종료 시각을 정할 때 사용 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "1.0"))
	double match_duration = 720.0;

	/** 최소 인원 충족 시 시작 타이머 **/
	void try_start_match();

	/** 시작 직전에 인원을 다시 확인하고 Waiting -> Playing 변경 **/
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

	/** 서버에서 G키 신호를 받아 일반 아이템 재등장을 예약함 **/
	UFUNCTION()
	void on_drop_item_pressed(AQUITCharacter* in_character);

	/** 서버에서 Q키 신호를 받아 일반 아이템 효과를 실행함 **/
	UFUNCTION()
	void on_use_item_pressed(AQUITCharacter* in_character);

	/** 서버에서 기다린 뒤 일반 아이템을 원래 위치에 다시 생성함 **/
	void finish_general_item_drop(TWeakObjectPtr<AQTPlayerState> in_player_state);

	/** 테스트용 일반 아이템 원위치 재등장 대기 시간 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "0.01"))
	float general_item_respawn_delay = 0.1f;

	/** 서버가 줍기 성공 시 기억하는 맵의 사직서 액터 **/
	TWeakObjectPtr<AActor> letter_actor;

	/** 제한 시간 확인 간격 **/
	UPROPERTY(EditDefaultsOnly, Category = "QT|Settings", meta = (ClampMin = "0.01"))
	float timer_check_interval = 0.1f;

	/** 진행 중인 매치의 시간 확인 타이머 **/
	FTimerHandle match_timer_handle;

	/** 예약된 매치 시작 타이머 **/
	FTimerHandle start_timer_handle;

	/** 시간 종료 시 현재 플레이어들의 순위 표시 **/
	FQTMatchResult build_time_up_result(AQTGameState* in_game_state);
};
