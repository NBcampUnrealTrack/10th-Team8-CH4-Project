#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "QTPlayerState.generated.h"

/** 플레이어별 게이지와 최초 퇴사 가능 시각 **/
UCLASS()
class QUIT_API AQTPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	/** 플레이어별 복제 속성(서버·클라)**/
	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& OutLifetimeProps
	) const override;


	/** 서버 전용. 양수의 분노 게이지를 상한 없이 추가한다... 일단은 **/
	void auth_add_anger_gauge(int32 in_amount);

	/** 서버 전용. 처음 퇴사 가능 상태가 될 때의 서버 시각을 저장 **/
	void auth_set_quit_ready(double in_ready_server_time);

	/** 서버·클라: 조회하는 현재 게이지. 누적 점수. **/
	UFUNCTION(BlueprintPure, Category="QT|Gauge")
	int32 get_anger_gauge() const;

	/** 서버·클라: 조회	하는 퇴사 가능 여부. 도달시 true **/
	UFUNCTION(BlueprintPure, Category="QT|Gauge")
	bool is_quit_ready() const;

	/** 서버·클라: 최초 기준치 도달 서버 시각. 미도달이면 -1이다 **/
	UFUNCTION(BlueprintPure, Category="QT|Gauge")
	double get_quit_ready_time() const;

protected:
	/** 서버·클라: 게이지 변경을 GameState로. 서버는 변경 직후 직접 호출 **/
	UFUNCTION()
	void on_rep_anger_gauge();

	/** 서버·클라: 최초 퇴사 가능 상태를 GameState로. 서버는 변경 직후 직접 호출 **/
	UFUNCTION()
	void on_rep_quit_ready();

	/** 서버 변경, 클라이언트에 복제하는 누적 게이지 **/
	UPROPERTY(ReplicatedUsing=on_rep_anger_gauge)
	int32 anger_gauge = 0;

	/** 서버 변경, 클라이언트에 복제하는 퇴사 가능 여부 **/
	UPROPERTY(ReplicatedUsing=on_rep_quit_ready)
	bool quit_ready = false;

	/** 최초 기준치 도달 서버 시각. 미도달이면 -1 **/
	UPROPERTY(Replicated)
	double quit_ready_time = -1.0;
};
