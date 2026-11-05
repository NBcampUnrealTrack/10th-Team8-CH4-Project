//MiccionActor.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "MissionActor.generated.h"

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
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Mission")
	bool isMissionStarted = false;

	/**쿨타임 중인지 확인하는 변수. 거짓은 쿨타임이 끝났음을 의미*/
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Mission")
	bool isOnCooldown = false;

	/**쿨타임 대기 시간(초)*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	float cooldownTime = 40.0f;
	
	/**쿨타임 타이머 핸들*/
	FTimerHandle cooldownTimerHandle;


	//함수 ------------------------

	/** 미션 액터 생성자*/
	AMissionActor();

	/**미션이 완료되면 실행하는 함수*/
	void completeMission();

	/**미션을 시작하는 함수*/
	void startMission();

	/**쿨타임을 끝내는 함수*/
	void endCooldown();
	
	/** 복제할 변수들을 등록하는 함수*/
	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& outLifetimeProps
	) const override;
};
