#include "QTGameMode.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "../Character/QUITCharacter.h"
#include "QTGameState.h"
#include "QTPlayerState.h"
#include "QTGameInstance.h"
#include "Item/ItemPickup.h"
#include "Item/ItemDefinition.h"
#include "Item/QTConsumableEffect.h"

AQTGameMode::AQTGameMode()
{
	GameStateClass = AQTGameState::StaticClass();
	PlayerStateClass = AQTPlayerState::StaticClass();
}


void AQTGameMode::PreLogin(
	const FString& Options,
	const FString& Address,
	const FUniqueNetIdRepl& UniqueId,
	FString& ErrorMessage
)
{
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][SERVER PRELOGIN 01] 로그인 요청 도착 / Map: %s / Address: %s / 현재 인원: %d / 매치 상태: %d / 최소 시작 인원: %d"),
		GetWorld() ? *GetWorld()->GetMapName() : TEXT("None"),
		*Address,
		IsValid(qt_game_state) ? qt_game_state->PlayerArray.Num() : INDEX_NONE,
		IsValid(qt_game_state)
			? static_cast<int32>(qt_game_state->get_match_phase())
			: INDEX_NONE,
		min_players_to_start);

	// 기존 엔진/상위 GameMode의 로그인 판정은 그대로 실행한다.
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][SERVER PRELOGIN 02] 기존 로그인 판정 / 결과: %s / 사유: %s / 현재 인원: %d / 매치 상태: %d"),
		ErrorMessage.IsEmpty() ? TEXT("통과") : TEXT("거부"),
		ErrorMessage.IsEmpty() ? TEXT("없음") : *ErrorMessage,
		IsValid(qt_game_state) ? qt_game_state->PlayerArray.Num() : INDEX_NONE,
		IsValid(qt_game_state)
			? static_cast<int32>(qt_game_state->get_match_phase())
			: INDEX_NONE);

	// 상위 GameMode가 이미 거부했다면 그 사유를 덮어쓰지 않는다.
	// PlayerArray의 현재 실제 플레이어 수를 기준으로 빈자리가 있을 때만 입장시킨다.
	// WaitingToStart와 Playing 모두 동일하게 적용한다.
	if (ErrorMessage.IsEmpty() && IsValid(qt_game_state))
	{
		int32 human_player_count = 0;

		for (const APlayerState* player_state : qt_game_state->PlayerArray)
		{
			if (IsValid(player_state) && !player_state->IsABot())
			{
				++human_player_count;
			}
		}

		if (human_player_count >= max_players_in_room)
		{
			ErrorMessage = TEXT("QUIT_ROOM_FULL");

			UE_LOG(LogTemp, Warning,
				TEXT("!! [방진단][SERVER REJECT FULL] 방 인원 초과 / 현재: %d / 최대: %d / Address: %s"),
				human_player_count,
				max_players_in_room,
				*Address);
		}
		else
		{
			UE_LOG(LogTemp, Warning,
				TEXT("!! [방진단][SERVER SLOT AVAILABLE] 입장 가능 / 현재: %d / 최대: %d / 상태: %d"),
				human_player_count,
				max_players_in_room,
				static_cast<int32>(qt_game_state->get_match_phase()));
		}
	}


	if (IsValid(qt_game_state))
	{
		if (qt_game_state->get_match_phase() == EQTMatchPhase::Playing)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("!! [방진단][SERVER STATUS] 게임 진행 중인 방 / 현재 인원: %d"),
				qt_game_state->PlayerArray.Num());
		}
		else if (qt_game_state->get_match_phase() == EQTMatchPhase::Ended)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("!! [방진단][SERVER STATUS] 종료된 매치 상태의 방 / 현재 인원: %d"),
				qt_game_state->PlayerArray.Num());
		}
	}
}



