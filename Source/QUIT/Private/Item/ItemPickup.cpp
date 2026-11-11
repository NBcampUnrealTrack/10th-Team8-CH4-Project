#include "Item/ItemPickup.h"
#include "Item/ItemDefinition.h"
#include "Item/ItemLog.h"
#include "GameFramework/Character.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/AssetManager.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "../FrameWork/QTGameState.h"

AItemPickup::AItemPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	/** 서버에서 획득 후 제거한 결과가 클라이언트에도 전달되도록 함 **/
	SetReplicates(true);

	// 메시 컴포넌트를 만들고 루트로 지정 (액터의 위치/회전 기준이 됩니다.)
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	// 플레이어가 지나가도 막히지 않고 겹치기만 하도록 설정
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Mesh->SetGenerateOverlapEvents(true);

	Mesh->SetCastShadow(false);
}

void AItemPickup::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AItemPickup, ItemDefinition);
}

/** 서버 전용. 재등장 액터가 BeginPlay하기 전에 아이템 데이터를 지정함 **/
void AItemPickup::auth_set_item_definition(UItemDefinition* in_item_definition)
{
	if (!HasAuthority() || !IsValid(in_item_definition))
	{
		return;
	}

	ItemDefinition = in_item_definition;
}

/** 클라이언트에서 재등장 아이템의 데이터가 도착하면 외형을 갱신함 **/
void AItemPickup::on_rep_item_definition()
{
	if (!IsValid(ItemDefinition) || !HasActorBegunPlay())
	{
		return;
	}

	/** 재등장한 일반·미션 아이템의 데이터를 클라이언트가 나중에 받아도 표시함 **/
	if (ItemDefinition->GetCategory() != EItemCategory::Special)
	{
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		ApplyMesh();
	}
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

	Mesh->OnComponentBeginOverlap.AddDynamic(this, &AItemPickup::OnMeshBeginOverlap);

	if (!ItemDefinition)
	{
		UE_LOG(LogItem, Error, TEXT("[%s] ItemDefinition이 지정되지 않았습니다!"), *GetName());
		return;
	}

	// 어떤 아이템이 스폰됐는지 확인
	UE_LOG(LogItem, Log, TEXT("[%s] 스폰됨 -> %s"), *GetName(), *ItemDefinition->GetDebugString());

	/** 사직서는 GameState가 풀기 전까지 보이지 않고 자동 겹침 획득도 하지 않음 **/
	if (is_resignation_item())
	{
		/** 사직서 액터의 서버 이동이 클라이언트에도 전달되도록 함 **/
		if (HasAuthority())
		{
			SetReplicates(true);
			SetReplicateMovement(true);
		}

		SetActorHiddenInGame(true);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		/** 사직서 풀림·보유자 변경 이벤트를 연결함 **/
		try_bind_letter_release();
	}
	else
	{
		/** 일반·미션 아이템은 겹침 획득을 끄고 E키 Line Trace로만 찾음 **/
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}

	/** 게임 중 사용할 메시를 비동기로 로드함 **/
	ApplyMesh();
}

bool AItemPickup::is_resignation_item() const
{
	return ItemDefinition
		&& ItemDefinition->GetCategory() == EItemCategory::Special;
}

/** 서버 전용. 인벤토리 저장 성공 후 맵 아이템 획득을 마무리함 **/
bool AItemPickup::auth_finish_pickup(AActor* in_picker)
{
	if (!HasAuthority()
		|| bPickedUp
		|| !IsValid(in_picker)
		|| !IsValid(ItemDefinition)
		|| is_resignation_item())
	{
		return false;
	}

	bPickedUp = true;

	UE_LOG(
		LogItem,
		Log,
		TEXT("[획득] '%s'을(를) %s이(가) 획득했습니다."),
		*ItemDefinition->DisplayName.ToString(),
		*in_picker->GetName()
	);

	OnPickedUp(in_picker);

	if (!Destroy())
	{
		bPickedUp = false;
		return false;
	}

	return true;
}

void AItemPickup::try_bind_letter_release()
{
	if (!GetWorld())
	{
		return;
	}

	AQTGameState* qt_game_state = GetWorld()->GetGameState<AQTGameState>();

	/** GameState가 아직 없다면 연결될 때까지만 재시도함 **/
	if (!qt_game_state)
	{
		if (!GetWorldTimerManager().IsTimerActive(letter_release_bind_timer))
		{
			GetWorldTimerManager().SetTimer(
				letter_release_bind_timer,
				this,
				&AItemPickup::try_bind_letter_release,
				0.1f,
				true
			);
		}
		return;
	}

	GetWorldTimerManager().ClearTimer(letter_release_bind_timer);
	qt_game_state->on_letter_released.AddUniqueDynamic(
		this,
		&AItemPickup::on_letter_released
	);

	/** 줍기 성공 시에도 서버·클라가 외형을 갱신하도록 연결함 **/
	qt_game_state->on_letter_holder_changed.AddUniqueDynamic(
		this,
		&AItemPickup::on_letter_holder_changed
	);

	/** 이벤트 연결 전에 이미 풀렸을 수 있으므로 현재 값도 반영함 **/
	refresh_letter_visibility();
}

void AItemPickup::on_letter_released()
{
	refresh_letter_visibility();
}

/** 보유자 변경 시 기존 표시·충돌 설정을 다시 적용함 **/
void AItemPickup::on_letter_holder_changed(AQTPlayerState*, AQTPlayerState*)
{
	refresh_letter_visibility();
}

void AItemPickup::refresh_letter_visibility()
{
	if (!is_resignation_item() || !GetWorld())
	{
		return;
	}

	AQTGameState* qt_game_state = GetWorld()->GetGameState<AQTGameState>();
	if (!qt_game_state)
	{
		return;
	}

	/** 사직서가 풀렸어도 보유자가 있으면 맵에서는 숨김 **/
	const bool letter_released = qt_game_state->is_letter_released();
	const bool letter_visible =
		letter_released && qt_game_state->get_letter_holder() == nullptr;
	SetActorHiddenInGame(!letter_visible);

	/** 플레이어와 겹쳐 자동 획득하지 않고, 풀린 뒤 카메라 Line Trace로만 찾음 **/
	Mesh->SetGenerateOverlapEvents(false);

	if (!letter_visible)
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}

	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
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

void AItemPickup::OnMeshBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	/** 사직서는 E 키와 서버 줍기 판정을 사용하므로 겹침으로 획득하지 않음 **/
	if (is_resignation_item())
	{
		return;
	}

	if (bPickedUp)
	{
		return;
	}

	const ACharacter* Character = Cast<ACharacter>(OtherActor);

	if (!Character || !Character->IsPlayerControlled())
	{
		return;
	}

	bPickedUp = true;

	const FString ItemName = ItemDefinition ? ItemDefinition->DisplayName.ToString() : TEXT("(데이터 없음)");
	UE_LOG(LogItem, Log, TEXT("[획득] '%s'을(를) %s이(가) 획득했습니다."), *ItemName, *Character->GetName());

	OnPickedUp(OtherActor);

	Destroy();
}
