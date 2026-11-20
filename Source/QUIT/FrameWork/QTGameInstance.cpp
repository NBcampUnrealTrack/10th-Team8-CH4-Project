#include "QTGameInstance.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Guid.h"
#include "QTGameState.h"
#include "QTPlayerState.h"

namespace
{
	/** 이번 직접 IP 연결에서 사용할 기본 포트 **/
	constexpr int32 qt_default_port = 7777;

	/** IP 참가를 기다릴 최대 실제 시간 **/
	constexpr double qt_join_timeout_seconds = 10.0;

	/** 숫자만으로 구성되었는지 확인함 **/
	bool is_decimal_digits(const FString& in_text)
	{
		if (in_text.IsEmpty())
		{
			return false;
		}

		for (const TCHAR character : in_text)
		{
			if (character < TEXT('0') || character > TEXT('9'))
			{
				return false;
			}
		}

		return true;
	}

	/** 입력한 IPv4 주소를 접속 URL로 정리함 **/
	bool make_ipv4_connect_address(const FString& in_address, FString& out_address)
	{
		out_address.Empty();

		const FString trimmed_address = in_address.TrimStartAndEnd();

		if (trimmed_address.IsEmpty())
		{
			return false;
		}

		FString ip_part = trimmed_address;
		FString port_part;

		if (trimmed_address.Contains(TEXT(":")))
		{
			if (!trimmed_address.Split(TEXT(":"), &ip_part, &port_part) || port_part.Contains(TEXT(":")))
			{
				return false;
			}
		}

		TArray<FString> octets;
		ip_part.ParseIntoArray(octets, TEXT("."), false);

		if (octets.Num() != 4)
		{
			return false;
		}

		for (const FString& octet : octets)
		{
			if (!is_decimal_digits(octet) || octet.Len() > 3)
			{
				return false;
			}

			const int32 value = FCString::Atoi(*octet);

			if (value < 0 || value > 255)
			{
				return false;
			}
		}

		int32 port = qt_default_port;

		if (trimmed_address.Contains(TEXT(":")))
		{
			if (!is_decimal_digits(port_part) || port_part.Len() > 5)
			{
				return false;
			}

			port = FCString::Atoi(*port_part);

			if (port < 1 || port > 65535)
			{
				return false;
			}
		}

		out_address = FString::Printf(TEXT("%s:%d"), *ip_part, port);
		return true;
	}
}

UQTGameInstance::UQTGameInstance()
{
	/** 에디터에서 후보를 추가하거나 교체할 수 있는 초기 목록 **/
	default_nicknames = {
		TEXT("콩2잉"),
		TEXT("재수"),
		TEXT("프로머지러"),
		TEXT("퇴사를품은자"),
		TEXT("깃충돌유발자"),
		TEXT("에러해결사"),
		TEXT("TIL장인"),
		TEXT("코드리뷰어"),
		TEXT("디버깅마스터"),
		TEXT("새벽코딩"),
	};
}

void UQTGameInstance::Init()
{
	Super::Init();

	/** 빈 항목은 랜덤 선택 대상에서 제외함 **/
	TArray<FString> valid_nicknames;

	for (const FString& candidate : default_nicknames)
	{
		const FString trimmed_candidate = candidate.TrimStartAndEnd();

		if (!trimmed_candidate.IsEmpty())
		{
			valid_nicknames.Add(trimmed_candidate);
		}
	}

	/** 후보가 하나도 없으면 기본 이름을 사용함 **/
	const FString selected_name = valid_nicknames.IsEmpty()
		? TEXT("팔자좋조")
		: valid_nicknames[FMath::RandRange(0, valid_nicknames.Num() - 1)];

	const int32 random_number = FMath::RandRange(1000, 9999);
	nickname = FString::Printf(TEXT("%s%d"), *selected_name, random_number);
	room_entry_requested = false;
	tutorial_shown_this_run = false;

	// 맵 이동에는 유지되지만 게임을 다시 실행하면 새 값이 만들어진다.
	reconnect_id = FGuid::NewGuid().ToString(EGuidFormats::Digits);

	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UQTGameInstance::handle_network_failure);
		GEngine->OnTravelFailure().AddUObject(this, &UQTGameInstance::handle_travel_failure);
	}

	UE_LOG(LogTemp, Log, TEXT("!! 닉네임 생성: %s"), *nickname);
}