void AQTGameMode::PostLogin(APlayerController* NewPlayer)
{
	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][SERVER LOGIN 01] PostLogin 진입 / Map: %s / PC: %s / NetMode: %d"),
		GetWorld() ? *GetWorld()->GetMapName() : TEXT("None"),
		*GetNameSafe(NewPlayer),
		GetWorld() ? static_cast<int32>(GetWorld()->GetNetMode()) : INDEX_NONE);

	
	
	Super::PostLogin(NewPlayer);
	UE_LOG(LogTemp, Log, TEXT("!! 플레이어가 서버에 입장했습니다."));

	/** 로컬 호스트의 닉네임을 서버 PlayerState에 반영함 **/
	apply_local_nickname(NewPlayer);

	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	/** GameState가 준비되지 않았다면 인원을 읽지 않는다 **/
	if (!IsValid(qt_game_state))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! GameState를 찾지 못해 입장 인원을 확인할 수 없습니다."));
		return;
	}

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][SERVER LOGIN 02] Super::PostLogin 반환 / PC: %s / PlayerState: %s / Pawn: %s"),
		*GetNameSafe(NewPlayer),
		NewPlayer ? *GetNameSafe(NewPlayer->PlayerState) : TEXT("None"),
		NewPlayer ? *GetNameSafe(NewPlayer->GetPawn()) : TEXT("None"));


	/** 호스트 여부와 플레이어 아이디 **/
	AQTPlayerState* qt_player_state = NewPlayer
		? NewPlayer->GetPlayerState<AQTPlayerState>()
		: nullptr;

	if (IsValid(qt_player_state))
	{
		UE_LOG(LogTemp, Log, TEXT("!! 플레이어 ID: %d / %s"),
			qt_player_state->GetPlayerId(),
			NewPlayer->IsLocalController() ? TEXT("호스트") : TEXT("클라이언트"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 입장한 플레이어의 QTPlayerState를 아직 찾지 못했습니다."));
	}

	/**
	 * 대기 중 새 참가자가 들어오면 기존 시작 예약은 무효다.
	 * 이전에 준비한 사람들의 남은 대기 시간을 이어 쓰지 않는다.
	 */
	if (qt_game_state->get_match_phase() == EQTMatchPhase::WaitingToStart
		&& GetWorldTimerManager().IsTimerActive(start_timer_handle))
	{
		GetWorldTimerManager().ClearTimer(start_timer_handle);
		UE_LOG(LogTemp, Log, TEXT("!! 새 플레이어 입장: 기존 매치 시작 예약 취소"));
	}

	/**
	 * 새 참가자의 PlayerState가 아직 명단에 반영되지 않았다면
	 * 기존 참가자만 보고 시작 예약을 다시 잡지 않는다.
	 * 이후 해당 플레이어의 준비 요청이 오면 다시 판정한다.
	 */
	if (!IsValid(qt_player_state) || !qt_game_state->PlayerArray.Contains(qt_player_state))
	{
		return;
	}

	try_start_match();
}

void AQTGameMode::Logout(AController* Exiting)
{
	/**
	 * Super::Logout() 이후에는 이탈자의 PlayerState나 Pawn을 읽지 못할 수 있다.
	 * 진행 중인 매치에서 이탈자가 사직서 보유자라면 기존 액터를 바닥에 놓는다.
	 */
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();
	AQTPlayerState* exiting_player_state = Exiting ? Exiting->GetPlayerState<AQTPlayerState>() : nullptr;

	// 기존 PlayerState가 사라지기 전에 서버에 게이지 기록을 남긴다.
	if (HasAuthority() && IsValid(qt_game_state) && IsValid(exiting_player_state))
	{
		const FString reconnect_id = exiting_player_state->auth_get_reconnect_id();

		if (!reconnect_id.IsEmpty())
		{
			if (qt_game_state->get_match_phase() == EQTMatchPhase::Playing)
			{
				FQTReconnectProgress progress;
				progress.anger_gauge = exiting_player_state->get_anger_gauge();
				progress.quit_ready = exiting_player_state->is_quit_ready();
				progress.quit_ready_time = exiting_player_state->get_quit_ready_time();
				progress.player_name = exiting_player_state->GetPlayerName();
				progress.missions_completed = exiting_player_state->get_missions_completed();
				progress.body_slam_attempts = exiting_player_state->get_body_slam_attempts();
				progress.body_slam_hits = exiting_player_state->get_body_slam_hits();
				progress.boss_stuns_received = exiting_player_state->get_boss_stuns_received();
				pending_reconnect_progress.Add(reconnect_id, progress);

				UE_LOG(LogTemp, Log, TEXT("!! 속 기록 저장. PlayerId: %d / 게이지: %d"),
					exiting_player_state->GetPlayerId(), progress.anger_gauge);
			}

			active_reconnect_players.Remove(reconnect_id);
		}
	}

	if (HasAuthority() && IsValid(qt_game_state)
		&& qt_game_state->get_match_phase() == EQTMatchPhase::Playing
		&& qt_game_state->get_letter_state() == EQTLetterState::Held
		&& IsValid(exiting_player_state)
		&& qt_game_state->get_letter_holder() == exiting_player_state)
	{
		AActor* current_letter_actor = letter_actor.Get();
		AQUITCharacter* exiting_character = Exiting ? Cast<AQUITCharacter>(Exiting->GetPawn()) : nullptr;

		if (IsValid(current_letter_actor) && current_letter_actor->GetWorld() == GetWorld())
		{
			if (IsValid(exiting_character))
			{
				const FVector character_location = exiting_character->GetActorLocation();
				const FVector trace_start = character_location + FVector(0.0f, 0.0f, 100.0f);
				const FVector trace_end = character_location - FVector(0.0f, 0.0f, 500.0f);

				FHitResult ground_hit;
				FCollisionObjectQueryParams ground_objects;
				ground_objects.AddObjectTypesToQuery(ECC_WorldStatic);

				FCollisionQueryParams trace_params;
				trace_params.AddIgnoredActor(exiting_character);
				trace_params.AddIgnoredActor(current_letter_actor);

				FVector drop_location;

				if (GetWorld()->LineTraceSingleByObjectType(
					ground_hit,
					trace_start,
					trace_end,
					ground_objects,
					trace_params))
				{
					drop_location = ground_hit.ImpactPoint + FVector(0.0f, 0.0f, 20.0f);
				}
				else
				{
					/** 바닥을 찾지 못하면 이탈한 캐릭터의 발밑을 사용함 **/
					const float capsule_half_height =
						exiting_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

					drop_location = character_location
						- FVector(0.0f, 0.0f, capsule_half_height)
						+ FVector(0.0f, 0.0f, 20.0f);
				}

				if (!current_letter_actor->SetActorLocation(drop_location))
				{
					/** 이동 실패 시 기존 액터 위치에서 다시 보이게 함 **/
					UE_LOG(LogTemp, Warning, TEXT("!! 보유자 이탈: 사직서 이동 실패. 현재 액터 위치에서 떨어뜨립니다."));
				}
			}
			else
			{
				/** 연결 종료 시 Pawn이 이미 사라졌다면 위치를 새로 추측하지 않음 **/
				UE_LOG(LogTemp, Warning, TEXT("!! 보유자 이탈: 캐릭터 없음. 사직서 액터의 현재 위치를 사용합니다."));
			}

			current_letter_actor->ForceNetUpdate();
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("!! 보유자 이탈: 기존 사직서 액터를 찾지 못했습니다. 보유 상태만 해제합니다."));
		}

		/** 액터 이동 후 보유자를 해제해야 표시 갱신 시 새 위치에서 나타남 **/
		qt_game_state->auth_set_letter_dropped();
		qt_game_state->ForceNetUpdate();

		UE_LOG(LogTemp, Log, TEXT("!! 사직서 보유자 이탈. PlayerId: %d / 상태: Dropped / 위치: %s"),
			exiting_player_state->GetPlayerId(),
			*GetNameSafe(current_letter_actor));
	}

	/** 퇴장 처리 중에는 기존 시작 예약을 유지하지 않음 **/
	if (GetWorldTimerManager().IsTimerActive(start_timer_handle))
	{
		GetWorldTimerManager().ClearTimer(start_timer_handle);
		UE_LOG(LogTemp, Log, TEXT("!! 플레이어 퇴장: 매치 시작 예약 취소"));
	}

	Super::Logout(Exiting);

	/**
	 * 퇴장 직후 PlayerArray 갱신 시점에 의존하지 않도록
	 * 다음 틱에 남은 플레이어들의 준비 상태를 다시 확인함.
	 */
	qt_game_state = GetGameState<AQTGameState>();
	if (HasAuthority() && IsValid(qt_game_state)
		&& qt_game_state->get_match_phase() == EQTMatchPhase::WaitingToStart)
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &AQTGameMode::try_start_match);
	}
}

