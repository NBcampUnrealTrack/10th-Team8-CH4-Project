#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "QTDebugDev.generated.h"

/** 개발 중 호스트 콘솔에서만 사용하는 테스트용 플레이어 컨트롤러 **/
UCLASS()
class QUIT_API AQTDebugDev : public APlayerController
{
	GENERATED_BODY()

public:
	/** 서버 전용. 지정한 PlayerId의 게이지에 테스트 점수를 지급함 **/
	UFUNCTION(Exec)
	void qt_add_gauge(int32 in_player_id, int32 in_amount);
};