void UQTGameInstance::Shutdown()
{
	stop_join_timeout_watch();

	if (GEngine)
	{
		GEngine->OnNetworkFailure().RemoveAll(this);
		GEngine->OnTravelFailure().RemoveAll(this);
	}

	Super::Shutdown();
}

void UQTGameInstance::OnWorldChanged(UWorld* OldWorld, UWorld* NewWorld)
{
	Super::OnWorldChanged(OldWorld, NewWorld);

	if (!IsValid(NewWorld))
	{
		return;
	}

	// 참가를 시작한 메뉴와 다른 실제 게임 맵에 도착했으면
	// 더 이상 이 IP 참가 요청의 10초 제한을 적용하지 않는다.
	if (join_timeout_ticker_handle.IsValid()
		&& joining_menu_world.IsValid()
		&& NewWorld != joining_menu_world.Get()
		&& NewWorld->GetMapName().EndsWith(TEXT("MainMap")))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! [방진단][JOIN SUCCESS] MainMap 월드로 이동 / 이전: %s / 현재: %s / 참가 제한 감시 해제"),
			*GetNameSafe(OldWorld),
			*GetNameSafe(NewWorld));

		stop_join_timeout_watch();
	}

	// PIE에서는 맵 이름 앞에 UEDPIE_0_ 같은 접두어가 붙는다.
	const bool bLocalMainMenu =
		NewWorld->GetMapName().EndsWith(TEXT("L_MainMenu"))
		&& NewWorld->GetNetMode() == NM_Standalone;

	// 기존 정책: 어떤 이유로든 로컬 메뉴로 돌아왔으면 이전 방 요청 기록을 해제한다.
	if (bLocalMainMenu && room_entry_requested)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! [방진단][MENU RETURN] 로컬 메뉴 월드로 복귀 / 이전 월드: %s / 새 월드: %s / 이전 요청중: 1"),
			*GetNameSafe(OldWorld),
			*GetNameSafe(NewWorld));

		clear_room_entry_request();
	}
}

void UQTGameInstance::set_nickname(const FString& in_nickname)
{
	const FString trimmed_nickname = in_nickname.TrimStartAndEnd();

	if (trimmed_nickname.IsEmpty())
	{
		return;
	}

	UWorld* world = GetWorld();
	AQTGameState* game_state = world ? world->GetGameState<AQTGameState>() : nullptr;

	/** 게임에 들어와 있다면 대기 중일 때만 변경. 메뉴에서는 저장 가능 **/
	if (IsValid(game_state) && game_state->get_match_phase() != EQTMatchPhase::WaitingToStart)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 닉네임 변경 거부: 대기실 상태가 아닙니다."));
		return;
	}

	nickname = trimmed_nickname;

	/**
	 * WBP_MainMenu 또는 향후 로비 닉네임 입력 확정 버튼에서
	 * UQTGameInstance::set_nickname(입력한문자열)을 호출하면 됨.
	 */

	 /** PlayerState가 없다면 로컬에 보관하고, 입장 시 제출 **/
	APlayerController* local_controller = GetFirstLocalPlayerController(world);
	AQTPlayerState* local_player_state = IsValid(local_controller)
		? local_controller->GetPlayerState<AQTPlayerState>()
		: nullptr;

	if (IsValid(local_player_state))
	{
		local_player_state->submit_local_nickname(nickname);
	}

	UE_LOG(LogTemp, Log, TEXT("!! 닉네임 선택: %s"), *nickname);
}

FString UQTGameInstance::get_nickname() const
{
	return nickname;
}

const FString& UQTGameInstance::get_reconnect_id() const
{
	return reconnect_id;
}

