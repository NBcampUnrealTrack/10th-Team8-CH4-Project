#include "Item/ItemDefinition.h"
#include "Item/ItemLog.h"

// ─────────────────────────────────────────────
// UItemDefinition (공통 부모)
// ─────────────────────────────────────────────

FPrimaryAssetId UItemDefinition::GetPrimaryAssetId() const
{
	// "Item"이라는 타입과 에셋 이름으로 고유 ID를 만듭니다.
	// 나중에 에셋 매니저로 모든 아이템 목록을 한 번에 불러올 때 필요합니다.
	return FPrimaryAssetId(FPrimaryAssetType("Item"), GetFName());
}

FString UItemDefinition::GetDebugString() const
{
	// 모든 아이템이 공통으로 가진 정보를 문자열로 만듭니다.
	// GetCategory()는 가상 함수라서, 실제 자식 클래스(소모성/미션/특수)에 맞는 값이 나옵니다.
	// Soft 참조는 IsNull()로 비어있는지 먼저 확인하고, 이름만 가져오므로 에셋을 로드하지 않습니다.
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
	// 자식 클래스의 GetDebugString()까지 포함된 전체 정보를 로그로 출력합니다.
	UE_LOG(LogItem, Log, TEXT("%s"), *GetDebugString());

	// 에셋을 만들 때 흔히 빠뜨리는 항목을 경고로 알려줍니다. (테스트 중 설정 실수를 바로 찾기 위함)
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
	// Super::GetDebugString()으로 부모의 공통 정보를 먼저 가져오고,
	// 그 뒤에 소모성 전용 정보(효과 ID, 효과 설명, 지속 시간)를 덧붙입니다.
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
	// Super는 UMissionItemDefinition이므로 공통 정보 + 미션 정보가 이미 포함되어 있습니다.
	// 여기에 특수 전용 정보(별도 슬롯, 맵에 하나만)를 덧붙입니다.
	return FString::Printf(
		TEXT("%s | 별도슬롯=%s, 맵에하나만=%s"),
		*Super::GetDebugString(),
		bUsesSeparateSlot ? TEXT("O") : TEXT("X"),
		bUniqueInWorld ? TEXT("O") : TEXT("X"));
}