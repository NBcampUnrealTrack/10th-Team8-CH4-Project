#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "QTGameSettings.generated.h"

/** 서버 매치 판정에 사용하는 설정 에셋 **/
UCLASS(BlueprintType)
class QUIT_API UQTGameSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 서버·클라. 설정 에셋의 기본값을 초기화함 **/
	UQTGameSettings();

	/** 서버에서 매치를 시작하는 데 필요한 최소 인원 **/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "QT|Settings",
		meta = (ClampMin = "1"))
	int32 min_players_to_start;

	/** 서버에서 최소 인원 충족 후 매치 시작까지 기다리는 시간 **/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "QT|Settings",
		meta = (ClampMin = "0.01"))
	float start_delay;

	/** 서버에서 사용하는 매치 제한 시간(초) **/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "QT|Settings",
		meta = (ClampMin = "1.0"))
	double match_duration;

	/** 서버에서 사직서를 풀기 위한 매치 경과 비율 **/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "QT|Settings",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float letter_release_ratio;

	/** 서버에서 일반 아이템을 원래 위치에 재등장시키기까지의 시간(초) **/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "QT|Settings",
		meta = (ClampMin = "0.01"))
	float general_item_respawn_delay;

	/** 서버에서 매치 제한 시간을 확인하는 간격(초) **/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "QT|Settings",
		meta = (ClampMin = "0.01"))
	float timer_check_interval;
};