bool UQTGameInstance::host_room()
{
	UWorld* world = GetWorld();
	APlayerController* local_controller = GetFirstLocalPlayerController(world);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][HOST 01] 요청 진입 / World: %s / Map: %s / NetMode: %d / PC: %s / Local: %d / 요청중: %d"),
		*GetNameSafe(world),
		world ? *world->GetMapName() : TEXT("None"),
		world ? static_cast<int32>(world->GetNetMode()) : INDEX_NONE,
		*GetNameSafe(local_controller),
		IsValid(local_controller) && local_controller->IsLocalController() ? 1 : 0,
		room_entry_requested ? 1 : 0);

	if (!IsValid(world)
		|| !IsValid(local_controller)
		|| !local_controller->IsLocalController()
		|| world->GetNetMode() != NM_Standalone)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 방 만들기 거부: 단독 실행 중인 로컬 메뉴에서만 시작할 수 있습니다."));
		return false;
	}

	/** 이동 요청을 이미 했다면 월드가 아직 단독 실행이어도 다시 요청하지 않음 **/
	if (room_entry_requested)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 방 만들기 거부: 이전 방 진입 요청을 처리 중이거나 이미 방에 들어갔습니다."));
		return false;
	}

	/** MainMap을 리슨 서버로 다시 열고, GameInstance에 방 진입 요청을 기억함 **/
	pending_room_entry_failure_message = FText::GetEmpty();
	room_entry_requested = true;

	UE_LOG(LogTemp, Log, TEXT("!! 리슨 서버 열기 요청: /Game/Level/MainMap?listen"));
	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][HOST 02] OpenLevel 호출 직전 / Target: /Game/Level/MainMap?listen / 요청중: %d"),
		room_entry_requested ? 1 : 0);

	UGameplayStatics::OpenLevel(world, FName(TEXT("/Game/Level/MainMap")), true, TEXT("listen"));

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][HOST 03] OpenLevel 호출 반환 / 리슨 성공 확정 아님 / 요청중: %d"),
		room_entry_requested ? 1 : 0);

	return true;
}

bool UQTGameInstance::join_room_by_ip(const FString& in_address)
{
	UWorld* world = GetWorld();
	APlayerController* local_controller = GetFirstLocalPlayerController(world);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN 01] 요청 진입 / World: %s / Map: %s / NetMode: %d / PC: %s / Local: %d / 요청중: %d / 입력주소: %s"),
		*GetNameSafe(world),
		world ? *world->GetMapName() : TEXT("None"),
		world ? static_cast<int32>(world->GetNetMode()) : INDEX_NONE,
		*GetNameSafe(local_controller),
		IsValid(local_controller) && local_controller->IsLocalController() ? 1 : 0,
		room_entry_requested ? 1 : 0,
		*in_address);

	if (!IsValid(world)
		|| !IsValid(local_controller)
		|| !local_controller->IsLocalController()
		|| world->GetNetMode() != NM_Standalone)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! IP 참가 거부: 단독 실행 중인 로컬 메뉴에서만 시작할 수 있습니다."));
		return false;
	}

	/** 진행 중인 IP 참가뿐 아니라 방 만들기 요청과도 겹치지 않도록 함 **/
	if (room_entry_requested)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! IP 참가 거부: 이전 방 진입 요청을 처리 중이거나 이미 방에 들어갔습니다."));
		return false;
	}

	FString connect_address;

	if (!make_ipv4_connect_address(in_address, connect_address))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! IP 참가 거부: IPv4 주소 형식이 올바르지 않습니다."));
		return false;
	}

	pending_room_entry_failure_message = FText::GetEmpty();
	room_entry_requested = true;
	joining_menu_world = world;
	join_started_real_seconds = FPlatformTime::Seconds();

	// 코어 티커에서 실제 경과 시간을 검사한다. 메뉴 월드의 게임 타이머에 의존하지 않는다.
	join_timeout_ticker_handle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UQTGameInstance::tick_join_timeout),
		0.1f);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN LIMIT START] 10초 접속 제한 시작 / World: %s / Ticker: %d"),
		*GetNameSafe(world),
		join_timeout_ticker_handle.IsValid() ? 1 : 0);

	UE_LOG(LogTemp, Log, TEXT("!! IP 참가 요청: %s"), *connect_address);
	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN 02] ClientTravel 호출 직전 / 주소: %s / 요청중: %d"),
		*connect_address,
		room_entry_requested ? 1 : 0);

	local_controller->ClientTravel(connect_address, TRAVEL_Absolute);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN 03] ClientTravel 호출 반환 / 접속 성공 확정 아님 / 주소: %s"),
		*connect_address);

	return true;
}

bool UQTGameInstance::is_in_room() const
{
	if (!room_entry_requested)
	{
		return false;
	}

	const UWorld* world = GetWorld();

	if (!IsValid(world))
	{
		return false;
	}

	/** 버튼 클릭만으로 접속 성공이라 판단하지 않고 현재 월드의 네트워크 모드도 확인함 **/
	return world->GetNetMode() == NM_ListenServer || world->GetNetMode() == NM_Client;
}

