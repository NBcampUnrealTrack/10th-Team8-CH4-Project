// QuitBannerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitBannerWidget.generated.h"

class UTextBlock;
class UWidget;

/**
 * 화면 가운데 위쪽에 잠깐 떴다가 사라지는 큰 알림 (WBP_HUD_Banner의 부모, 담당: UI 파트)
 * - 예: 사직서를 주웠을 때 "사직서 획득!" + "분노 게이지 100 · 정문으로 달려요!"
 * - ShowBanner를 한 번 부르면 큰 상태에서 줄어들며 나타나고(PopInTime), 잠깐 머문 뒤(HoldTime), 흐려지며 사라진다(FadeOutTime).
 * - 움직임은 UMG 애니메이션 대신 NativeTick에서 Render Scale · Render Opacity를 바꿔서 만든다.
 *   (시간 · 크기 값을 Details에서 숫자로 바로 고칠 수 있게)
 */
UCLASS(Abstract)
class QUIT_API UQuitBannerWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 배너를 띄운다. 이미 떠 있으면 처음부터 다시 띄운다. Subtitle이 비어 있으면 아래 줄은 숨긴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowBanner(const FText& Title, const FText& Subtitle);

	/** 배너를 바로 숨긴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideBanner();

protected:
	/** 디자이너와 게임 둘 다에서 불린다. 디자이너에서는 미리보기 글자를 보여 주고, 게임에서는 처음에 숨겨 둔다. */
	virtual void NativePreConstruct() override;

	/** 배너가 떠 있는 동안 크기 · 투명도를 바꾸고, 시간이 다 되면 숨긴다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 큰 제목 (WBP 안 이름: TitleText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** 아래 한 줄 (WBP 안 이름: SubtitleText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SubtitleText;

	/** 아래 한 줄의 둥근 배경. 아래 줄이 비면 같이 숨긴다. 없어도 된다. (WBP 안 이름: SubtitleBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SubtitleBadge;

	/** 나타나는 데 걸리는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.01"))
	float PopInTime = 0.2f;

	/** 다 나타난 뒤 머무는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float HoldTime = 2.f;

	/** 사라지는 데 걸리는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.01"))
	float FadeOutTime = 0.4f;

	/** 나타나기 시작할 때 크기. 1보다 크면 큰 상태에서 줄어들며 나타난다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.1"))
	float PopScale = 1.3f;

	/** 배너가 뜰 때 소리. 비워 두면 소리 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> ShowSound;

	/** 디자이너 미리보기에서 배너를 보여 줄지. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewShown = true;

	/** 디자이너 미리보기 제목. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewTitle = FText::FromString(TEXT("사직서 획득!"));

	/** 디자이너 미리보기 아래 줄. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewSubtitle = FText::FromString(TEXT("분노 게이지 100 · 정문으로 달려요!"));

private:
	/** 제목 · 아래 줄 글자를 넣고, 아래 줄이 비면 숨긴다. */
	void SetTexts(const FText& Title, const FText& Subtitle);

	/** 지금까지 흐른 시간에 맞게 크기 · 투명도를 바꾼다. */
	void ApplyAnimation();

	/** 배너가 뜬 뒤 흐른 시간(초). 0보다 작으면 꺼져 있는 상태 */
	float Elapsed = -1.f;
};