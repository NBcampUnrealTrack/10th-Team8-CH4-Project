// QuitSkillSlotWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitSkillSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;
class UMaterialInstanceDynamic;

/**
 * HUD의 스킬 칸 하나 (WBP_HUD_SkillSlot의 부모, 담당: UI 파트)
 * - 동그란 칸에 스킬 아이콘 · 키 · 쿨타임 링 · 남은 초를, 옆에 스킬 이름 · 상태 문장을 보여 준다.
 * - StartCooldown을 한 번만 부르면 링이 다시 차오르는 것과 남은 초 표시는 이 위젯이 알아서 한다.
 * - 몸통 박치기 · 구르기 칸이 같은 위젯을 쓰고, 이름 · 키 · 아이콘 · 쿨타임은 칸을 놓은 곳의 Details에서 정한다.
 * - 쿨타임 링은 머티리얼 M_UI_CooldownRing의 Percent 값(0 ~ 1)으로 그린다.
 *   Percent를 바꾸는 머티리얼 사본(MID)은 게임에서만 만든다. (디자이너에서는 머티리얼 기본값이 보인다)
 */
UCLASS(Abstract)
class QUIT_API UQuitSkillSlotWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 쿨타임을 시작한다. Duration이 0이면 Details의 CooldownSeconds를 쓴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void StartCooldown(float Duration = 0.f);

	/** 쿨타임을 바로 끝내고 "사용 가능" 상태로 만든다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ResetCooldown();

	/** 지금 쿨타임 중이면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsOnCooldown() const;

protected:
	/** 게임에서만 한 번 불린다. 링 머티리얼의 사본을 여기서 만든다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너와 게임 둘 다에서 불린다. 칸마다 정한 이름 · 키 · 아이콘을 넣는다. */
	virtual void NativePreConstruct() override;

	/** 쿨타임 중일 때만 남은 시간을 줄이고 화면을 갱신한다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 스킬 아이콘 (WBP 안 이름: IconImage) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage;

	/** 쿨타임 링. 브러시에 M_UI_CooldownRing을 넣는다. (WBP 안 이름: RingImage) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> RingImage;

	/** 링 가운데 남은 초 (WBP 안 이름: CooldownText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CooldownText;

	/** 키 표시 (예: "좌클릭"). 없어도 된다. (WBP 안 이름: KeyText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> KeyText;

	/** 스킬 이름. 없어도 된다. (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	/** 상태 문장: "사용 가능" / "0.6초 뒤 사용 가능". 없어도 된다. (WBP 안 이름: StatusText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	/** 쿨타임 안내: "쿨타임 1.5초". 없어도 된다. (WBP 안 이름: InfoText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InfoText;

	/** 스킬 이름 (예: "몸통 박치기") */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText SkillName;

	/** 키 표시 (예: "좌클릭", "Space") */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText KeyLabel;

	/** 스킬 아이콘 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TObjectPtr<UTexture2D> SkillIcon;

	/** 기본 쿨타임(초). StartCooldown에 0을 넘기면 이 값을 쓴다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.1"))
	float CooldownSeconds = 1.5f;

	/** 쿨타임 중 아이콘 투명도 (0 ~ 1) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CooldownIconOpacity = 0.32f;

	/** "사용 가능" 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor ReadyColor = FLinearColor(FColor(91, 227, 154));

	/** "0.6초 뒤 사용 가능" 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor CooldownColor = FLinearColor(FColor(255, 194, 77));

	/** 디자이너 미리보기에서 보여 줄 남은 초. 0이면 "사용 가능" 모습. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float PreviewRemaining = 0.6f;

private:
	/** 남은 시간에 맞게 링 · 남은 초 · 아이콘 · 상태 문장을 바꾼다. */
	void ApplyState();

	/** 링 머티리얼의 사본. 게임에서만 만들고 Percent 값을 바꾼다. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	/** 이번 쿨타임의 전체 길이(초) */
	float CooldownDuration = 1.5f;

	/** 남은 쿨타임(초). 0이면 사용 가능 */
	float RemainingTime = 0.f;
};