void UQTGameInstance::stop_join_timeout_watch()
{
	if (join_timeout_ticker_handle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(join_timeout_ticker_handle);
		join_timeout_ticker_handle = FTSTicker::FDelegateHandle();
	}

	joining_menu_world.Reset();
	join_started_real_seconds = 0.0;
}

void UQTGameInstance::clear_room_entry_request()
{
	stop_join_timeout_watch();

	room_entry_requested = false;
	UE_LOG(LogTemp, Log, TEXT("!! 로컬 방 진입 요청 기록 정리"));
}

bool UQTGameInstance::tick_join_timeout(float in_delta_seconds)
{
	(void)in_delta_seconds;

	if (!room_entry_requested)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! [방진단][JOIN LIMIT STOP] 방 진입 요청 기록이 이미 정리됨"));

		// 실행 중인 티커에서 RemoveTicker를 호출하지 않는다.
		join_timeout_ticker_handle = FTSTicker::FDelegateHandle();
		joining_menu_world.Reset();
		join_started_real_seconds = 0.0;
		return false;
	}

	UWorld* current_world = GetWorld();

	// 실제 게임 맵에 도착했으면 제한 시간이 지나더라도 연결을 끊지 않는다.
	if (IsValid(current_world)
		&& current_world->GetMapName().EndsWith(TEXT("MainMap")))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! [방진단][JOIN LIMIT STOP] MainMap 도착 확인 / World: %s / NetMode: %d"),
			*GetNameSafe(current_world),
			static_cast<int32>(current_world->GetNetMode()));

		join_timeout_ticker_handle = FTSTicker::FDelegateHandle();
		joining_menu_world.Reset();
		join_started_real_seconds = 0.0;
		return false;
	}

	const double elapsed_seconds = FPlatformTime::Seconds() - join_started_real_seconds;

	if (elapsed_seconds < qt_join_timeout_seconds)
	{
		return true;
	}

	// 콜백 내부에서는 현재 실행 중인 티커를 RemoveTicker하지 않도록 핸들만 비운다.
	join_timeout_ticker_handle = FTSTicker::FDelegateHandle();

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN 10S TIMEOUT] %.2f초 경과 / CurrentWorld: %s / MenuWorld: %s / 접속 취소"),
		elapsed_seconds,
		*GetNameSafe(current_world),
		*GetNameSafe(joining_menu_world.Get()));

	UWorld* cancel_world = joining_menu_world.Get();

	if (!IsValid(cancel_world))
	{
		cancel_world = current_world;
	}

	// 접속 중인 메뉴 월드는 NM_Client로 보일 수 있다.
	// 따라서 NM_Standalone 검사는 하지 않는다.
	if (!IsValid(cancel_world)
		|| !cancel_world->GetMapName().EndsWith(TEXT("L_MainMenu")))
	{
		UE_LOG(LogTemp, Error,
			TEXT("!! [방진단][JOIN CANCEL FAILED] 취소할 메뉴 월드를 찾지 못함 / CurrentWorld: %s / CancelWorld: %s"),
			*GetNameSafe(current_world),
			*GetNameSafe(cancel_world));

		clear_room_entry_request();
		return false;
	}

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN NO RESPONSE] 10초 동안 서버 응답 없음 / 방 없음·통신 불가 구분 불가 / World: %s / NetMode: %d"),
		*GetNameSafe(cancel_world),
		static_cast<int32>(cancel_world->GetNetMode()));

	const FText timeout_message =
		FText::FromString(TEXT("접속 시간이 초과됐어요."));

	// 취소 과정에서 실패 콜백이 다시 들어와도 같은 요청을 중복 처리하지 않도록
	// 로컬 요청 상태를 먼저 정리한다. 실패 문구는 별도로 유지한다.
	pending_room_entry_failure_message = timeout_message;
	clear_room_entry_request();

	if (!GEngine)
	{
		UE_LOG(LogTemp, Error,
			TEXT("!! [방진단][JOIN CANCEL FAILED] GEngine이 없어 PendingNetDriver를 취소하지 못함"));
		return false;
	}

	GEngine->CancelPending(cancel_world);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN CANCEL REQUESTED] PendingNetDriver 접속 취소 호출 / World: %s"),
		*GetNameSafe(cancel_world));

	// 기존 위젯이 아직 살아 있다면 버튼과 문구를 즉시 복구한다.
	on_room_entry_failed.Broadcast(timeout_message);

	// 메뉴를 다시 열면 새 위젯도 위에 보관한 실패 문구를 읽을 수 있다.
	if (IsValid(cancel_world))
	{
		UGameplayStatics::OpenLevel(
			cancel_world,
			FName(TEXT("/Game/LSH/UI/Menu/L_MainMenu")));
	}

	return false;
}

