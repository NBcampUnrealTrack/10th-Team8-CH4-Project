// QuitSettingsWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitSettingsSubsystem.h"      // EQuitSoundChannel
#include "Styling/SlateTypes.h"            // FButtonStyle
#include "QuitSettingsWidget.generated.h"

class UButton;
class UProgressBar;
class USlider;
class UTextBlock;
class UWidget;

/** 화면 모드 (설정 창의 세 칸) */
UENUM(BlueprintType)
enum class EQuitWindowMode : uint8
{
	/** 창 모드: 고른 해상도 크기의 창 */
	Windowed	UMETA(DisplayName = "창 모드"),

	/** 전체 화면: 모니터를 고른 해상도로 바꾼다. */
	Fullscreen	UMETA(DisplayName = "전체 화면"),

	/** 테두리 없는 창: 모니터 해상도 그대로 화면을 덮는 창 */
	Borderless	UMETA(DisplayName = "테두리 없는 창"),
};

/**
 * 설정 창 (WBP_HUD_Settings의 부모, 담당: UI 파트)
 * - Esc 메뉴(WBP_HUD_Menu) 안에 들어간다. 메뉴의 "설정"을 누르면 메뉴 오른쪽에 뜬다.
 * - 사운드: 전체 볼륨 · 배경음 · 효과음 슬라이더(0 ~ 100). 움직이는 즉시 소리가 바뀌고(UQuitSettingsSubsystem), 손을 떼거나 창을 닫으면 저장된다.
 *   슬라이더 밑에 ProgressBar(…Fill)를 깔아 두면 값만큼 파랗게 찬다.
 * - 화면: 화면 모드(창 모드 · 전체 화면 · 테두리 없는 창)와 해상도(‹ ›로 넘김). 적용을 눌러야 바뀐다. (UGameUserSettings)
 *   테두리 없는 창은 모니터 해상도를 그대로 써서 해상도 칸이 흐려진다.
 *   해상도 목록 = ResolutionOptions에서 모니터보다 큰 것을 뺀 것. 지금 해상도가 목록에 없으면 넣는다. (큰 것부터)
 * - 아래 버튼: 기본값으로(볼륨은 바로, 화면은 적용을 눌러야) · 되돌리기(창을 연 뒤 바꾼 것을 전부 원래대로) · 적용(화면 설정을 적용하고 저장)
 *   바꾼 게 없으면 적용 · 되돌리기는 눌리지 않는다.
 * - 적용하지 않은 화면 설정은 창을 닫으면 버린다. (다음에 열면 지금 적용된 값으로 다시 채움)
 * - PIE(에디터 안 플레이)에서는 화면 모드 · 해상도가 잘 안 바뀐다. 화면 설정은 Standalone Game이나 패키지로 확인한다.
 */
