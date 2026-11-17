#include "QTPlayerState.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Guid.h"
#include "QTGameInstance.h"
#include "QTGameMode.h"
#include "QTGameState.h"
#include "Net/UnrealNetwork.h"
#include "Item/ItemDefinition.h"
#include "Item/ItemPickup.h"

void AQTPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AQTPlayerState, ready); // lobby 준비 상태
	DOREPLIFETIME(AQTPlayerState, anger_gauge);
	DOREPLIFETIME(AQTPlayerState, quit_ready); // 분노 게이지 퇴사 가능 여부
	DOREPLIFETIME(AQTPlayerState, quit_ready_time); // 최초 퇴사 가능 시각
	DOREPLIFETIME(AQTPlayerState, general_item);
	DOREPLIFETIME(AQTPlayerState, mission_item);
}

void AQTPlayerState::submit_local_nickname(const FString& in_nickname)
{
	if (in_nickname.IsEmpty())
	{
		return;
	}

	/** 호스트는 자신의 PlayerState를 서버에서 바로 처리 **/
	if (HasAuthority())
	{
		server_set_nickname_Implementation(in_nickname);
		return;
	}

	/** 원격 클라이언트는 자신이 소유한 PlayerState로 서버에 요청 **/
	server_set_nickname(in_nickname);
}

void AQTPlayerState::server_set_ready_Implementation(bool in_ready)
{
	UE_LOG(LogTemp, Warning, TEXT("!! READY RPC 진입. PlayerId: %d / 요청: %s / 서버권한: %s"),
		GetPlayerId(), in_ready ? TEXT("true") : TEXT("false"), HasAuthority() ? TEXT("true") : TEXT("false"));

	if (!HasAuthority())
	{
		return;
	}

	APlayerController* owner_controller = Cast<APlayerController>(GetOwner());
	AQTGameState* qt_game_state = GetWorld() ? GetWorld()->GetGameState<AQTGameState>() : nullptr;
	AQTGameMode* qt_game_mode = GetWorld() ? GetWorld()->GetAuthGameMode<AQTGameMode>() : nullptr;

	if (!IsValid(owner_controller) || owner_controller->GetPlayerState<AQTPlayerState>() != this || !IsValid(qt_game_state) || !IsValid(qt_game_mode) || qt_game_state->get_match_phase() != EQTMatchPhase::WaitingToStart || !qt_game_state->PlayerArray.Contains(this))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 준비 변경 거부. PlayerId: %d"), GetPlayerId());
		return;
	}

	if (ready == in_ready)
	{
		return;
	}

	ready = in_ready;
	UE_LOG(LogTemp, Warning, TEXT("!! READY 서버 변경. PlayerId: %d / 이름: %s / ready: %s"),
		GetPlayerId(), *GetPlayerName(), ready ? TEXT("true") : TEXT("false"));

	ForceNetUpdate();

	UE_LOG(LogTemp, Log, TEXT("!! 준비 상태 변경. PlayerId: %d / 준비: %s"),
		GetPlayerId(), ready ? TEXT("O") : TEXT("X"));

	qt_game_mode->notify_player_ready_changed();
}

void AQTPlayerState::on_rep_ready()
{
	UE_LOG(LogTemp, Warning, TEXT("!! READY 클라이언트 수신. PlayerId: %d / 이름: %s / ready: %s"),
		GetPlayerId(), *GetPlayerName(), ready ? TEXT("true") : TEXT("false"));
}

bool AQTPlayerState::is_ready() const
{
	return ready;
}

