#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/StreamableManager.h"
#include "ItemPickup.generated.h"

class UItemDefinition;
class UStaticMeshComponent;

/**  아이템 부모 액터 */
UCLASS(Blueprintable)
class QUIT_API AItemPickup : public AActor
{
	GENERATED_BODY()

public:
	AItemPickup();

	/** 이 액터가 가리키는 아이템 데이터 에셋을 반환 */
	UFUNCTION(BlueprintPure, Category = "Item")
	UItemDefinition* GetItemDefinition() const { return ItemDefinition; }

	/**
	 * [테스트용] 아이템의 분류에 맞는 동작을 시뮬레이션하고 Output Log(LogItem)에 출력
	 * 소모성은 "사용", 미션용과 특수는 "상호작용" 로그가 찍힌다.
	 * 레벨에 배치한 액터의 디테일 패널 버튼이나 블루프린트에서 호출할 수 있다.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Item|Debug")
	void DebugTrigger();

	/** [테스트용] 아이템 데이터 정보를 Output Log(LogItem)에 출력 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Item|Debug")
	void DebugLogInfo();

protected:
	/** 에디터에서 데이터 에셋을 바꾸면 메시가 바로 갱신되도록 함 */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** 게임 시작 시 메시를 비동기로 로드하고, 설정 오류가 있으면 로그로 알린다.*/
	virtual void BeginPlay() override;

	/** 플레이어 캐릭터와 겹쳤을 때 호출, 아이템을 획득 처리하고 월드에서 제거 */
	UFUNCTION()
	void OnMeshBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/**
	 * 아이템이 획득됐을 때 호출되는 이벤트 (아이템이 사라지기 직전)
	 * 블루프린트에서 구현하면 획득 사운드, 이펙트, UI 활성화 등을 연결할 수 있다.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Item")
	void OnPickedUp(AActor* Picker);

	/** 아이템의 외형을 표시하는 스태틱 메시 컴포넌트 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 이 액터가 나타내는 아이템 데이터 에셋 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UItemDefinition> ItemDefinition;

private:
	/** WorldMesh를 비동기로 로드해서 Mesh에 적용 */
	void ApplyMesh();

	/** 같은 프레임에 겹침 이벤트가 두 번 들어와도 획득이 한 번만 처리되도록 막는 플래그 */
	bool bPickedUp = false;

	/** 비동기 로드 핸들. 액터가 살아있는 동안 로드된 에셋을 유지 */
	TSharedPtr<FStreamableHandle> MeshHandle;
};