// 등록된 이탈 기록이 있으면 새 PlayerState에 게이지&통계를 복원한다.
bool AQTGameMode::register_reconnect_player(AQTPlayerState* in_player, const FString& in_reconnect_id)
{
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (!HasAuthority() || !IsValid(in_player) || in_reconnect_id.IsEmpty()
		|| !IsValid(qt_game_state) || in_player->GetWorld() != GetWorld()
		|| !qt_game_state->PlayerArray.Contains(in_player)
		|| (qt_game_state->get_match_phase() != EQTMatchPhase::WaitingToStart
			&& qt_game_state->get_match_phase() != EQTMatchPhase::Playing))
	{
		return false;
	}

	if (TWeakObjectPtr<AQTPlayerState>* active_player = active_reconnect_players.Find(in_reconnect_id))
	{
		if (IsValid(active_player->Get()) && active_player->Get() != in_player)
		{
			UE_LOG(LogTemp, Warning, TEXT("!! 속 등록 거부: 이미 연결 중인 식별값입니다."));
			return false;
		}
	}

	// 기록 복원은 경기 진행 중일 때만 한다.
	if (qt_game_state->get_match_phase() == EQTMatchPhase::Playing)
	{
		if (FQTReconnectProgress* progress = pending_reconnect_progress.Find(in_reconnect_id))
		{
			if (!in_player->auth_restore_reconnect_progress(
				progress->anger_gauge, progress->quit_ready, progress->quit_ready_time))
			{
				UE_LOG(LogTemp, Warning, TEXT("!! 속 게이지 복원 실패. PlayerId: %d"), in_player->GetPlayerId());
				return false;
			}

			if (!in_player->auth_restore_match_stats(
				progress->missions_completed,
				progress->body_slam_attempts,
				progress->body_slam_hits,
				progress->boss_stuns_received))
			{
				UE_LOG(LogTemp, Warning, TEXT("!! 속 통계 복원 실패. PlayerId: %d"), in_player->GetPlayerId());
				return false;
			}

			// 이전 이름으로 맞춘다. 이름 자체를 복원 키로 사용하지 않는다.
			if (!progress->player_name.IsEmpty())
			{
				in_player->SetPlayerName(progress->player_name);
				in_player->ForceNetUpdate();
			}

			UE_LOG(LogTemp, Log, TEXT("!! 속 게이지 복원. PlayerId: %d / 게이지: %d"),
				in_player->GetPlayerId(), progress->anger_gauge);

			pending_reconnect_progress.Remove(in_reconnect_id);
		}
	}

	active_reconnect_players.Add(in_reconnect_id, in_player);
	return true;
}

void AQTGameMode::RestartPlayer(AController* NewPlayer)
{
	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][SERVER SPAWN 01] RestartPlayer 진입 / PC: %s / PawnBefore: %s / DefaultPawnClass: %s"),
		*GetNameSafe(NewPlayer),
		NewPlayer ? *GetNameSafe(NewPlayer->GetPawn()) : TEXT("None"),
		*GetNameSafe(DefaultPawnClass));

	
	Super::RestartPlayer(NewPlayer);

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][SERVER SPAWN 02] Super::RestartPlayer 반환 / PC: %s / PawnAfter: %s"),
		*GetNameSafe(NewPlayer),
		NewPlayer ? *GetNameSafe(NewPlayer->GetPawn()) : TEXT("None"));	


	/** PostLogin 당시 PlayerState가 준비되지 않았을 경우에도 닉네임을 반영함 **/
	apply_local_nickname(NewPlayer);

	/** 폰 생성이 끝난 뒤 서버의 캐릭터 신호를 한 번만 연결함 **/
	AQUITCharacter* qt_character = NewPlayer
		? Cast<AQUITCharacter>(NewPlayer->GetPawn())
		: nullptr;

	if (!qt_character)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 사직서 줍기 신호 연결 실패: QUITCharacter 폰을 찾지 못했습니다."));
		return;
	}

	qt_character->OnLetterPickRequested.AddUniqueDynamic(this, &AQTGameMode::on_letter_pick_requested);
	qt_character->OnBodySlamHit.AddUniqueDynamic(this, &AQTGameMode::on_body_slam_hit);
	qt_character->OnItemPickRequested.AddUniqueDynamic(this, &AQTGameMode::on_item_pick_requested);
	qt_character->OnDropItemPressed.AddUniqueDynamic(this, &AQTGameMode::on_drop_item_pressed);
	qt_character->OnUseItemPressed.AddUniqueDynamic(this, &AQTGameMode::on_use_item_pressed);

	UE_LOG(LogTemp, Log, TEXT("!! 사직서 줍기 신호 연결: %s"), *qt_character->GetName());
}

/** 서버 전용. 로컬 호스트의 GameInstance 닉네임만 PlayerState에 반영함 **/
void AQTGameMode::apply_local_nickname(AController* in_controller)
{
	if (!HasAuthority())
	{
		return;
	}

	APlayerController* player_controller = Cast<APlayerController>(in_controller);

	/** 원격 참가자의 로컬 GameInstance는 이 서버에서 읽을 수 없음 **/
	if (!IsValid(player_controller) || !player_controller->IsLocalController())
	{
		return;
	}

	AQTPlayerState* player_state = player_controller->GetPlayerState<AQTPlayerState>();
	UQTGameInstance* qt_game_instance = GetWorld()
		? GetWorld()->GetGameInstance<UQTGameInstance>()
		: nullptr;

	if (!IsValid(player_state) || !IsValid(qt_game_instance))
	{
		return;
	}

	const FString selected_nickname = qt_game_instance->get_nickname();

	if (selected_nickname.IsEmpty() || player_state->GetPlayerName() == selected_nickname)
	{
		return;
	}

	player_state->SetPlayerName(selected_nickname);
	player_state->ForceNetUpdate();

	UE_LOG(LogTemp, Log, TEXT("!! PlayerState 닉네임 반영. PlayerId: %d / 이름: %s"),
		player_state->GetPlayerId(), *selected_nickname);
}