void AQTPlayerState::ClientInitialize(AController* in_controller)
{
	Super::ClientInitialize(in_controller);

	/** 서버의 호스트 이름은 GameMode 처리, 클라이언트 요청 **/
	if (HasAuthority() || nickname_submission_sent || !IsValid(in_controller))
	{
		return;
	}

	APlayerController* player_controller = Cast<APlayerController>(in_controller);

	if (!IsValid(player_controller) || !player_controller->IsLocalController() || player_controller->GetPlayerState<AQTPlayerState>() != this)
	{
		return;
	}

	UQTGameInstance* qt_game_instance = GetWorld() ? GetWorld()->GetGameInstance<UQTGameInstance>() : nullptr;

	if (!IsValid(qt_game_instance))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 닉네임 전송 실패: QTGameInstance가 없음! 설정해주세요 !!"));
		return;
	}

	const FString local_nickname = qt_game_instance->get_nickname();

	if (local_nickname.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 닉네임 전송 실패 (비어있음.)"));
		return;
	}

	nickname_submission_sent = true;
	submit_local_nickname(local_nickname);

	UE_LOG(LogTemp, Log, TEXT("!! 닉네임 전송 요청: %s"), *local_nickname);

	// 닉네임과 별도로 이번 실행의 식별값을 제출한다.
	const FString& local_reconnect_id = qt_game_instance->get_reconnect_id();
	if (!local_reconnect_id.IsEmpty())
	{
		server_submit_reconnect_id(local_reconnect_id);
	}
}

void AQTPlayerState::server_set_nickname_Implementation(const FString& in_nickname)
{
	if (!HasAuthority())
	{
		return;
	}

	/** 요청을 보낸 소유자의 PlayerState인지 확인함 **/
	APlayerController* owner_controller = Cast<APlayerController>(GetOwner());

	if (!IsValid(owner_controller) || owner_controller->GetPlayerState<AQTPlayerState>() != this)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 닉네임 거부: PlayerState 소유자를 확인하지 못했습니다."));
		return;
	}

	AQTGameState* qt_game_state = GetWorld() ? GetWorld()->GetGameState<AQTGameState>() : nullptr;

	// 경기 중에도 새 PlayerState의 최초 닉네임 제출 한 번은 허용한다.
	if (!IsValid(qt_game_state)
		|| (qt_game_state->get_match_phase() != EQTMatchPhase::WaitingToStart
			&& (qt_game_state->get_match_phase() != EQTMatchPhase::Playing || initial_nickname_submitted)))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 변경 거부: 대기실이 아닙니다."));
		return;
	}

	/** 접속 URL의 Name 옵션에서 문제가 될 문자와 공백을 제거함 **/
	FString sanitized_nickname;
	sanitized_nickname.Reserve(FMath::Min(in_nickname.Len(), 20));

	for (int32 index = 0; index < in_nickname.Len() && sanitized_nickname.Len() < 20; ++index)
	{
		const TCHAR character = in_nickname[index];

		if (!FChar::IsWhitespace(character) && character != TEXT('?') && character != TEXT('='))
		{
			sanitized_nickname.AppendChar(character);
		}
	}

	if (sanitized_nickname.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 닉네임 거부: 유효한 글자가 없습니다."));
		return;
	}

	SetPlayerName(sanitized_nickname);
	initial_nickname_submitted = true;
	ForceNetUpdate();

	UE_LOG(LogTemp, Log, TEXT("!! 닉네임 반영. PlayerId: %d / 이름: %s"),
		GetPlayerId(), *sanitized_nickname);
}

// 소유한 PlayerState에서 보낸 유효한 실행 식별값만 GameMode에 등록한다.
void AQTPlayerState::server_submit_reconnect_id_Implementation(const FString& in_reconnect_id)
{
	if (!HasAuthority() || !server_reconnect_id.IsEmpty() || in_reconnect_id.Len() != 32)
	{
		return;
	}

	FGuid parsed_id;
	if (!FGuid::Parse(in_reconnect_id, parsed_id) || !parsed_id.IsValid())
	{
		return;
	}

	APlayerController* owner_controller = Cast<APlayerController>(GetOwner());
	AQTGameMode* qt_game_mode = GetWorld() ? GetWorld()->GetAuthGameMode<AQTGameMode>() : nullptr;

	if (!IsValid(owner_controller) || owner_controller->GetPlayerState<AQTPlayerState>() != this || !IsValid(qt_game_mode))
	{
		return;
	}

	if (qt_game_mode->register_reconnect_player(this, in_reconnect_id))
	{
		server_reconnect_id = in_reconnect_id;
	}
}

