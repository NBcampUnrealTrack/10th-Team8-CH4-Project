#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MissionActor.h"
#include "MissionDataTable.generated.h"

/**미션별 설정 데이터 저장*/
USTRUCT(BlueprintType)
struct FMissionDataTable : public FTableRowBase
{
	GENERATED_BODY()

    /** 미션 이름 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText missionName;

    /** 미션 상호작용 유형 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EMissionType missionType = EMissionType::Press;

    /** 미션 완료 보상 점수 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 rewardScore = 10;

    /** 미션 완료 후 쿨타임 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float cooldownTime = 40.0f;

    /** Hold 미션 필요 시간 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float holdDuration = 3.0f;

    /** Mash 미션 필요 입력 횟수 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 mashRequiredCount = 10;

    /** Mash 진행도 감소 시작 시간 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float mashDecayDelay = 1.0f;

    /** Mash 진행도 감소 간격 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float mashDecayInterval = 0.5f;

    /** 미션에 시작 아이템 필요한지 여부 (체크 : 아이템 필요)*/
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Item")
	bool bRequiresItem = false;
	
    // 미션 수행에 필요한 아이템 ID
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName requiredItemId = NAME_None;

};


/** 메신저 대화 한 단계 */
USTRUCT(BlueprintType)
struct FMessengerStepData
{
    GENERATED_BODY()

    // 상대방이 보내는 메시지
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText message;

    // 플레이어가 선택할 수 있는 답장 3개
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText reply0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText reply1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText reply2;
};

/** 메신저 미션의 전체 대화 데이터 */
USTRUCT(BlueprintType)
struct FMessengerDataTable : public FTableRowBase
{
    GENERATED_BODY()

    // 메신저 상대 이름
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText partnerName;

    // 순서대로 진행할 대화 목록
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FMessengerStepData> steps;
};