/** 서버에서 Q키 신호를 받아 일반 아이템을 사용함 **/
void AQTGameMode::on_use_item_pressed(AQUITCharacter* in_character)
{
	UE_LOG(LogTemp, Log, TEXT("!! GameMode -> Pressed Q"));

	if (!HasAuthority() || !IsValid(in_character))
	{
		return;
	}

	APlayerController* player_controller = Cast<APlayerController>(in_character->GetController());
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (!IsValid(player_controller)
		|| player_controller->GetPawn() != in_character
		|| !IsValid(qt_game_state)
		|| qt_game_state->get_match_phase() != EQTMatchPhase::Playing)
	{
		return;
	}

	AQTPlayerState* player_state = player_controller->GetPlayerState<AQTPlayerState>();

	if (!IsValid(player_state)
		|| !qt_game_state->PlayerArray.Contains(player_state)
		|| player_state->is_general_item_drop_pending())
	{
		return;
	}

	UItemDefinition* held_item = player_state->get_general_item();
	const UConsumableItemDefinition* consumable = Cast<UConsumableItemDefinition>(held_item);

	if (!IsValid(consumable))
	{
		UE_LOG(LogTemp, Log, TEXT("!! Q 사용 거부: 일반 아이템 칸이 비어 있습니다."));
		return;
	}

	if (!consumable->EffectClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! Q 사용 거부: %s의 EffectClass가 비어 있습니다."),
			*consumable->GetName());
		return;
	}

	const UQTConsumableEffect* effect =
		consumable->EffectClass->GetDefaultObject<UQTConsumableEffect>();

	if (!IsValid(effect) || !effect->apply(in_character, consumable))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! Q 사용 실패: %s / 아이템 유지"),
			*consumable->GetName());
		return;
	}

	/** 효과가 사용 가능하다고 판정된 경우에만 일반 칸을 비움 **/
	if (!player_state->auth_consume_general_item(held_item))
	{
		UE_LOG(LogTemp, Error, TEXT("!! Q 사용 후 일반 칸 비우기 실패: %s"),
			*consumable->GetName());
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("!! Q 아이템 사용 및 소모. PlayerId: %d / 아이템: %s"),
		player_state->GetPlayerId(), *consumable->GetName());
}

void AQTGameMode::on_letter_pick_requested(AQUITCharacter* in_character, AActor* in_letter_actor)
{
	if (!HasAuthority() || !IsValid(in_character) || !IsValid(in_letter_actor))
	{
		return;
	}

	APlayerController* player_controller = Cast<APlayerController>(in_character->GetController());

	if (!player_controller || player_controller->GetPawn() != in_character)
	{
		return;
	}

	/** 캐릭터의 직접 호출로 이미 줍기에 성공했다면 중복 판정하지 않음 **/
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (qt_game_state
		&& qt_game_state->get_letter_holder() == player_controller->GetPlayerState<AQTPlayerState>())
	{
		in_character->SetHasLetter(true);
		return;
	}

	if (!try_pick_letter(player_controller, in_letter_actor))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 사직서 줍기: GameMode 판정에서 거부됐습니다."));
		return;
	}

	/** 줍기가 성공했을 때만 캐릭터의 스킬용 보유 상태를 맞춤 **/
	in_character->SetHasLetter(true);
}

/** 서버에서 일반·미션 아이템 E키 줍기 요청을 처리함 **/
void AQTGameMode::on_item_pick_requested(AQUITCharacter* in_character, AActor* in_item_actor)
{
	UE_LOG(LogTemp, Log, TEXT("!! GameMode -> 아이템 대상: %s"), *GetNameSafe(in_item_actor));

	if (!HasAuthority() || !IsValid(in_character) || !IsValid(in_item_actor))
	{
		return;
	}

	AItemPickup* item_pickup = Cast<AItemPickup>(in_item_actor);
	APlayerController* player_controller = Cast<APlayerController>(in_character->GetController());
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (!item_pickup
		|| !player_controller
		|| player_controller->GetPawn() != in_character
		|| !qt_game_state
		|| qt_game_state->get_match_phase() != EQTMatchPhase::Playing
		|| item_pickup->GetWorld() != GetWorld()
		|| item_pickup->ActorHasTag(TEXT("QTLetter")))
	{
		return;
	}

	AQTPlayerState* player_state = player_controller->GetPlayerState<AQTPlayerState>();
	UItemDefinition* item_definition = item_pickup->GetItemDefinition();

	if (!player_state
		|| !qt_game_state->PlayerArray.Contains(player_state)
		|| !IsValid(item_definition)
		|| (item_definition->GetCategory() != EItemCategory::Consumable
			&& item_definition->GetCategory() != EItemCategory::Mission))
	{
		return;
	}

	/** 캐릭터의 서버 거리 검사에 사용한 범위(200cm + 여유 150cm)와 맞춤 **/
	const float server_pick_distance = 350.0f;

	if (FVector::DistSquared(
		in_character->GetActorLocation(),
		item_pickup->GetActorLocation()
	) > FMath::Square(server_pick_distance))
	{
		return;
	}

	/** 칸이 차 있으면 아이템은 맵에 그대로 남음 **/
	if (!player_state->auth_store_item(item_definition, item_pickup))
	{
		UE_LOG(LogTemp, Log, TEXT("!! 아이템 줍기 거부: 슬롯 없음. PlayerId: %d / 아이템: %s"),
			player_state->GetPlayerId(), *item_definition->GetName());
		return;
	}

	/** 서버에 보유 기록을 저장한 뒤에만 맵 액터를 제거 **/
	if (!item_pickup->auth_finish_pickup(in_character))
	{
		/** 제거에 실패했으면 방금 저장한 칸도 되돌림 **/
		player_state->auth_undo_item_store(item_definition);

		UE_LOG(LogTemp, Warning,
			TEXT("!! 아이템 줍기 실패: 맵 액터를 제거하지 못했습니다. PlayerId: %d"),
			player_state->GetPlayerId());
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("!! 아이템 줍기 성공. PlayerId: %d / 아이템: %s / 분류: %s"),
		player_state->GetPlayerId(),
		*item_definition->GetName(),
		*UEnum::GetValueAsString(item_definition->GetCategory()));
}