const FString& AQTPlayerState::auth_get_reconnect_id() const
{
	return server_reconnect_id;
}

// 아이템·버프·사직서는 건드리지 않고 게이지 관련 값만 복원한다.
bool AQTPlayerState::auth_restore_reconnect_progress(int32 in_gauge, bool in_quit_ready, double in_quit_ready_time)
{
	if (!HasAuthority() || in_gauge < 0 || in_gauge > 100
		|| (in_quit_ready && (in_gauge != 100 || in_quit_ready_time < 0.0))
		|| (!in_quit_ready && (in_gauge == 100 || in_quit_ready_time >= 0.0)))
	{
		return false;
	}

	anger_gauge = in_gauge;
	quit_ready = in_quit_ready;
	quit_ready_time = in_quit_ready_time;

	on_rep_anger_gauge();
	if (quit_ready)
	{
		on_rep_quit_ready();
	}

	ForceNetUpdate();
	return true;
}

void AQTPlayerState::auth_record_mission_completed()
{
	if (HasAuthority() && missions_completed < MAX_int32)
	{
		++missions_completed;
	}
}

void AQTPlayerState::auth_record_body_slam_attempt()
{
	if (HasAuthority() && body_slam_attempts < MAX_int32)
	{
		++body_slam_attempts;
	}
}

void AQTPlayerState::auth_record_body_slam_hit()
{
	if (HasAuthority() && body_slam_hits < body_slam_attempts)
	{
		++body_slam_hits;
	}
}

void AQTPlayerState::auth_record_boss_stun_received()
{
	if (HasAuthority() && boss_stuns_received < MAX_int32)
	{
		++boss_stuns_received;
	}
}

bool AQTPlayerState::auth_restore_match_stats(int32 in_missions_completed, int32 in_body_slam_attempts, int32 in_body_slam_hits, int32 in_boss_stuns_received)
{
	if (!HasAuthority() || in_missions_completed < 0 || in_body_slam_attempts < 0 || in_body_slam_hits < 0 || in_body_slam_hits > in_body_slam_attempts || in_boss_stuns_received < 0)
	{
		return false;
	}

	missions_completed = in_missions_completed;
	body_slam_attempts = in_body_slam_attempts;
	body_slam_hits = in_body_slam_hits;
	boss_stuns_received = in_boss_stuns_received;
	return true;
}

int32 AQTPlayerState::get_missions_completed() const
{
	return missions_completed;
}

int32 AQTPlayerState::get_body_slam_attempts() const
{
	return body_slam_attempts;
}

int32 AQTPlayerState::get_body_slam_hits() const
{
	return body_slam_hits;
}

int32 AQTPlayerState::get_boss_stuns_received() const
{
	return boss_stuns_received;
}

void AQTPlayerState::auth_add_anger_gauge(int32 in_amount)
{
	if (!HasAuthority() || in_amount <= 0 || anger_gauge >= 100)
	{
		return;
	}

	AQTGameState* qt_game_state = GetWorld() ? GetWorld()->GetGameState<AQTGameState>() : nullptr;

	if (!qt_game_state)
	{
		return;
	}

	/** 100을 넘는 점수는 버린다 **/
	const int32 old_gauge = anger_gauge;
	anger_gauge += FMath::Min(in_amount, 100 - anger_gauge);
	on_rep_anger_gauge();

	UE_LOG(LogTemp, Log, TEXT("!! 게이지 증가. PlayerId: %d / %d -> %d"),
		GetPlayerId(), old_gauge, anger_gauge);

	/** 처음 100에 도달했을 때만 퇴사 가능 시각을 기록한다 **/
	if (anger_gauge == 100 && !quit_ready)
	{
		auth_set_quit_ready(qt_game_state->GetServerWorldTimeSeconds());
	}

	ForceNetUpdate();
}

