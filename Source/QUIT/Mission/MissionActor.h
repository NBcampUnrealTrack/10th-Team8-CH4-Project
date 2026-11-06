//MiccionActor.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MissionActor.generated.h"

class APlayerState;

/**미션 상호작용 유형*/
UENUM(BlueprintType)
enum class EMissionType : uint8
{
	Press,
	Hold,
	Mash,
	Special//아이템 필요한 미션
};

UCLASS()
class QUIT_API AMissionActor : public AActor
{
	GENERATED_BODY()
	
public:	
	//변수----------------------

	/**미션 이름*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	FText missionName;

	/**미션 완료 시 지급되는 점수*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	int32 rewardScore = 10;

	/** 미션이 시작되었는지 확인 */
	UPROPERTY(ReplicatedUsing = onRepMissionStarted, BlueprintReadOnly, Category = "Mission")
	bool isMissionStarted = false;

	/**쿨타임 중인지 확인하는 변수. 거짓은 쿨타임이 끝났음을 의미*/
	UPROPERTY(ReplicatedUsing = onRepCooldown,
		BlueprintReadOnly, Category = "Mission")
	bool isOnCooldown = false;

	/**쿨타임 대기 시간(초)*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	float cooldownTime = 40.0f;
	
	/**쿨타임 타이머 핸들*/
	FTimerHandle cooldownTimerHandle;

	/**미션 상호작용 유형*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	EMissionType missionType = EMissionType::Press;

	/**현재 미션 수행 중인 플레이어*/
	TWeakObjectPtr<APlayerState> currentMissionPlayer;

	/** hold 미션 타이머*/
	FTimerHandle holdTimerHandle;
	
	/**hold 미션 완료까지 필요한 시간(초)*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	float holdDuration = 3.0f;


	//함수 ------------------------

	/** 미션 액터 생성자*/
	AMissionActor();

	/**미션이 완료되면 실행하는 함수, 실행시 쿨타임 시작됨*/
	void completeMission();

	/**미션을 시작하는 함수*/
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void startMission(APlayerState* playerState);

	/**쿨타임을 끝내는 함수*/
	void endCooldown();
	
	/** 복제할 변수들을 등록하는 함수*/
	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& outLifetimeProps
	) const override;
	
	/**hold 미션 시작했다가 플레이어가 진행 취소(실패)*/
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void cancelMission(APlayerState* playerState);

	//로그용-----------------------------

	/** 미션 시작 상태가 클랑이언트 복제될 때 호출(로그용)*/
	UFUNCTION()
	void onRepMissionStarted();

	/**클라이언트에서 쿨타임 생긴되면 호출(로그용)*/
	UFUNCTION()
	void onRepCooldown();

	/**액터의 플레이 시작 시 호출(로그용)*/
	//virtual void BeginPlay() override;


};