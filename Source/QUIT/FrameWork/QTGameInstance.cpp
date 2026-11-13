#include "QTGameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "QTGameState.h"
#include "QTPlayerState.h"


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

	/** 후보가 하나도 없으면 기본 이름으로 사용함 **/
	const FString selected_name = valid_nicknames.IsEmpty()
		? TEXT("팔자좋조")
		: valid_nicknames[FMath::RandRange(0, valid_nicknames.Num() - 1)];

	const int32 random_number = FMath::RandRange(1000, 9999);
	nickname = FString::Printf(
		TEXT("%s%d"),
		*selected_name,
		random_number
	);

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
	AQTGameState* game_state = world
		? world->GetGameState<AQTGameState>()
		: nullptr;

	/** 게임에 들어와 있다면 대기 중일 때만 변경. 참가 전 메뉴에서는 저장 가능 **/
	if (IsValid(game_state)
		&& game_state->get_match_phase() != EQTMatchPhase::WaitingToStart)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! 닉네임 변경 거부: 대기실 상태가 아닙니다."));
		return;
	}

	nickname = trimmed_nickname;

	/** 위젯 제작 후 연결 대기실 닉네임 입력 확정 버튼 -> UQTGameInstance::set_nickname(입력한문자열)을 호출하면 됨.	**/

	 /** 아직 PlayerState가 없다면 로컬에 보관하고, 입장 시 제출 **/
	APlayerController* local_controller =
		GetFirstLocalPlayerController(world);

	AQTPlayerState* local_player_state = IsValid(local_controller)
		? local_controller->GetPlayerState<AQTPlayerState>()
		: nullptr;

	if (IsValid(local_player_state))
	{
		local_player_state->submit_local_nickname(nickname);
	}

	UE_LOG(LogTemp, Log,
		TEXT("!! 닉네임 선택: %s"), *nickname);
}


FString UQTGameInstance::get_nickname() const
{
	return nickname;
}
