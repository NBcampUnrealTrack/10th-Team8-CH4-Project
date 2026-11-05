#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/StreamableManager.h"
#include "ItemPickup.generated.h"

class UItemDefinition;
class UStaticMeshComponent;

/**
 * 월드에 배치되는 아이템 부모 액터입니다.
 * 블루프린트로 상속한 뒤 ItemDefinition에 데이터 에셋만 지정하면 아이템이 완성됩니다.
 * 기능은 구현하지 않고, 테스트용 로그 출력만 제공합니다.
 */
UCLASS(Blueprintable)
class QUIT_API AItemPickup : public AActor
{
	GENERATED_BODY()

public:
	AItemPickup();

	/** 이 액터가 가리키는 아이템 데이터 에셋을 반환합니다. */
	UFUNCTION(BlueprintPure, Category = "Item")
	UItemDefinition* GetItemDefinition() const { return ItemDefinition; }

	/**
	 * [테스트용] 아이템의 분류에 맞는 동작을 시뮬레이션하고 Output Log(LogItem)에 출력합니다.
	 * 소모성은 "사용", 미션용과 특수는 "상호작용" 로그가 찍힙니다.
	 * 레벨에 배치한 액터의 디테일 패널 버튼이나 블루프린트에서 호출할 수 있습니다.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Item|Debug")
	void DebugTrigger();

	/** [테스트용] 아이템 데이터 정보를 Output Log(LogItem)에 출력합니다. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Item|Debug")
	void DebugLogInfo();

protected:
	/** 에디터에서 데이터 에셋을 바꾸면 메시가 바로 갱신되도록 합니다. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** 게임 시작 시 메시를 비동기로 로드하고, 설정 오류가 있으면 로그로 알립니다. */
	virtual void BeginPlay() override;

	/** 아이템의 외형을 표시하는 스태틱 메시 컴포넌트입니다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 이 액터가 나타내는 아이템 데이터 에셋입니다. 반드시 지정해야 합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UItemDefinition> ItemDefinition;

private:
	/** WorldMesh를 비동기로 로드해서 Mesh에 적용합니다. */
	void ApplyMesh();

	/** 비동기 로드 핸들. 액터가 살아있는 동안 로드된 에셋을 유지합니다. */
	TSharedPtr<FStreamableHandle> MeshHandle;
};