/** 서버에서 G키 신호를 받아 일반 아이템 재등장을 예약함 **/
void AQTGameMode::on_drop_item_pressed(AQUITCharacter* in_character)
{
	if (!HasAuthority() || !IsValid(in_character))
	{
		return;
	}

	APlayerController* player_controller = Cast<APlayerController>(in_character->GetController());
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (!player_controller
		|| player_controller->GetPawn() != in_character
		|| !qt_game_state
		|| qt_game_state->get_match_phase() != EQTMatchPhase::Playing)
	{
		return;
	}

	AQTPlayerState* player_state = player_controller->GetPlayerState<AQTPlayerState>();

	if (!player_state
		|| !qt_game_state->PlayerArray.Contains(player_state)
		|| !player_state->auth_begin_general_item_drop())
	{
		UE_LOG(LogTemp, Log, TEXT("!! 일반 아이템 버리기 거부: 아이템이 없거나 이미 처리 중입니다."));
		return;
	}

	/** 기다리는 동안 일반 칸은 유지하고 같은 칸의 G 요청은 막음 **/
	FTimerHandle respawn_timer_handle;
	FTimerDelegate respawn_delegate = FTimerDelegate::CreateUObject(
		this,
		&AQTGameMode::finish_general_item_drop,
		TWeakObjectPtr<AQTPlayerState>(player_state)
	);

	GetWorldTimerManager().SetTimer(
		respawn_timer_handle,
		respawn_delegate,
		general_item_respawn_delay,
		false
	);

	UE_LOG(LogTemp, Log, TEXT("!! 일반 아이템 버리기 예약. PlayerId: %d / %.1f초 뒤 원래 위치 재등장"),
		player_state->GetPlayerId(), general_item_respawn_delay);
}

/** 서버에서 기다린 뒤 일반 아이템을 원래 위치에 다시 생성함 **/
void AQTGameMode::finish_general_item_drop(TWeakObjectPtr<AQTPlayerState> in_player_state)
{
	AQTPlayerState* player_state = in_player_state.Get();

	if (!HasAuthority() || !IsValid(player_state) || !player_state->is_general_item_drop_pending())
	{
		return;
	}

	UItemDefinition* item_definition = player_state->get_general_item();
	TSubclassOf<AItemPickup> pickup_class = player_state->get_general_item_pickup_class();

	if (!IsValid(item_definition) || !pickup_class || !GetWorld())
	{
		player_state->auth_cancel_general_item_drop();
		UE_LOG(LogTemp, Warning,
			TEXT("!! 일반 아이템 재등장 실패: 아이템 데이터 또는 액터 클래스를 찾지 못했습니다."));
		return;
	}

	const FTransform spawn_transform = player_state->get_general_item_spawn_transform();

	/** BeginPlay 전에 ItemDefinition을 넣을 수 있도록 지연 스폰함 **/
	AItemPickup* new_pickup = GetWorld()->SpawnActorDeferred<AItemPickup>(
		pickup_class,
		spawn_transform,
		nullptr,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);

	if (!IsValid(new_pickup))
	{
		player_state->auth_cancel_general_item_drop();
		UE_LOG(LogTemp, Warning,
			TEXT("!! 일반 아이템 재등장 실패. PlayerId: %d / 일반 칸 유지"),
			player_state->GetPlayerId());
		return;
	}

	new_pickup->auth_set_item_definition(item_definition);
	new_pickup->FinishSpawning(spawn_transform);

	if (!IsValid(new_pickup) || new_pickup->IsActorBeingDestroyed())
	{
		player_state->auth_cancel_general_item_drop();
		UE_LOG(LogTemp, Warning,
			TEXT("!! 일반 아이템 재등장 완료 실패. PlayerId: %d / 일반 칸 유지"),
			player_state->GetPlayerId());
		return;
	}

	/** 맵 액터 생성이 성공한 뒤에만 일반 칸을 비움 **/
	player_state->auth_complete_general_item_drop();

	UE_LOG(LogTemp, Log,
		TEXT("!! 일반 아이템 버리기 성공. PlayerId: %d / 아이템: %s / 원래 위치: %s"),
		player_state->GetPlayerId(),
		*item_definition->GetName(),
		*spawn_transform.GetLocation().ToCompactString());
}

/** 서버에서 미션 아이템을 소모하고 원위치 재스폰을 예약함 **/
bool AQTGameMode::report_mission_item_completed(AQTPlayerState* in_player, FName in_required_item_id)
{
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (!HasAuthority()
		|| !IsValid(in_player)
		|| in_required_item_id.IsNone()
		|| !IsValid(qt_game_state)
		|| qt_game_state->get_match_phase() != EQTMatchPhase::Playing
		|| in_player->GetWorld() != GetWorld()
		|| !qt_game_state->PlayerArray.Contains(in_player))
	{
		return false;
	}

	UItemDefinition* item_definition = nullptr;
	TSubclassOf<AItemPickup> pickup_class;
	FTransform spawn_transform = FTransform::Identity;

	if (!in_player->auth_take_mission_item(
		in_required_item_id,
		item_definition,
		pickup_class,
		spawn_transform))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 미션 아이템 소모 거부. PlayerId: %d / 요구 ID: %s"),
			in_player->GetPlayerId(), *in_required_item_id.ToString());
		return false;
	}

	FQTMissionItemRespawnJob job;
	job.job_id = next_mission_item_respawn_job_id++;
	job.item_definition = item_definition;
	job.pickup_class = pickup_class;
	job.spawn_transform = spawn_transform;

	pending_mission_item_respawns.Add(job);

	FTimerHandle respawn_timer_handle;
	FTimerDelegate respawn_delegate = FTimerDelegate::CreateUObject(
		this,
		&AQTGameMode::finish_mission_item_respawn,
		job.job_id
	);

	GetWorldTimerManager().SetTimer(
		respawn_timer_handle,
		respawn_delegate,
		mission_item_respawn_delay,
		false
	);

	UE_LOG(LogTemp, Log,
		TEXT("!! 미션 아이템 소모. PlayerId: %d / 아이템: %s / %.1f초 뒤 원위치 재등장"),
		in_player->GetPlayerId(),
		*item_definition->GetName(),
		mission_item_respawn_delay);

	return true;
}

