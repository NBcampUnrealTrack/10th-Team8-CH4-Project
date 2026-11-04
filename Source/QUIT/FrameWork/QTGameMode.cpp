#include "QTGameMode.h"

#include "QTGameState.h"
#include "QTPlayerState.h"

AQTGameMode::AQTGameMode()
{
	GameStateClass = AQTGameState::StaticClass();
	PlayerStateClass = AQTPlayerState::StaticClass();
}

void AQTGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
		UE_LOG(LogTemp, Log, TEXT("!! 플레이어가 서버에 입장했습니다."));

	AQTGameState* qt_game_state = GetGameState<AQTGameState>();

	/** GameState가 준비되지 않았다면 인원을 읽지 않는다 **/
	if (!qt_game_state)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! GameState를 찾지 못해 입장 인원을 확인할 수 없습니다."));
		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("!! 플레이어 입장. 현재 인원: %d명"),
		qt_game_state->PlayerArray.Num()
	);
}