void UQTGameInstance::handle_network_failure(
	UWorld* in_world,
	UNetDriver* in_net_driver,
	ENetworkFailure::Type in_failure_type,
	const FString& in_error_string)
{
	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][NET FAIL] Type: %d / Error: %s / EventWorld: %s / CurrentWorld: %s / NetDriver: %p / 요청중: %d"),
		static_cast<int32>(in_failure_type),
		*in_error_string,
		*GetNameSafe(in_world),
		*GetNameSafe(GetWorld()),
		static_cast<void*>(in_net_driver),
		room_entry_requested ? 1 : 0);

	if (in_failure_type == ENetworkFailure::ConnectionTimeout)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! [방진단][JOIN TIMEOUT] 엔진이 연결 제한 시간 초과를 보고함"));
	}

	/** 다른 PIE 월드에서 발생한 실패에는 이 GameInstance의 상태를 건드리지 않음 **/
	if (in_world && in_world != GetWorld())
	{
		return;
	}

	if (!room_entry_requested)
	{
		return;
	}

	const bool bRoomFull =
		in_error_string.Contains(TEXT("QUIT_ROOM_FULL"), ESearchCase::IgnoreCase);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN REJECT] 분류: %s / 엔진 사유: %s"),
		bRoomFull ? TEXT("방 인원 초과") : TEXT("기타 접속·통신 실패"),
		*in_error_string);

	const FText failure_message = bRoomFull
		? FText::FromString(TEXT("방의 인원이 꽉 찼어요."))
		: in_failure_type == ENetworkFailure::ConnectionTimeout
		? FText::FromString(TEXT("접속 시간이 초과됐어요."))
		: FText::FromString(TEXT("방에 접속하지 못했어요."));

	pending_room_entry_failure_message = failure_message;

	UE_LOG(LogTemp, Warning, TEXT("!! 방 접속 실패: %s"), *in_error_string);
	clear_room_entry_request();

	on_room_entry_failed.Broadcast(failure_message);
}

void UQTGameInstance::handle_travel_failure(
	UWorld* in_world,
	ETravelFailure::Type in_failure_type,
	const FString& in_error_string)
{
	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][TRAVEL FAIL] Type: %d / Error: %s / EventWorld: %s / CurrentWorld: %s / 요청중: %d"),
		static_cast<int32>(in_failure_type),
		*in_error_string,
		*GetNameSafe(in_world),
		*GetNameSafe(GetWorld()),
		room_entry_requested ? 1 : 0);

	/** 다른 PIE 월드에서 발생한 실패에는 이 GameInstance의 상태를 건드리지 않음 **/
	if (in_world && in_world != GetWorld())
	{
		return;
	}

	if (!room_entry_requested)
	{
		return;
	}

	const bool bRoomFull =
		in_error_string.Contains(TEXT("QUIT_ROOM_FULL"), ESearchCase::IgnoreCase);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][JOIN REJECT] 분류: %s / 엔진 사유: %s"),
		bRoomFull ? TEXT("방 인원 초과") : TEXT("기타 이동 실패"),
		*in_error_string);

	const FText failure_message = bRoomFull
		? FText::FromString(TEXT("방의 인원이 꽉 찼어요."))
		: FText::FromString(TEXT("방에 접속하지 못했어요."));

	pending_room_entry_failure_message = failure_message;

	UE_LOG(LogTemp, Warning, TEXT("!! 방 이동 실패: %s"), *in_error_string);
	clear_room_entry_request();

	on_room_entry_failed.Broadcast(failure_message);
}

bool UQTGameInstance::has_shown_tutorial_this_run() const
{
	return tutorial_shown_this_run;
}

void UQTGameInstance::mark_tutorial_shown_this_run()
{
	tutorial_shown_this_run = true;
}

FText UQTGameInstance::take_room_entry_failure_message()
{
	const FText result = pending_room_entry_failure_message;
	pending_room_entry_failure_message = FText::GetEmpty();
	return result;
}
