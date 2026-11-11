#include "Item/ItemDefinition.h"
#include "Item/ItemLog.h"

// ─────────────────────────────────────────────
// UItemDefinition (공통 부모)
// ─────────────────────────────────────────────

FPrimaryAssetId UItemDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType("Item"), GetFName());
}

FString UItemDefinition::GetDebugString() const
{
	return FString::Printf(
		TEXT("[%s] 이름=%s, 분류=%s, 최대중첩=%d, 메시=%s, 아이콘=%s"),
		*GetName(),
		*DisplayName.ToString(),
		*UEnum::GetValueAsString(GetCategory()),
		MaxStack,
		WorldMesh.IsNull() ? TEXT("없음") : *WorldMesh.GetAssetName(),
		Icon.IsNull() ? TEXT("없음") : *Icon.GetAssetName());
}

void UItemDefinition::LogItemInfo() const
{
	// 자식 클래스의 GetDebugString()까지 포함된 전체 정보를 로그로 출력
	UE_LOG(LogItem, Log, TEXT("%s"), *GetDebugString());

	if (DisplayName.IsEmpty())
	{
		UE_LOG(LogItem, Warning, TEXT("[%s] DisplayName이 비어 있습니다."), *GetName());
	}
	if (WorldMesh.IsNull())
	{
		UE_LOG(LogItem, Warning, TEXT("[%s] WorldMesh가 지정되지 않았습니다."), *GetName());
	}
}

// ─────────────────────────────────────────────
// UConsumableItemDefinition (소모성)
// ─────────────────────────────────────────────

FString UConsumableItemDefinition::GetDebugString() const
{
	// 그 뒤에 소모성 전용 정보(효과 ID, 효과 설명, 지속 시간)
	return FString::Printf(
		TEXT("%s | 효과ID=%s, 효과=%s, 지속시간=%.1f초"),
		*Super::GetDebugString(),
		*EffectId.ToString(),
		*EffectDescription.ToString(),
		Duration);
}

// ─────────────────────────────────────────────
// UMissionItemDefinition (미션용)
// ─────────────────────────────────────────────

FString UMissionItemDefinition::GetDebugString() const
{
	// 부모의 공통 정보 + 미션 전용 정보(미션 ID, 미션 설명)
	return FString::Printf(
		TEXT("%s | 미션ID=%s, 미션=%s"),
		*Super::GetDebugString(),
		*MissionId.ToString(),
		*MissionDescription.ToString());
}

// ─────────────────────────────────────────────
// USpecialItemDefinition (특수)
// ─────────────────────────────────────────────

FString USpecialItemDefinition::GetDebugString() const
{
	// Super는 UMissionItemDefinition이므로 공통 정보 + 미션 정보가 이미 포함
	// 여기에 특수 전용 정보(별도 슬롯, 맵에 하나만)
	return FString::Printf(
		TEXT("%s | 별도슬롯=%s, 맵에하나만=%s"),
		*Super::GetDebugString(),
		bUsesSeparateSlot ? TEXT("O") : TEXT("X"),
		bUniqueInWorld ? TEXT("O") : TEXT("X"));
}
