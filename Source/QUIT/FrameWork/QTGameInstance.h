#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/GameInstance.h"

#include "QTGameInstance.generated.h"

class UNetDriver;
class UWorld;

DECLARE_MULTICAST_DELEGATE_OneParam(FQTOnRoomEntryFailed, const FText&);

/** 게임을 실행하는 동안 유지할 로컬 정보를 관리함 **/
UCLASS()
class QUIT_API UQTGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** 기본 닉네임 후보의 기본값을 설정함 **/
	UQTGameInstance();

	/** 실행할 때 기본 닉네임을 한 번 생성함 **/
	virtual void Init() override;

	/** 엔진 실패 이벤트 연결을 해제함 **/
	virtual void Shutdown() override;

	/** 월드가 바뀐 뒤 로컬 메인 메뉴에 돌아왔다면 이전 방 요청 기록을 정리함 **/
	virtual void OnWorldChanged(UWorld* OldWorld, UWorld* NewWorld) override;

	/** 현재 표시 중인 메뉴에 접속 실패를 알림 **/
	FQTOnRoomEntryFailed on_room_entry_failed;

	/** 메뉴 위젯이 재생성된 경우 보관해 둔 실패 문구를 가져옴 **/
	FText take_room_entry_failure_message();

	/** 로컬 닉네임을 저장하고, 대기실에 있다면 자기 PlayerState에 제출함 **/
	UFUNCTION(BlueprintCallable, Category = "QT|Nickname")
	void set_nickname(const FString& in_nickname);

	/** 현재 실행 중 저장된 로컬 닉네임 **/
	UFUNCTION(BlueprintPure, Category = "QT|Nickname")
	FString get_nickname() const;

	// 게임을 켜 둔 동안에만 유지하는 로컬 접속 식별값.
	const FString& get_reconnect_id() const;

	/** MainMap을 리슨 서버로 다시 여는 요청을 시작함. true는 접속 성공 확정이 아님 **/
	UFUNCTION(BlueprintCallable, Category = "QT|Room")
	bool host_room();

	/** 입력한 IPv4 주소로 접속을 요청함. true는 접속 성공 확정이 아님 **/
	UFUNCTION(BlueprintCallable, Category = "QT|Room")
	bool join_room_by_ip(const FString& in_address);

	/** 방 만들기/참가를 요청했고 현재 리슨 서버 또는 클라이언트 월드에 있는지 확인함 **/
	UFUNCTION(BlueprintPure, Category = "QT|Room")
	bool is_in_room() const;

	/** 방 진입 요청 기록만 정리함. 실제 연결 종료나 맵 이동은 호출하는 쪽에서 처리해야 함 **/
	UFUNCTION(BlueprintCallable, Category = "QT|Room")
	void clear_room_entry_request();

	/** 이번 게임 실행에서 튜토리얼 팝업을 이미 표시했는지 **/
	bool has_shown_tutorial_this_run() const;

	/** 실제로 팝업을 표시한 뒤 호출한다. 다음 실행에서는 다시 false로 시작한다. **/
	void mark_tutorial_shown_this_run();

protected:
	/** 월드 타이머와 별개로 IP 참가의 실제 경과 시간을 검사함 **/
	bool tick_join_timeout(float in_delta_seconds);

	/** 메뉴 위젯이 맵 이동으로 교체되어도 실패 문구를 전달하기 위해 보관 **/
	UPROPERTY(Transient)
	FText pending_room_entry_failure_message;


	/** IP 참가 제한 감시를 해제함. 티커 콜백 내부에서는 직접 호출하지 않음 **/
	void stop_join_timeout_watch();

	/** IP 참가 제한 감시에만 사용하는 코어 티커 핸들 **/
	FTSTicker::FDelegateHandle join_timeout_ticker_handle;

	/** IP 참가를 시작한 실제 시각. 게임 시간이나 월드 시간에 의존하지 않음 **/
	double join_started_real_seconds = 0.0;

	/** IP 참가를 시작했던 메뉴 월드 **/
	TWeakObjectPtr<UWorld> joining_menu_world;

	/** 접속 실패 시 방 진입 요청 기록을 정리함 **/
	void handle_network_failure(
		UWorld* in_world,
		UNetDriver* in_net_driver,
		ENetworkFailure::Type in_failure_type,
		const FString& in_error_string);

	/** 맵 이동 실패 시 방 진입 요청 기록을 정리함 **/
	void handle_travel_failure(
		UWorld* in_world,
		ETravelFailure::Type in_failure_type,
		const FString& in_error_string);

	/** 기본 닉네임을 만들 때 무작위로 선택할 이름 목록 **/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "QT|Nickname")
	TArray<FString> default_nicknames;

	/** 디스크에 저장하거나 네트워크로 복제하지 않는 로컬 닉네임 **/
	UPROPERTY(Transient)
	FString nickname;

	// 디스크에 저장하지 않음. 게임 프로세스가 종료되면 사라짐.
	UPROPERTY(Transient)
	FString reconnect_id;

	/** MainMap을 다시 열어도 로컬 화면의 방 진입 요청 상태를 유지함 **/
	UPROPERTY(Transient)
	bool room_entry_requested = false;

	/** 이번 실행에서 튜토리얼 팝업을 표시했는지. SaveGame에는 저장하지 않음. **/
	UPROPERTY(Transient)
	bool tutorial_shown_this_run = false;
};
