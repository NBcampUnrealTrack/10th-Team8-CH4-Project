#include "Item/QTConsumableEffect.h"

#include "AI/QUITBossCharacter.h"
#include "Character/QUITCharacter.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Item/ItemDefinition.h"

bool UQTConsumableEffect::apply(
	AQUITCharacter* in_character,
	const UConsumableItemDefinition* in_item
) const
{
	return false;
}

bool UQTCoffeeEffect::apply(
	AQUITCharacter* in_character,
	const UConsumableItemDefinition* in_item
) const
{
	if (!IsValid(in_character)
		|| !in_character->HasAuthority()
		|| !IsValid(in_item)
		|| in_item->Duration <= 0.0f)
	{
		return false;
	}

	/** 속도 배율은 커피 효과가, 지속 시간은 DA가 정함 **/
	in_character->ApplySpeedBuff(2.0f, in_item->Duration);
	return true;
}

bool UQTSnackEffect::apply(
	AQUITCharacter* in_character,
	const UConsumableItemDefinition* in_item
) const
{
	if (!IsValid(in_character)
		|| !in_character->HasAuthority()
		|| !IsValid(in_item))
	{
		return false;
	}

	APlayerController* player_controller =
		Cast<APlayerController>(in_character->GetController());

	if (!IsValid(player_controller))
	{
		return false;
	}

	/** 서버에서 플레이어의 시점으로 부장을 찾음 **/
	FVector view_location;
	FRotator view_rotation;
	player_controller->GetPlayerViewPoint(view_location, view_rotation);

	const FVector trace_end =
		view_location + view_rotation.Vector() * 300.0f;

	FCollisionQueryParams trace_params;
	trace_params.AddIgnoredActor(in_character);

	FHitResult hit;
	const bool hit_something = in_character->GetWorld()->LineTraceSingleByChannel(
		hit,
		view_location,
		trace_end,
		ECC_Visibility,
		trace_params
	);

	AQUITBossCharacter* boss = hit_something
		? Cast<AQUITBossCharacter>(hit.GetActor())
		: nullptr;

	if (IsValid(boss))
	{
		/** 부장이 스턴·면역 여부와 지속 시간을 직접 판단함 **/
		const bool stun_applied = boss->ApplySugarStun();

		UE_LOG(
			LogTemp,
			Log,
			TEXT("!! 간식 사용. 부장 적중 / 스턴 적용: %s"),
			stun_applied ? TEXT("성공") : TEXT("실패 또는 면역")
		);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("!! 간식 사용. 부장 빗나감"));
	}

	/** 부장에 맞았는지와 관계없이 간식은 소모함 **/
	return true;
}
