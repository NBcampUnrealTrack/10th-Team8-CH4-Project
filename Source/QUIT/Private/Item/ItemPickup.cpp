#include "Item/ItemPickup.h"
#include "Item/ItemDefinition.h"
#include "Item/ItemLog.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/AssetManager.h"

AItemPickup::AItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// 메시 컴포넌트를 만들고 루트로 지정 (액터의 위치/회전 기준이 됩니다.)
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	// 플레이어가 지나가도 막히지 않고 겹치기만 하도록 설정
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Mesh->SetGenerateOverlapEvents(true);

	Mesh->SetCastShadow(false);
}

void AItemPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		if (ItemDefinition && !ItemDefinition->WorldMesh.IsNull())
		{
			Mesh->SetStaticMesh(ItemDefinition->WorldMesh.LoadSynchronous());
		}
	}
#endif
}

void AItemPickup::BeginPlay()
{
	Super::BeginPlay();

	if (!ItemDefinition)
	{
		UE_LOG(LogItem, Error, TEXT("[%s] ItemDefinition이 지정되지 않았습니다!"), *GetName());
		return;
	}

	// 어떤 아이템이 스폰됐는지 확인
	UE_LOG(LogItem, Log, TEXT("[%s] 스폰됨 -> %s"), *GetName(), *ItemDefinition->GetDebugString());

	ApplyMesh();
}

void AItemPickup::ApplyMesh()
{
	if (!ItemDefinition || ItemDefinition->WorldMesh.IsNull())
	{
		UE_LOG(LogItem, Warning, TEXT("[%s] 적용할 WorldMesh가 없습니다."), *GetName());
		return;
	}

	TWeakObjectPtr<AItemPickup> WeakThis(this);

	MeshHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		ItemDefinition->WorldMesh.ToSoftObjectPath(),
		FStreamableDelegate::CreateLambda([WeakThis]()
			{
				AItemPickup* Self = WeakThis.Get();
				if (!Self || !Self->ItemDefinition)
				{
					return;
				}

				if (UStaticMesh* Loaded = Self->ItemDefinition->WorldMesh.Get())
				{
					Self->Mesh->SetStaticMesh(Loaded);
					UE_LOG(LogItem, Log, TEXT("[%s] 메시 비동기 로드 완료: %s"), *Self->GetName(), *Loaded->GetName());
				}
				else
				{
					UE_LOG(LogItem, Error, TEXT("[%s] 메시 로드 실패"), *Self->GetName());
				}
			}));
}

void AItemPickup::DebugLogInfo()
{
	if (!ItemDefinition)
	{
		UE_LOG(LogItem, Error, TEXT("[%s] ItemDefinition이 없습니다."), *GetName());
		return;
	}
	ItemDefinition->LogItemInfo();
}

void AItemPickup::DebugTrigger()
{
	if (!ItemDefinition)
	{
		UE_LOG(LogItem, Error, TEXT("[%s] ItemDefinition이 없어서 테스트할 수 없습니다."), *GetName());
		return;
	}

	const FString ItemName = ItemDefinition->DisplayName.ToString();

	switch (ItemDefinition->GetCategory())
	{
	case EItemCategory::Consumable:

		if (const UConsumableItemDefinition* Consumable = Cast<UConsumableItemDefinition>(ItemDefinition))
		{
			UE_LOG(LogItem, Log, TEXT("[사용] 소모성 '%s' 사용 -> 효과ID=%s, 효과=%s, 지속=%.1f초"),
				*ItemName, *Consumable->EffectId.ToString(),
				*Consumable->EffectDescription.ToString(), Consumable->Duration);
		}
		break;

	case EItemCategory::Mission:
	case EItemCategory::Special:
		if (const UMissionItemDefinition* Mission = Cast<UMissionItemDefinition>(ItemDefinition))
		{
			UE_LOG(LogItem, Log, TEXT("[상호작용] '%s'(%s) 상호작용 -> 미션ID=%s, 미션=%s"),
				*ItemName, *UEnum::GetValueAsString(ItemDefinition->GetCategory()),
				*Mission->MissionId.ToString(), *Mission->MissionDescription.ToString());
		}
		break;
	}
}