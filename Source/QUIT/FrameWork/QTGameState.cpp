#include "QTGameState.h"

#include "Net/UnrealNetwork.h"
/** 사직서 보유자의 PlayerId를 로그에 출력하기 위한 include (추가) **/
#include "QTPlayerState.h"

void AQTGameState::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AQTGameState, match_phase);
	DOREPLIFETIME(AQTGameState, match_start_server_time);
	DOREPLIFETIME(AQTGameState, match_end_server_time);
	DOREPLIFETIME(AQTGameState, match_result);
	DOREPLIFETIME(AQTGameState, letter_released);
	DOREPLIFETIME(AQTGameState, letter_state);
	DOREPLIFETIME(AQTGameState, letter_holder);

}

void AQTGameState::auth_set_match_phase(EQTMatchPhase in_phase)
{
	if (!HasAuthority())
	{
		return;
	}

	if (match_phase == in_phase)
	{
		return;
	}

	match_phase = in_phase;
	on_rep_match_phase();
}

/** 서버 전용. 시작·종료 서버 시각을 설정함 **/
void AQTGameState::auth_set_match_times(
	double in_start_server_time,
	double in_end_server_time
)
{
	if (!HasAuthority())
	{
		return;
	}

	if (in_start_server_time < 0.0
		|| in_end_server_time <= in_start_server_time)
	{
		return;
	}

	match_start_server_time = in_start_server_time; /**시작 시각은 0 이상이어야 함**/
	match_end_server_time = in_end_server_time; /**종료 시각은 시작 시각보다 뒤에 있어야 함**/
}

/** 서버 전용. 확정된 매치 결과를 저장함 **/
void AQTGameState::auth_set_match_result(const FQTMatchResult& in_result)
{
	if (!HasAuthority())
	{
		return;
	}

	/** 결과가 확정되면 종료 이벤트 발생 가능 여부를 확인함 **/
	match_result = in_result;
	on_rep_match_result();
}

void AQTGameState::auth_set_letter_released()
{
	if (!HasAuthority() || letter_released)
	{
		return;
	}

	/** 처음 풀릴 때는 등장 위치 상태로 시작함 **/
	letter_state = EQTLetterState::AtSpawn;
	letter_released = true;
	on_rep_letter_released();
}

EQTMatchPhase AQTGameState::get_match_phase() const
{
	return match_phase;
}

double AQTGameState::get_remaining_time() const
{
	/** 시작 전·종료 후 또는 유효한 종료 시각이 없으면 남은 시간은 0이다 **/
	if (match_phase != EQTMatchPhase::Playing
		|| match_end_server_time < 0.0)
	{
		return 0.0;
	}

	return FMath::Max(
		0.0,
		match_end_server_time - GetServerWorldTimeSeconds()
	);
}

double AQTGameState::get_elapsed_ratio() const
{
	/** 유효한 매치 시각을 받기 전에는 비율을 계산하지 않음 **/
	if (match_start_server_time < 0.0
		|| match_end_server_time <= match_start_server_time)
	{
		return 0.0;
	}

	const double duration =
		match_end_server_time - match_start_server_time;
	const double elapsed =
		GetServerWorldTimeSeconds() - match_start_server_time;

	return FMath::Clamp(elapsed / duration, 0.0, 1.0);
}

FQTMatchResult AQTGameState::get_match_result() const
{
	return match_result;
}

bool AQTGameState::is_letter_released() const
{
	return letter_released;
}

EQTLetterState AQTGameState::get_letter_state() const
{
	return letter_state;
}

void AQTGameState::notify_anger_gauge_changed(
	AQTPlayerState* in_player,
	int32 in_gauge
)
{
	on_anger_gauge_changed.Broadcast(in_player, in_gauge);
}

void AQTGameState::notify_quit_ready(AQTPlayerState* in_player)
{
	on_quit_ready.Broadcast(in_player);
}

void AQTGameState::on_rep_match_phase()
{
	on_match_phase_changed.Broadcast(match_phase);
	try_broadcast_match_ended();
}

void AQTGameState::on_rep_match_result()
{
	try_broadcast_match_ended();
}

void AQTGameState::on_rep_letter_released()
{
	if (letter_released)
	{
		on_letter_released.Broadcast();
	}
}

void AQTGameState::on_rep_letter_holder()
{
	if (cached_letter_holder == letter_holder)
	{
		return;
	}

	/** 이전 보유자를 알린 뒤 새 보유자를 로컬에 기억함 **/
	AQTPlayerState* old_holder = cached_letter_holder;
	cached_letter_holder = letter_holder;
	on_letter_holder_changed.Broadcast(old_holder, letter_holder);

	/** 서버 변경·클라이언트 복제에서 같은 보유자 PlayerId를 받았는지 확인함 (추가) **/
	UE_LOG(
		LogTemp,
		Log,
		TEXT("!! 사직서 보유자 변경 [%s]. 이전 PlayerId: %d / 새 PlayerId: %d"),
		HasAuthority() ? TEXT("서버") : TEXT("클라이언트"),
		old_holder ? old_holder->GetPlayerId() : INDEX_NONE,
		letter_holder ? letter_holder->GetPlayerId() : INDEX_NONE
	);
}

void AQTGameState::try_broadcast_match_ended()
{
	/** 상태와 결과는 복제 순서가 다를 수 있으므로 둘 다 확인함 **/
	if (match_ended_notified
		|| match_phase != EQTMatchPhase::Ended
		|| match_result.end_reason == EQTMatchEndReason::None)
	{
		return;
	}

	match_ended_notified = true;
	on_match_ended.Broadcast(match_result);
}

void AQTGameState::auth_set_letter_held(AQTPlayerState* in_holder)
{
	if (!HasAuthority()
		|| !in_holder
		|| !letter_released
		|| (letter_state != EQTLetterState::AtSpawn
			&& letter_state != EQTLetterState::Dropped))
	{
		return;
	}

	letter_holder = in_holder;
	letter_state = EQTLetterState::Held;
	on_rep_letter_holder();
}

AQTPlayerState* AQTGameState::get_letter_holder() const
{
	return letter_holder;
}

void AQTGameState::auth_set_letter_dropped()
{
	if (!HasAuthority()
		|| letter_state != EQTLetterState::Held
		|| !letter_holder)
	{
		return;
	}

	/** 보유자 변경 알림을 보내기 전에 낙하 상태를 기록함 **/
	letter_state = EQTLetterState::Dropped;
	letter_holder = nullptr;
	on_rep_letter_holder();
}
