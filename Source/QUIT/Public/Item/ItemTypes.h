#pragma once

#include "CoreMinimal.h"
#include "ItemTypes.generated.h"

/** 아이템 대분류. 소모성은 단축키로 사용, 미션용과 특수는 미션 장소에서 상호작용합니다. */
UENUM(BlueprintType)
enum class EItemCategory : uint8
{
	/** 소모성: 획득 후 단축키를 누르면 효과가 발동됩니다. */
	Consumable UMETA(DisplayName = "소모성"),

	/** 미션용: 들고 미션 장소에 가서 상호작용하면 미션이 완료됩니다. */
	Mission    UMETA(DisplayName = "미션용"),

	/** 특수: 인벤토리와 별개로 손에 들고 다니는 아이템입니다. (예: 사직서) */
	Special    UMETA(DisplayName = "특수")
};