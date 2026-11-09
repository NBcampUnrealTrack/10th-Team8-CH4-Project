#include "QTDebugDev.h"

#include "Engine/World.h"
#include "../FrameWork/QTGameMode.h"
#include "../FrameWork/QTGameState.h"
#include "../FrameWork/QTPlayerState.h"

void AQTDebugDev::qt_add_gauge(int32 in_player_id, int32 in_amount)
{
	/** 클라이언트 콘솔에서 실행해도 서버 점수를 변경하지 않는다 **/
	if (!HasAuthority() || !GetWorld())
	{
		UE_LOG(LogTemp, Warning, TEXT("!! qt_add_gauge는 호스트에서만 실행하세요."));
		return;
	}

	AQTGameMode* qt_game_mode = GetWorld()->GetAuthGameMode<AQTGameMode>();
	AQTGameState* qt_game_state = GetWorld()->GetGameState<AQTGameState>();

	if (!qt_game_mode || !qt_game_state)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! qt_add_gauge: GameMode 또는 GameState가 없습니다."));
		return;
	}

	for (APlayerState* player_state : qt_game_state->PlayerArray)
	{
		AQTPlayerState* qt_player_state = Cast<AQTPlayerState>(player_state);

		if (!qt_player_state
			|| qt_player_state->GetPlayerId() != in_player_id)
		{
			continue;
		}

		/** QTDebug는 실제 미션 성공을 뜻하지 않는 테스트 식별자다 **/
		if (!qt_game_mode->add_anger_gauge(
			qt_player_state,
			in_amount,
			FName(TEXT("QTDebug"))
		))
		{
			UE_LOG(LogTemp, Warning, TEXT("!! qt_add_gauge: 지급 거부. 매치 상태·점수를 확인하세요."));
		}

		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("!! qt_add_gauge: PlayerId %d를 찾지 못했습니다."),
		in_player_id);
}