void AQTPlayerState::auth_set_quit_ready(double in_ready_server_time)
{
	if (!HasAuthority())
	{
		return;
	}

	/** 최초 도달 시각은 한 번만 기록한다 **/
	if (quit_ready || in_ready_server_time < 0.0)
	{
		return;
	}

	quit_ready_time = in_ready_server_time;
	quit_ready = true;
	on_rep_quit_ready();

	ForceNetUpdate();
}

int32 AQTPlayerState::get_anger_gauge() const
{
	return anger_gauge;
}

bool AQTPlayerState::is_quit_ready() const
{
	return quit_ready;
}

double AQTPlayerState::get_quit_ready_time() const
{
	return quit_ready_time;
}

/** 서버 전용. 빈 칸에 일반 또는 미션 아이템 하나를 저장함 **/
bool AQTPlayerState::auth_store_item(UItemDefinition* in_item_definition, AItemPickup* in_source_pickup)
{
	if (!HasAuthority() || !IsValid(in_item_definition))
	{
		return false;
	}

	switch (in_item_definition->GetCategory())
	{
	case EItemCategory::Consumable:
		if (general_item || general_item_drop_pending || !IsValid(in_source_pickup) || in_source_pickup->GetWorld() != GetWorld() || in_source_pickup->GetItemDefinition() != in_item_definition)
		{
			return false;
		}

		/** 액터가 사라지기 전에 그 액터의 종류와 위치를 기억함 **/
		general_item_pickup_class = in_source_pickup->GetClass();
		general_item_spawn_transform = in_source_pickup->GetActorTransform();
		general_item = in_item_definition;
		return true;

	case EItemCategory::Mission:
		if (mission_item || !IsValid(in_source_pickup) || in_source_pickup->GetWorld() != GetWorld() || in_source_pickup->GetItemDefinition() != in_item_definition)
		{
			return false;
		}

		/** 같은 DA의 액터가 여러 개 있어도 주운 액터의 위치를 기억함 **/
		mission_item_pickup_class = in_source_pickup->GetClass();
		mission_item_spawn_transform = in_source_pickup->GetActorTransform();
		mission_item = in_item_definition;
		return true;

	case EItemCategory::Special:
		return false;
	}

	return false;
}

/** 서버 전용. 맵 액터 제거에 실패했을 때 방금 저장한 아이템을 되돌림 **/
void AQTPlayerState::auth_undo_item_store(UItemDefinition* in_item_definition)
{
	if (!HasAuthority() || !IsValid(in_item_definition))
	{
		return;
	}

	if (in_item_definition->GetCategory() == EItemCategory::Consumable && general_item == in_item_definition && !general_item_drop_pending)
	{
		general_item = nullptr;
		general_item_pickup_class = nullptr;
		general_item_spawn_transform = FTransform::Identity;
	}
	else if (in_item_definition->GetCategory() == EItemCategory::Mission && mission_item == in_item_definition)
	{
		mission_item = nullptr;
		mission_item_pickup_class = nullptr;
		mission_item_spawn_transform = FTransform::Identity;
	}
}

/** 서버 전용. 일반 아이템의 재등장 대기를 시작함 **/
bool AQTPlayerState::auth_begin_general_item_drop()
{
	if (!HasAuthority() || general_item_drop_pending || !IsValid(general_item) || !general_item_pickup_class)
	{
		return false;
	}

	general_item_drop_pending = true;
	return true;
}

/** 서버 전용. 재등장 실패 시 보유를 유지하고 대기만 끝냄 **/
void AQTPlayerState::auth_cancel_general_item_drop()
{
	if (HasAuthority())
	{
		general_item_drop_pending = false;
	}
}

