#include "QTGameInstance.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Guid.h"
#include "QTGameState.h"
#include "QTPlayerState.h"

namespace
{
	/** 이번 직접 IP 연결에서 사용할 기본 포트 **/
	constexpr int32 qt_default_port = 7777;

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

	UE_LOG(LogTemp, Log, TEXT("!! 닉네임 생성: %s"), *nickname);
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

	if (!IsValid(world) || !IsValid(local_controller) || !local_controller->IsLocalController() || world->GetNetMode() != NM_Standalone)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 방 만들기 거부: 단독 실행 중인 로컬 메뉴에서만 시작할 수 있습니다."));
		return false;
	}

	/** MainMap을 리슨 서버로 다시 열고, GameInstance에 방 진입 요청을 기억함 **/
	room_entry_requested = true;

	UE_LOG(LogTemp, Log, TEXT("!! 리슨 서버 열기 요청: /Game/Level/MainMap?listen"));
	UGameplayStatics::OpenLevel(world, FName(TEXT("/Game/Level/MainMap")), true, TEXT("listen"));

	return true;
}

bool UQTGameInstance::join_room_by_ip(const FString& in_address)
{
	UWorld* world = GetWorld();
	APlayerController* local_controller = GetFirstLocalPlayerController(world);

	if (!IsValid(world) || !IsValid(local_controller) || !local_controller->IsLocalController() || world->GetNetMode() != NM_Standalone)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! IP 참가 거부: 단독 실행 중인 로컬 메뉴에서만 시작할 수 있습니다."));
		return false;
	}

	FString connect_address;

	if (!make_ipv4_connect_address(in_address, connect_address))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! IP 참가 거부: IPv4 주소 형식이 올바르지 않습니다."));
		return false;
	}

	room_entry_requested = true;

	UE_LOG(LogTemp, Log, TEXT("!! IP 참가 요청: %s"), *connect_address);
	local_controller->ClientTravel(connect_address, TRAVEL_Absolute);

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

bool UQTGameInstance::has_shown_tutorial_this_run() const
{
	return tutorial_shown_this_run;
}

void UQTGameInstance::mark_tutorial_shown_this_run()
{
	tutorial_shown_this_run = true;
}