/** 서버에서 예약한 미션 아이템을 원래 위치에 다시 생성함 **/
void AQTGameMode::finish_mission_item_respawn(int32 in_job_id)
{
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}

	int32 job_index = INDEX_NONE;
	for (int32 index = 0; index < pending_mission_item_respawns.Num(); ++index)
	{
		if (pending_mission_item_respawns[index].job_id == in_job_id)
		{
			job_index = index;
			break;
		}
	}

	if (job_index == INDEX_NONE)
	{
		return;
	}

	/** 스폰이 끝날 때까지 배열에 작업을 남겨 DA 참조를 유지함 **/
	const FQTMissionItemRespawnJob& job = pending_mission_item_respawns[job_index];
	UItemDefinition* item_definition = job.item_definition.Get();
	const TSubclassOf<AItemPickup> pickup_class = job.pickup_class;
	const FTransform spawn_transform = job.spawn_transform;

	if (!IsValid(item_definition) || !pickup_class)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! 미션 아이템 재등장 실패: 아이템 데이터 또는 액터 클래스가 없습니다."));
		pending_mission_item_respawns.RemoveAt(job_index);
		return;
	}

	/** BeginPlay 전에 ItemDefinition을 넣을 수 있도록 지연 스폰함 **/
	AItemPickup* new_pickup = GetWorld()->SpawnActorDeferred<AItemPickup>(
		pickup_class,
		spawn_transform,
		nullptr,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);

	if (!IsValid(new_pickup))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! 미션 아이템 재등장 실패: 액터를 생성하지 못했습니다. 아이템: %s"),
			*item_definition->GetName());
		pending_mission_item_respawns.RemoveAt(job_index);
		return;
	}

	new_pickup->auth_set_item_definition(item_definition);
	new_pickup->FinishSpawning(spawn_transform);

	if (!IsValid(new_pickup) || new_pickup->IsActorBeingDestroyed())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! 미션 아이템 재등장 실패: 액터 스폰을 완료하지 못했습니다. 아이템: %s"),
			*item_definition->GetName());
		pending_mission_item_respawns.RemoveAt(job_index);
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("!! 미션 아이템 원위치 재등장. 아이템: %s / 위치: %s"),
		*item_definition->GetName(),
		*spawn_transform.GetLocation().ToCompactString());

	pending_mission_item_respawns.RemoveAt(job_index);
}

void AQTGameMode::on_body_slam_hit(AQUITCharacter* in_attacker, AQUITCharacter* in_victim)
{
	if (!HasAuthority()
		|| !IsValid(in_attacker)
		|| !IsValid(in_victim)
		|| in_attacker == in_victim)
	{
		return;
	}

	APlayerController* attacker_controller = Cast<APlayerController>(in_attacker->GetController());
	APlayerController* victim_controller = Cast<APlayerController>(in_victim->GetController());

	if (!attacker_controller
		|| !victim_controller
		|| attacker_controller->GetPawn() != in_attacker
		|| victim_controller->GetPawn() != in_victim)
	{
		return;
	}

	report_player_skill_hit(attacker_controller, victim_controller);
}

void AQTGameMode::report_player_skill_hit(
	APlayerController* in_attacker_controller,
	APlayerController* in_victim_controller
)
{
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (!HasAuthority()
		|| !qt_game_state
		|| !in_attacker_controller
		|| !in_victim_controller
		|| in_attacker_controller == in_victim_controller
		|| qt_game_state->get_match_phase() != EQTMatchPhase::Playing
		|| qt_game_state->get_letter_state() != EQTLetterState::Held)
	{
		return;
	}

	AQTPlayerState* victim_player_state =
		in_victim_controller->GetPlayerState<AQTPlayerState>();

	/** 사직서를 들지 않은 플레이어가 맞았다면 낙하시키지 않음 **/
	if (!victim_player_state || qt_game_state->get_letter_holder() != victim_player_state)
	{
		return;
	}

	AQUITCharacter* victim_character = Cast<AQUITCharacter>(in_victim_controller->GetPawn());
	AActor* current_letter_actor = letter_actor.Get();

	if (!victim_character
		|| !IsValid(current_letter_actor)
		|| current_letter_actor->GetWorld() != GetWorld()
		|| !current_letter_actor->ActorHasTag(TEXT("QTLetter")))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! 박치기로 사직서 낙하 실패: 피해자 또는 맵의 사직서 액터를 찾지 못했습니다."));
		return;
	}

	/** 피해자 주위 60~120cm에서 한 번만 낙하 위치를 정함 **/
	const float angle = FMath::FRandRange(0.0f, 2.0f * PI);
	const float radius = FMath::FRandRange(60.0f, 120.0f);
	const FVector offset(
		FMath::Cos(angle) * radius,
		FMath::Sin(angle) * radius,
		0.0f
	);

	const FVector victim_location = victim_character->GetActorLocation();
	const FVector trace_start = victim_location + offset + FVector(0.0f, 0.0f, 100.0f);
	const FVector trace_end = victim_location + offset - FVector(0.0f, 0.0f, 500.0f);

	FHitResult ground_hit;

	FCollisionObjectQueryParams ground_objects;
	ground_objects.AddObjectTypesToQuery(ECC_WorldStatic);

	FCollisionQueryParams trace_params;
	trace_params.AddIgnoredActor(victim_character);
	trace_params.AddIgnoredActor(current_letter_actor);

	FVector drop_location;

	if (GetWorld()->LineTraceSingleByObjectType(
		ground_hit,
		trace_start,
		trace_end,
		ground_objects,
		trace_params))
	{
		drop_location = ground_hit.ImpactPoint + FVector(0.0f, 0.0f, 20.0f);
	}
	else
	{
		/** 바닥을 찾지 못하면 피해자의 발밑을 사용함 **/
		const float capsule_half_height =
			victim_character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

		drop_location = victim_location
			- FVector(0.0f, 0.0f, capsule_half_height)
			+ FVector(0.0f, 0.0f, 20.0f);
	}

	/** 보유자를 비우기 전에 맵의 사직서를 낙하 위치로 옮김 **/
	if (!current_letter_actor->SetActorLocation(drop_location))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! 박치기로 사직서 낙하 실패: 사직서 액터를 옮기지 못했습니다."));
		return;
	}

	current_letter_actor->ForceNetUpdate();

	qt_game_state->auth_set_letter_dropped();
	victim_character->SetHasLetter(false);

	UE_LOG(LogTemp, Log,
		TEXT("!! 박치기로 사직서 낙하. 피해자 PlayerId: %d / 상태: Dropped / 위치: %s"),
		victim_player_state->GetPlayerId(),
		*drop_location.ToCompactString());
}