/** 서버 전용. 재등장 성공 시 일반 아이템 칸을 비움 **/
void AQTPlayerState::auth_complete_general_item_drop()
{
	if (!HasAuthority() || !general_item_drop_pending)
	{
		return;
	}

	general_item = nullptr;
	general_item_pickup_class = nullptr;
	general_item_spawn_transform = FTransform::Identity;
	general_item_drop_pending = false;
}

bool AQTPlayerState::auth_consume_general_item(UItemDefinition* in_expected_item)
{
	if (!HasAuthority() || general_item_drop_pending || !IsValid(in_expected_item) || general_item != in_expected_item)
	{
		return false;
	}

	general_item = nullptr;
	general_item_pickup_class = nullptr;
	general_item_spawn_transform = FTransform::Identity;
	return true;
}

/** 서버 전용. 요구 ID의 미션 아이템을 소모하고 재스폰 정보를 반환 **/
bool AQTPlayerState::auth_take_mission_item(
	FName in_required_item_id,
	UItemDefinition*& out_item_definition,
	TSubclassOf<AItemPickup>& out_pickup_class,
	FTransform& out_spawn_transform
)
{
	out_item_definition = nullptr;
	out_pickup_class = nullptr;
	out_spawn_transform = FTransform::Identity;

	if (!HasAuthority() || !has_mission_item(in_required_item_id) || !mission_item_pickup_class)
	{
		return false;
	}

	out_item_definition = mission_item.Get();
	out_pickup_class = mission_item_pickup_class;
	out_spawn_transform = mission_item_spawn_transform;

	mission_item = nullptr;
	mission_item_pickup_class = nullptr;
	mission_item_spawn_transform = FTransform::Identity;

	ForceNetUpdate();
	return true;
}

/** 서버 전용. 일반 아이템을 주운 액터의 클래스를 조회함 **/
TSubclassOf<AItemPickup> AQTPlayerState::get_general_item_pickup_class() const
{
	return general_item_pickup_class;
}

/** 서버 전용. 일반 아이템을 주운 액터의 원래 위치를 조회함 **/
FTransform AQTPlayerState::get_general_item_spawn_transform() const
{
	return general_item_spawn_transform;
}

/** 서버·클라: 일반 아이템 재등장 대기 여부. 실제 값은 서버에서만 사용함 **/
bool AQTPlayerState::is_general_item_drop_pending() const
{
	return general_item_drop_pending;
}

/** 서버·클라: 현재 일반 아이템 칸을 조회함 **/
UItemDefinition* AQTPlayerState::get_general_item() const
{
	return general_item;
}

/** 서버·클라: 현재 미션 아이템 칸을 조회함 **/
UItemDefinition* AQTPlayerState::get_mission_item() const
{
	return mission_item;
}

/** 해당 MissionId의 미션 아이템을 보유 중이면 true. 판정에는 서버에서 호출함 **/
bool AQTPlayerState::has_mission_item(FName in_mission_id) const
{
	if (in_mission_id.IsNone())
	{
		return false;
	}

	const UMissionItemDefinition* held_item = Cast<UMissionItemDefinition>(mission_item.Get());

	return IsValid(held_item) && held_item->GetCategory() == EItemCategory::Mission && held_item->MissionId == in_mission_id;
}

void AQTPlayerState::on_rep_anger_gauge()
{
	AQTGameState* qt_game_state = GetWorld() ? GetWorld()->GetGameState<AQTGameState>() : nullptr;

	/** GameState가 아직 없으면 통지하지 않는다 **/
	if (qt_game_state)
	{
		qt_game_state->notify_anger_gauge_changed(this, anger_gauge);
	}
}

void AQTPlayerState::on_rep_quit_ready()
{
	if (!quit_ready)
	{
		return;
	}

	AQTGameState* qt_game_state = GetWorld() ? GetWorld()->GetGameState<AQTGameState>() : nullptr;

	/** GameState가 아직 없으면 통지하지 않는다 **/
	if (qt_game_state)
	{
		qt_game_state->notify_quit_ready(this);
	}
}