UCLASS(Abstract)
class QUIT_API UQuitSettingsWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 창을 연다. 지금 볼륨 · 화면 설정으로 칸을 채운다. (Esc 메뉴가 부른다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void OpenSettings();

	/** 창을 닫는다. 볼륨은 저장하고, 적용하지 않은 화면 설정은 버린다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void CloseSettings();

	/** 창이 열려 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsOpen() const { return bOpen; }

protected:
	/** 게임에서만 한 번 불린다. 슬라이더 · 버튼을 연결하고, 화면 모드 칸의 지금 모양을 "안 고른 모양"으로 기억한다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너에서는 Preview 값으로 칸을 채운다. */
	virtual void NativePreConstruct() override;

	// ---------- 사운드 ----------

	/** 전체 볼륨 슬라이더 0 ~ 1 (WBP 안 이름: MasterSlider) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> MasterSlider;

	/** 배경음 슬라이더 (WBP 안 이름: MusicSlider) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> MusicSlider;

	/** 효과음 슬라이더 (WBP 안 이름: EffectsSlider) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> EffectsSlider;

	/** 슬라이더 밑에 깐 채움 막대. 슬라이더 값만큼 찬다. 없어도 된다. (WBP 안 이름: MasterFill · MusicFill · EffectsFill) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> MasterFill;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> MusicFill;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> EffectsFill;

	/** 슬라이더 오른쪽 숫자 "80". 없어도 된다. (WBP 안 이름: MasterValueText · MusicValueText · EffectsValueText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MasterValueText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MusicValueText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EffectsValueText;

	// ---------- 화면 ----------

	/** 화면 모드 칸 세 개 (WBP 안 이름: WindowedButton · FullscreenButton · BorderlessButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> WindowedButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> FullscreenButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BorderlessButton;

	/** 화면 모드 칸 글자. 고른 칸은 글자색이 바뀐다. 없어도 된다. (WBP 안 이름: WindowedText · FullscreenText · BorderlessText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WindowedText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FullscreenText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BorderlessText;

	/** 해상도 칸 양옆의 ‹ › 버튼 (WBP 안 이름: ResolutionPrevButton · ResolutionNextButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ResolutionPrevButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ResolutionNextButton;

	/** 해상도 글자 "1920 × 1080 (16:9)" (WBP 안 이름: ResolutionText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ResolutionText;

	/** 해상도 칸 전체. 테두리 없는 창일 때 흐려진다. 없어도 된다. (WBP 안 이름: ResolutionBox) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ResolutionBox;

	/** 해상도 아래 안내 한 줄. 화면 모드마다 바뀐다. 없어도 된다. (WBP 안 이름: ScreenNoteText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ScreenNoteText;

	// ---------- 아래 버튼 ----------

	/** 기본값으로 · 되돌리기 · 적용 (WBP 안 이름: DefaultsButton · RevertButton · ApplyButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> DefaultsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RevertButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ApplyButton;

	// ---------- 화면 설정값 ----------

	/** 해상도 목록. 모니터보다 큰 것은 빠지고, 큰 것부터 보여 준다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Screen")
	TArray<FIntPoint> ResolutionOptions = { FIntPoint(1920, 1080), FIntPoint(1600, 900), FIntPoint(1280, 720) };

	/** "기본값으로"를 눌렀을 때 화면 모드. 엔진이 처음 켤 때 쓰는 모드(테두리 없는 창)와 맞췄다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Screen")
	EQuitWindowMode DefaultWindowMode = EQuitWindowMode::Borderless;

	/** "기본값으로"를 눌렀을 때 해상도 (창 모드 · 전체 화면에서 쓰임). 목록에 없으면 목록의 제일 큰 것 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Screen")
	FIntPoint DefaultResolution = FIntPoint(1920, 1080);

	/** 해상도 아래 안내 (화면 모드마다) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Screen")
	FText WindowedNote = FText::FromString(TEXT("창 모드에서는 이 크기의 창으로 열려요"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Screen")
	FText FullscreenNote = FText::FromString(TEXT("전체 화면에서는 모니터가 이 해상도로 바뀌어요"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Screen")
	FText BorderlessNote = FText::FromString(TEXT("테두리 없는 창은 모니터 해상도를 그대로 써요"));

	// ---------- 모양 ----------

	/** true면 고른 화면 모드 칸을 아래 모양으로 바꾼다. (꾸미기 스크립트가 켠다. 꺼져 있으면 WBP 버튼 모양 그대로) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Style")
	bool bSwapSegmentStyle = false;

	/** 고른 화면 모드 칸 모양 (흰 바탕). 안 고른 칸은 WBP에 꾸며 둔 모양 그대로 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Style", meta = (EditCondition = "bSwapSegmentStyle"))
	FButtonStyle SegmentSelectedStyle;

	/** 고른 칸 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Style")
	FLinearColor SegmentSelectedTextColor = FLinearColor(FColor(0x16, 0x18, 0x1C));

	/** 안 고른 칸 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Style")
	FLinearColor SegmentIdleTextColor = FLinearColor(FColor(0xD5, 0xDA, 0xE1));

	/** 테두리 없는 창일 때 해상도 칸 투명도 (흐리게) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Style", meta = (ClampMin = "0", ClampMax = "1"))
	float DisabledResolutionOpacity = 0.45f;

	// ---------- 디자이너 미리보기 (게임에는 영향 없음) ----------

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview", meta = (ClampMin = "0", ClampMax = "1"))
	float PreviewMasterVolume = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview", meta = (ClampMin = "0", ClampMax = "1"))
	float PreviewMusicVolume = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview", meta = (ClampMin = "0", ClampMax = "1"))
	float PreviewEffectsVolume = 0.9f;

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	EQuitWindowMode PreviewWindowMode = EQuitWindowMode::Fullscreen;

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	FIntPoint PreviewResolution = FIntPoint(1920, 1080);

private:
	/** 슬라이더를 움직일 때: 그 볼륨을 바로 바꾼다. */
	UFUNCTION()
	void HandleMasterChanged(float Value);

	UFUNCTION()
	void HandleMusicChanged(float Value);

	UFUNCTION()
	void HandleEffectsChanged(float Value);

	/** 슬라이더에서 손을 뗐을 때: 볼륨을 저장한다. */
	UFUNCTION()
	void HandleSliderReleased();

	UFUNCTION()
	void HandleWindowedClicked();

	UFUNCTION()
	void HandleFullscreenClicked();

	UFUNCTION()
	void HandleBorderlessClicked();

	UFUNCTION()
	void HandleResolutionPrevClicked();

	UFUNCTION()
	void HandleResolutionNextClicked();

	UFUNCTION()
	void HandleDefaultsClicked();

	UFUNCTION()
	void HandleRevertClicked();

	UFUNCTION()
	void HandleApplyClicked();

	/** 볼륨 하나를 바꾸고 숫자 · 채움 막대를 맞춘다. */
	void ChangeVolume(EQuitSoundChannel Channel, float Value);

	/** 볼륨 한 줄(슬라이더 · 채움 막대 · 숫자)을 Value로 보여 준다. bMoveSlider: 슬라이더도 옮길지 (끄는 중인 슬라이더는 안 건드림) */
	void ShowVolumeRow(EQuitSoundChannel Channel, float Value, bool bMoveSlider);

	/** 세 줄을 지금 볼륨으로 보여 준다. */
	void ShowCurrentVolumes();

	/** 고를 화면 모드를 바꾼다. (적용 전) */
	void SetPendingWindowMode(EQuitWindowMode Mode);

	/** 해상도를 목록에서 한 칸 넘긴다. -1 = 큰 쪽, +1 = 작은 쪽. 끝에서 넘기면 반대쪽 처음으로 */
	void StepResolution(int32 Direction);

	/** 고를 화면 모드 · 해상도를 지금 적용된 값으로 되돌리고 해상도 목록을 다시 만든다. */
	void LoadCurrentScreen();

	/** 해상도 목록을 만든다. (모니터보다 큰 것은 빼고, 지금 고른 해상도는 넣고, 큰 것부터) */
	void BuildResolutionList();

	/** 화면 모드 칸 · 해상도 글자 · 안내 · 흐림을 지금 고른 값에 맞춘다. */
	void RefreshScreen();

	/** 화면 모드 칸 하나를 고른 모양 / 안 고른 모양으로 */
	void SetSegment(UButton* Button, const FButtonStyle& IdleStyle, UTextBlock* Label, bool bSelected);

	/** 적용 · 되돌리기를 바꾼 게 있을 때만 눌리게 한다. */
	void RefreshFooter();

	/** 고른 화면 설정이 지금 적용된 것과 다르면 true */
	bool HasScreenChanges() const;

	/** 창을 연 뒤 볼륨을 바꿨으면 true */
	bool HasVolumeChanges() const;

	/** 볼륨을 들고 있는 서브시스템. 디자이너에서는 nullptr */
	UQuitSettingsSubsystem* GetSettingsSubsystem() const;

	/** "1920 × 1080 (16:9)" */
	static FText MakeResolutionText(const FIntPoint& Resolution);

	bool bOpen = false;

	/** 코드로 슬라이더 값을 바꾸는 중이면 true. 그동안 들어오는 값 바뀜 알림은 무시한다. */
	bool bSettingSliders = false;

	/** 적용 전에 고른 화면 모드 · 해상도 */
	EQuitWindowMode PendingWindowMode = EQuitWindowMode::Borderless;
	FIntPoint PendingResolution = FIntPoint(1920, 1080);

	/** ‹ ›로 넘기는 해상도 목록 (창을 열 때 만든다) */
	TArray<FIntPoint> ResolutionList;

	/** 창을 열 때(또는 마지막으로 적용할 때)의 볼륨. 되돌리기가 이 값으로 돌린다. */
	float OpenedMasterVolume = 1.f;
	float OpenedMusicVolume = 0.7f;
	float OpenedEffectsVolume = 1.f;

	/** 화면 모드 칸의 안 고른 모양 (WBP에 꾸며 둔 모양) */
	FButtonStyle WindowedIdleStyle;
	FButtonStyle FullscreenIdleStyle;
	FButtonStyle BorderlessIdleStyle;
};