/** 서버에서 출구 도착을 판정함. 성공하면 즉시 승자·패자를 확정하고 매치를 종료함 **/
bool AQTGameMode::report_player_on_exit(APlayerController* in_player_controller)
{
	if (!HasAuthority() || !IsValid(in_player_controller))
	{
		return false;
	}

	AQTGameState* qt_game_state = GetGameState<AQTGameState>();
	if (!IsValid(qt_game_state)
		|| qt_game_state->get_match_phase() != EQTMatchPhase::Playing
		|| in_player_controller->GetWorld() != GetWorld()
		|| !IsValid(in_player_controller->GetPawn()))
	{
		return false;
	}

	AQTPlayerState* player_state =
		in_player_controller->GetPlayerState<AQTPlayerState>();

	if (!IsValid(player_state)
		|| !qt_game_state->PlayerArray.Contains(player_state)
		|| qt_game_state->get_letter_state() != EQTLetterState::Held
		|| qt_game_state->get_letter_holder() != player_state
		|| player_state->get_anger_gauge() != 100)
	{
		return false;
	}

	/** 기존 순위 산정 방식으로 참가자 결과를 만들고, 승자만 맨 앞으로 옮김 **/
	FQTMatchResult result = build_time_up_result(qt_game_state);
	const int32 winner_player_id = player_state->GetPlayerId();

	int32 winner_index = INDEX_NONE;
	for (int32 index = 0; index < result.rankings.Num(); ++index)
	{
		if (result.rankings[index].player_id == winner_player_id)
		{
			winner_index = index;
			break;
		}
	}

	if (winner_index == INDEX_NONE)
	{
		UE_LOG(LogTemp, Error,
			TEXT("!! 출구 판정 실패: 승자의 결과를 생성하지 못했습니다. PlayerId: %d"),
			winner_player_id);
		return false;
	}

	FQTPlayerResult winner_result = result.rankings[winner_index];
	result.rankings.RemoveAt(winner_index);
	result.rankings.Insert(winner_result, 0);

	result.end_reason = EQTMatchEndReason::Quit;
	result.winner_player_id = winner_player_id;

	for (int32 index = 0; index < result.rankings.Num(); ++index)
	{
		FQTPlayerResult& player_result = result.rankings[index];
		player_result.rank = index + 1;
		player_result.quit_success = (player_result.player_id == winner_player_id);
	}

	/** 종료 결과를 먼저 준비하고 상태를 Ended로 바꿔 종료 이벤트를 발생시킴 **/
	GetWorldTimerManager().ClearTimer(match_timer_handle);

	qt_game_state->auth_set_match_result(result);
	qt_game_state->auth_set_match_phase(EQTMatchPhase::Ended);

	UE_LOG(LogTemp, Log,
		TEXT("!! 출구 퇴사 성공. 승자 PlayerId: %d / 게이지: %d / 나머지 패배"),
		winner_player_id,
		player_state->get_anger_gauge());

	for (const FQTPlayerResult& player_result : result.rankings)
	{
		UE_LOG(LogTemp, Log, TEXT("!! 최종 순위: %d등 / PlayerId: %d / 퇴사 성공: %s / 게이지: %d / 미션: %d / 몸통박치기: %d/%d / 부장 피격 스턴: %d"),
			player_result.rank,
			player_result.player_id,
			player_result.quit_success ? TEXT("O") : TEXT("X"),
			player_result.anger_gauge,
			player_result.missions_completed,
			player_result.body_slam_hits,
			player_result.body_slam_attempts,
			player_result.boss_stuns_received);
	}


	return true;
}

bool AQTGameMode::add_anger_gauge(
	AQTPlayerState* in_player,
	int32 in_amount,
	FName in_mission_id
)
{
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	/** 진행 중인 매치의 실제 참가 플레이어에게만 양수 점수를 지급한다 **/
	if (!HasAuthority()
		|| !qt_game_state
		|| qt_game_state->get_match_phase() != EQTMatchPhase::Playing
		|| !in_player
		|| in_player->GetWorld() != GetWorld()
		|| !qt_game_state->PlayerArray.Contains(in_player)
		|| in_amount <= 0
		|| in_mission_id.IsNone())
	{
		return false;
	}

	in_player->auth_add_anger_gauge(in_amount);
	return true;
}

bool AQTGameMode::are_all_players_ready()
{
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (!IsValid(qt_game_state)
		|| qt_game_state->get_match_phase() != EQTMatchPhase::WaitingToStart
		|| qt_game_state->PlayerArray.Num() < min_players_to_start)
	{
		return false;
	}

	for (APlayerState* player_state : qt_game_state->PlayerArray)
	{
		AQTPlayerState* qt_player_state = Cast<AQTPlayerState>(player_state);

		if (!IsValid(qt_player_state) || !qt_player_state->is_ready())
		{
			return false;
		}
	}

	return true;
}

void AQTGameMode::notify_player_ready_changed()
{
	if (HasAuthority())
	{
		try_start_match();
	}
}

void AQTGameMode::try_start_match()
{
	if (!HasAuthority())
	{
		return;
	}

	if (!are_all_players_ready())
	{
		/** 준비 취소·인원 감소 시 기존 Start Delay 예약을 즉시 취소 **/
		if (GetWorldTimerManager().IsTimerActive(start_timer_handle))
		{
			GetWorldTimerManager().ClearTimer(start_timer_handle);
			UE_LOG(LogTemp, Log, TEXT("!! 매치 시작 예약 취소: 인원 부족 또는 준비 취소"));
		}
		return;
	}

	/** 이미 예약했다면 준비 요청이 다시 와도 시간을 초기화하지 않음 **/
	if (GetWorldTimerManager().IsTimerActive(start_timer_handle))
	{
		return;
	}

	GetWorldTimerManager().SetTimer(
		start_timer_handle,
		this,
		&AQTGameMode::start_match,
		start_delay,
		false
	);

	UE_LOG(LogTemp, Log, TEXT("!! 시작 인원 충족. %.1f초 뒤 매치를 시작합니다."), start_delay);
}

void AQTGameMode::start_match()
{
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	/** 타이머가 끝나는 순간에도 인원·전원 준비 조건을 다시 확인 **/
	if (!IsValid(qt_game_state) || !are_all_players_ready())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("!! 매치 시작 취소: 현재 인원이 부족하거나 전원 준비가 아닙니다."));
		return;
	}

	// 이전 판에 남아 있던 이탈 기록은 새 매치로 넘기지 않는다.
	pending_reconnect_progress.Empty();

	const double start_server_time = qt_game_state->GetServerWorldTimeSeconds();

	qt_game_state->auth_set_match_times(
		start_server_time,
		start_server_time + match_duration
	);

	qt_game_state->auth_set_match_phase(EQTMatchPhase::Playing);

	GetWorldTimerManager().SetTimer(
		match_timer_handle,
		this,
		&AQTGameMode::check_match_timer,
		timer_check_interval,
		true
	);

	UE_LOG(LogTemp, Log, TEXT("!! 매치 시작. 현재 인원: %d명"),
		qt_game_state->PlayerArray.Num());
}

