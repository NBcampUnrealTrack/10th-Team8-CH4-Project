#include "QTPlayerState.h"

#include "Engine/World.h"
#include "QTGameState.h"
#include "Net/UnrealNetwork.h"
#include "Item/ItemDefinition.h"
#include "Item/ItemPickup.h"

void AQTPlayerState::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AQTPlayerState, anger_gauge);
	DOREPLIFETIME(AQTPlayerState, quit_ready);
	DOREPLIFETIME(AQTPlayerState, quit_ready_time);
	DOREPLIFETIME(AQTPlayerState, general_item);
	DOREPLIFETIME(AQTPlayerState, mission_item);
}

void AQTPlayerState::auth_add_anger_gauge(int32 in_amount)
{
	if (!HasAuthority() || in_amount <= 0 || anger_gauge >= 100)
	{
		return;
	}

	AQTGameState* qt_game_state = GetWorld()
		? GetWorld()->GetGameState<AQTGameState>()
		: nullptr;

	if (!qt_game_state)
	{
		return;
	}

	/** 100을 넘는 점수는 버린다 **/
	const int32 old_gauge = anger_gauge;
	anger_gauge += FMath::Min(in_amount, 100 - anger_gauge);
	on_rep_anger_gauge();

	UE_LOG(LogTemp, Log, TEXT("!! 게이지 증가. PlayerId: %d / %d -> %d"),
		GetPlayerId(),
		old_gauge,
		anger_gauge
	);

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
bool AQTPlayerState::auth_store_item(
	UItemDefinition* in_item_definition,
	AItemPickup* in_source_pickup
)
{
	if (!HasAuthority() || !IsValid(in_item_definition))
	{
		return false;
	}

	switch (in_item_definition->GetCategory())
	{
	case EItemCategory::Consumable:
		if (general_item
			|| general_item_drop_pending
			|| !IsValid(in_source_pickup)
			|| in_source_pickup->GetWorld() != GetWorld()
			|| in_source_pickup->GetItemDefinition() != in_item_definition)
		{
			return false;
		}

		/** 액터가 사라지기 전에 그 액터의 종류와 위치를 기억함 **/
		general_item_pickup_class = in_source_pickup->GetClass();
		general_item_spawn_transform = in_source_pickup->GetActorTransform();
		general_item = in_item_definition;
		return true;

	case EItemCategory::Mission:
		if (mission_item
			|| !IsValid(in_source_pickup)
			|| in_source_pickup->GetWorld() != GetWorld()
			|| in_source_pickup->GetItemDefinition() != in_item_definition)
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

	if (in_item_definition->GetCategory() == EItemCategory::Consumable
		&& general_item == in_item_definition
		&& !general_item_drop_pending)
	{
		general_item = nullptr;
		general_item_pickup_class = nullptr;
		general_item_spawn_transform = FTransform::Identity;
	}
	else if (in_item_definition->GetCategory() == EItemCategory::Mission
		&& mission_item == in_item_definition)
	{
		mission_item = nullptr;
		mission_item_pickup_class = nullptr;
		mission_item_spawn_transform = FTransform::Identity;
	}
}

/** 서버 전용. 일반 아이템의 재등장 대기를 시작함 **/
bool AQTPlayerState::auth_begin_general_item_drop()
{
	if (!HasAuthority()
		|| general_item_drop_pending
		|| !IsValid(general_item)
		|| !general_item_pickup_class)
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

bool AQTPlayerState::auth_consume_general_item(
	UItemDefinition* in_expected_item
)
{
	if (!HasAuthority()
		|| general_item_drop_pending
		|| !IsValid(in_expected_item)
		|| general_item != in_expected_item)
	{
		return false;
	}

	general_item = nullptr;
	general_item_pickup_class = nullptr;
	general_item_spawn_transform = FTransform::Identity;
	return true;
}

/** 서버 전용. 요구 ID의 미션 아이템을 소모하고 재스폰 정보를 반환함 **/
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

	if (!HasAuthority()
		|| !has_mission_item(in_required_item_id)
		|| !mission_item_pickup_class)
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

	const UMissionItemDefinition* held_item =
		Cast<UMissionItemDefinition>(mission_item.Get());

	return IsValid(held_item)
		&& held_item->GetCategory() == EItemCategory::Mission
		&& held_item->MissionId == in_mission_id;
}

void AQTPlayerState::on_rep_anger_gauge()
{
	AQTGameState* qt_game_state = GetWorld()
		? GetWorld()->GetGameState<AQTGameState>()
		: nullptr;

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

	AQTGameState* qt_game_state = GetWorld()
		? GetWorld()->GetGameState<AQTGameState>()
		: nullptr;

	/** GameState가 아직 없으면 통지하지 않는다 **/
	if (qt_game_state)
	{
		qt_game_state->notify_quit_ready(this);
	}
}
