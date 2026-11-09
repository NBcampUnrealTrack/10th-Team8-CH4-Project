#include "QTPlayerState.h"

#include "Engine/World.h"
#include "QTGameState.h"
#include "Net/UnrealNetwork.h"

void AQTPlayerState::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AQTPlayerState, anger_gauge);
	DOREPLIFETIME(AQTPlayerState, quit_ready);
	DOREPLIFETIME(AQTPlayerState, quit_ready_time);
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
