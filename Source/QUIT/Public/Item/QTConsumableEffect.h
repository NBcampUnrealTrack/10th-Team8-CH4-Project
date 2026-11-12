#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "QTConsumableEffect.generated.h"

class AQUITCharacter;
class UConsumableItemDefinition;

/** 소모성 아이템의 실제 효과. 아이템마다 다른 자식 클래스를 DA에서 선택함 **/
UCLASS(Abstract)
class QUIT_API UQTConsumableEffect : public UObject
{
	GENERATED_BODY()

public:
	/** 서버에서 사용을 처리함. true면 아이템 한 개를 소모함 **/
	virtual bool apply(
		AQUITCharacter* in_character,
		const UConsumableItemDefinition* in_item
	) const;
};

/** 커피: 사용자에게 이동 속도 버프를 적용함 **/
UCLASS()
class QUIT_API UQTCoffeeEffect : public UQTConsumableEffect
{
	GENERATED_BODY()

public:
	virtual bool apply(
		AQUITCharacter* in_character,
		const UConsumableItemDefinition* in_item
	) const override;
};

/** 간식: 조준한 부장에게 스턴을 시도. 빗나가도 소모함 **/
UCLASS()
class QUIT_API UQTSnackEffect : public UQTConsumableEffect
{
	GENERATED_BODY()

public:
	virtual bool apply(
		AQUITCharacter* in_character,
		const UConsumableItemDefinition* in_item
	) const override;
};
