#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ItemTypes.h"
#include "ItemDefinition.generated.h"

class UStaticMesh;
class UTexture2D;

/**
 * 아이템 데이터의 최상위 부모 클래스입니다.
 * 인벤토리에는 이 에셋의 참조만 저장하고, 월드에는 AItemPickup이 이 에셋을 참조해서 표시합니다.
 * 직접 생성할 수 없으며 소모성/미션용/특수 하위 클래스를 사용하세요.
 */
UCLASS(Abstract, BlueprintType)
class QUIT_API UItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UItemDefinition() {}

	/** 에셋 매니저에서 "Item" 타입으로 등록하기 위한 ID를 반환합니다. */
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/** 이 아이템의 대분류(소모성/미션용/특수)를 반환합니다. */
	virtual EItemCategory GetCategory() const PURE_VIRTUAL(UItemDefinition::GetCategory, return EItemCategory::Consumable;);

	/** 아이템 정보를 한 줄 문자열로 만들어 반환합니다. 하위 클래스가 고유 정보를 덧붙입니다. */
	virtual FString GetDebugString() const;

	/** [테스트용] 이 아이템의 정보를 Output Log(LogItem)에 출력합니다. 에셋 디테일 패널의 버튼으로 실행할 수 있습니다. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Item|Debug")
	void LogItemInfo() const;

	/** 인벤토리와 UI에 표시되는 아이템 이름입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	/** 아이템 설명 문구입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (MultiLine = true))
	FText Description;

	/** 인벤토리 UI에 표시할 아이콘입니다. Soft 참조라서 필요할 때만 로드됩니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TSoftObjectPtr<UTexture2D> Icon;

	/** 월드에 놓였을 때 표시할 스태틱 메시입니다. Soft 참조라서 비동기로 로드됩니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TSoftObjectPtr<UStaticMesh> WorldMesh;

	/** 한 칸에 겹쳐서 가질 수 있는 최대 개수입니다. 1이면 겹치지 않습니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStack = 1;
};

/**
 * 소모성 아이템 데이터입니다. (커피, 간식 등)
 * 획득 후 플레이어가 단축키를 누르면 효과가 발동되는 아이템입니다.
 */
UCLASS(BlueprintType)
class QUIT_API UConsumableItemDefinition : public UItemDefinition
{
	GENERATED_BODY()

public:
	/** 소모성 카테고리를 반환합니다. */
	virtual EItemCategory GetCategory() const override { return EItemCategory::Consumable; }

	/** 소모성 전용 정보를 덧붙인 디버그 문자열을 반환합니다. */
	virtual FString GetDebugString() const override;

	/** 효과 종류를 구분하는 ID입니다. 기능 구현 시 이 값으로 분기하세요. (예: Coffee_Speed, Snack_Stun) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable")
	FName EffectId;

	/** 효과에 대한 설명 문구입니다. (예: 이동 속도 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable")
	FText EffectDescription;

	/** 효과 지속 시간(초)입니다. 0이면 즉시 효과입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consumable", meta = (ClampMin = "0.0"))
	float Duration = 0.f;
};

/**
 * 미션용 아이템 데이터입니다. (중요 서류, 다과, 에어컨 리모컨, 가위 등)
 * 아이템을 들고 해당 미션 장소에서 상호작용하면 미션이 완료됩니다.
 */
UCLASS(BlueprintType)
class QUIT_API UMissionItemDefinition : public UItemDefinition
{
	GENERATED_BODY()

public:
	/** 미션용 카테고리를 반환합니다. (특수 하위 클래스에서는 Special로 재정의됩니다.) */
	virtual EItemCategory GetCategory() const override { return EItemCategory::Mission; }

	/** 미션 전용 정보를 덧붙인 디버그 문자열을 반환합니다. */
	virtual FString GetDebugString() const override;

	/** 이 아이템이 사용되는 미션의 ID입니다. 미션 장소의 MissionId와 같으면 사용 가능합니다. (예: ShredDocument) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mission")
	FName MissionId;

	/** 미션 설명 문구입니다. (예: 3층 부장실 → 2층 파쇄기) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mission")
	FText MissionDescription;
};

/**
 * 특수 아이템 데이터입니다. (사직서)
 * 인벤토리와 별개로 손에 들고 다니며, 맵에 단 하나만 존재합니다.
 */
UCLASS(BlueprintType)
class QUIT_API USpecialItemDefinition : public UMissionItemDefinition
{
	GENERATED_BODY()

public:
	/** 특수 카테고리를 반환합니다. */
	virtual EItemCategory GetCategory() const override { return EItemCategory::Special; }

	/** 특수 전용 정보를 덧붙인 디버그 문자열을 반환합니다. */
	virtual FString GetDebugString() const override;

	/** true면 인벤토리 슬롯을 쓰지 않고 별도로 손에 들고 다닙니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special")
	bool bUsesSeparateSlot = true;

	/** true면 맵에 단 하나만 존재하는 아이템입니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special")
	bool bUniqueInWorld = true;
};