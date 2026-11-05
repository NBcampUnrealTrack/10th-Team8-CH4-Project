#include "Item/ItemPickup.h"
#include "Item/ItemDefinition.h"
#include "Item/ItemLog.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/AssetManager.h"

AItemPickup::AItemPickup()
{
	// [최적화] 아이템은 매 프레임 처리할 로직이 없으므로 Tick을 완전히 끕니다.
	// 아이템이 수십 개 놓여 있어도 Tick 비용이 0입니다.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// 메시 컴포넌트를 만들고 루트로 지정합니다. (액터의 위치/회전 기준이 됩니다.)
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	// 플레이어가 지나가도 막히지 않고 겹치기만 하도록 설정합니다.
	// 나중에 상호작용 범위 판정(오버랩/트레이스)을 붙일 때 그대로 사용할 수 있습니다.
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Mesh->SetGenerateOverlapEvents(true);

	// [최적화] 작은 소품이라 그림자를 생략해서 렌더링 비용을 줄입니다.
	Mesh->SetCastShadow(false);
}

void AItemPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	// 에디터에서 레벨을 편집하는 중에만 동작하는 코드입니다. (패키징된 게임에는 포함되지 않음)
	// 데이터 에셋을 바꾸자마자 뷰포트에 메시가 보이도록 동기 로드합니다.
	// 에디터 편의 기능이므로 동기 로드를 써도 게임 성능에는 영향이 없습니다.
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

	// 데이터 에셋을 지정하지 않는 것이 가장 흔한 설정 실수이므로 에러 로그로 바로 알려줍니다.
	if (!ItemDefinition)
	{
		UE_LOG(LogItem, Error, TEXT("[%s] ItemDefinition이 지정되지 않았습니다!"), *GetName());
		return;
	}

	// 어떤 아이템이 스폰됐는지 한 줄로 확인할 수 있습니다.
	UE_LOG(LogItem, Log, TEXT("[%s] 스폰됨 -> %s"), *GetName(), *ItemDefinition->GetDebugString());

	// 실제 게임 중에는 비동기로 메시를 불러옵니다.
	ApplyMesh();
}

void AItemPickup::ApplyMesh()
{
	if (!ItemDefinition || ItemDefinition->WorldMesh.IsNull())
	{
		UE_LOG(LogItem, Warning, TEXT("[%s] 적용할 WorldMesh가 없습니다."), *GetName());
		return;
	}

	// 람다 안에서 'this'를 그대로 쓰면, 로드가 끝나기 전에 액터가 삭제됐을 때 크래시가 납니다.
	// 그래서 약참조(TWeakObjectPtr)로 잡아두고, 로드 완료 시점에 살아있는지 확인합니다.
	TWeakObjectPtr<AItemPickup> WeakThis(this);

	// [최적화] 비동기 로드: 메시를 불러오는 동안 게임이 멈추지 않습니다. (히칭 방지)
	// 반환된 핸들(MeshHandle)을 멤버로 들고 있어야 로드된 에셋이 메모리에서 바로 해제되지 않습니다.
	MeshHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		ItemDefinition->WorldMesh.ToSoftObjectPath(),
		FStreamableDelegate::CreateLambda([WeakThis]()
			{
				// 로드 완료 시점에 액터가 이미 사라졌다면 아무것도 하지 않습니다.
				AItemPickup* Self = WeakThis.Get();
				if (!Self || !Self->ItemDefinition)
				{
					return;
				}

				// 로드가 끝났으므로 Get()으로 실제 메시 객체를 얻을 수 있습니다.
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
	// 데이터 에셋이 가진 정보를 그대로 출력합니다. (실제 출력 로직은 데이터 에셋 쪽에 있음)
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

	// 카테고리에 따라 서로 다른 동작을 "로그로만" 시뮬레이션합니다.
	// 나중에 실제 기능을 구현할 때는 아래 UE_LOG 자리를 실제 효과 호출로 바꾸면 됩니다.
	switch (ItemDefinition->GetCategory())
	{
	case EItemCategory::Consumable:
		// 부모 타입(UItemDefinition*)을 자식 타입으로 변환(Cast)해야 소모성 전용 변수에 접근할 수 있습니다.
		// 실패하면 nullptr이므로 if로 안전하게 확인합니다.
		if (const UConsumableItemDefinition* Consumable = Cast<UConsumableItemDefinition>(ItemDefinition))
		{
			UE_LOG(LogItem, Log, TEXT("[사용] 소모성 '%s' 사용 -> 효과ID=%s, 효과=%s, 지속=%.1f초"),
				*ItemName, *Consumable->EffectId.ToString(),
				*Consumable->EffectDescription.ToString(), Consumable->Duration);
		}
		break;

		// 특수 아이템도 미션용의 자식이므로, 같은 Cast로 미션 정보를 읽을 수 있습니다.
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