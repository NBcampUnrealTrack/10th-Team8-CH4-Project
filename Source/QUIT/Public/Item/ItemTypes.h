#pragma once

#include "CoreMinimal.h"
#include "ItemTypes.generated.h"

/** 아이템 대분류. 소모성은 단축키로 사용, 미션용과 특수는 미션 장소에서 상호작용 */
UENUM(BlueprintType)
enum class EItemCategory : uint8
{
	/** 소모성: 획득 후 단축키를 누르면 효과가 발동 */
	Consumable UMETA(DisplayName = "소모성"),

	/** 미션용: 들고 미션 장소에 가서 상호작용하면 미션이 완료 */
	Mission    UMETA(DisplayName = "미션용"),

	/** 특수: 사직서 */
	Special    UMETA(DisplayName = "특수")
};