void AQTGameMode::check_match_timer()
{
	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	if (!qt_game_state || qt_game_state->get_match_phase() != EQTMatchPhase::Playing)
	{
		GetWorldTimerManager().ClearTimer(match_timer_handle);
		return;
	}

	if (qt_game_state->get_remaining_time() > 0.0)
	{
		/** 서버 전용. 사직서를 아직 풀지 않았고 시간 조건을 충족하면 풀음 **/
		if (!qt_game_state->is_letter_released()
			&& qt_game_state->get_elapsed_ratio() >= letter_release_ratio)
		{
			qt_game_state->auth_set_letter_released();
			UE_LOG(LogTemp, Log, TEXT("!! 사직서 풀림. 상태: AtSpawn"));
		}
		return;
	}

	GetWorldTimerManager().ClearTimer(match_timer_handle);

	const FQTMatchResult result = build_time_up_result(qt_game_state);
	qt_game_state->auth_set_match_result(result);
	qt_game_state->auth_set_match_phase(EQTMatchPhase::Ended);

	UE_LOG(LogTemp, Log, TEXT("!! 제한 시간 종료, 전원 실패"));

	for (const FQTPlayerResult& player_result : result.rankings)
	{
		UE_LOG(LogTemp, Log, TEXT("!! 순위: %d등 / PlayerId: %d / 게이지: %d / 미션: %d / 몸통박치기: %d/%d / 부장 피격 스턴: %d"),
			player_result.rank,
			player_result.player_id,
			player_result.anger_gauge,
			player_result.missions_completed,
			player_result.body_slam_hits,
			player_result.body_slam_attempts,
			player_result.boss_stuns_received);
	}

}

/** 시간 종료로 인한 실패 **/
FQTMatchResult AQTGameMode::build_time_up_result(AQTGameState* in_game_state)
{
	FQTMatchResult result;

	result.end_reason = EQTMatchEndReason::TimeUp;
	result.winner_player_id = INDEX_NONE;

	for (APlayerState* player_state : in_game_state->PlayerArray)
	{
		AQTPlayerState* qt_player_state = Cast<AQTPlayerState>(player_state);

		if (!qt_player_state)
		{
			continue;
		}

		FQTPlayerResult player_result;
		player_result.player_id = qt_player_state->GetPlayerId();
		player_result.player_name = qt_player_state->GetPlayerName();
		player_result.anger_gauge = qt_player_state->get_anger_gauge();
		player_result.quit_ready = qt_player_state->is_quit_ready();
		player_result.quit_ready_time = qt_player_state->get_quit_ready_time();
		player_result.quit_success = false;
		player_result.missions_completed = qt_player_state->get_missions_completed();
		player_result.body_slam_attempts = qt_player_state->get_body_slam_attempts();
		player_result.body_slam_hits = qt_player_state->get_body_slam_hits();
		player_result.boss_stuns_received = qt_player_state->get_boss_stuns_received();

		result.rankings.Add(player_result);
	}

	/** 순위 정렬: 게이지 내림차순, 퇴사 가능 여부, 퇴사 가능 시각, PlayerId 오름차순 **/
	result.rankings.Sort(
		[](const FQTPlayerResult& in_a, const FQTPlayerResult& in_b)
		{
			if (in_a.anger_gauge != in_b.anger_gauge)
			{
				return in_a.anger_gauge > in_b.anger_gauge;
			}

			if (in_a.quit_ready != in_b.quit_ready)
			{
				return in_a.quit_ready;
			}

			if (in_a.quit_ready && in_a.quit_ready_time != in_b.quit_ready_time)
			{
				return in_a.quit_ready_time < in_b.quit_ready_time;
			}

			return in_a.player_id < in_b.player_id;
		}
	);

	/** 순위 부여: 1부터 시작 **/
	for (int32 index = 0; index < result.rankings.Num(); ++index)
	{
		result.rankings[index].rank = index + 1;
	}

	return result;
}

bool AQTGameMode::try_pick_letter(
	APlayerController* in_player_controller,
	AActor* in_letter_actor
)
{
	if (!HasAuthority() || !IsValid(in_player_controller) || !IsValid(in_letter_actor))
	{
		return false;
	}

	AQTGameState* qt_game_state = GetGameState<AQTGameState>();
	APawn* player_pawn = in_player_controller->GetPawn();
	AQTPlayerState* qt_player_state =
		in_player_controller->GetPlayerState<AQTPlayerState>();

	if (!qt_game_state || !player_pawn || !qt_player_state
		|| in_letter_actor->GetWorld() != GetWorld()
		|| !in_letter_actor->ActorHasTag(TEXT("QTLetter"))
		|| qt_game_state->get_match_phase() != EQTMatchPhase::Playing
		|| !qt_game_state->is_letter_released()
		|| (qt_game_state->get_letter_state() != EQTLetterState::AtSpawn
			&& qt_game_state->get_letter_state() != EQTLetterState::Dropped)
		|| qt_game_state->get_letter_holder()
		|| (qt_game_state->get_letter_state() == EQTLetterState::Dropped
			&& letter_actor.Get() != in_letter_actor))
	{
		return false;
	}

	/** 테스트용 줍기 거리: 플레이어와 사직서 사이 200cm 이내 **/
	const float pick_distance = 200.0f;

	if (FVector::DistSquared(
		player_pawn->GetActorLocation(),
		in_letter_actor->GetActorLocation()
	) > FMath::Square(pick_distance))
	{
		return false;
	}

	/** 같은 액터를 낙하 위치로 옮길 때 위치가 클라이언트에도 전달되도록 함 **/
	in_letter_actor->SetReplicateMovement(true);

	qt_game_state->auth_set_letter_held(qt_player_state);
	letter_actor = in_letter_actor;

	UE_LOG(LogTemp, Log, TEXT("!! 사직서 줍기 성공. PlayerId: %d"),
		qt_player_state->GetPlayerId());

	return true;
}
