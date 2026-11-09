// QuitInteractPromptWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitInteractPromptWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class UHorizontalBox;
class UWidget;
class UMaterialInstanceDynamic;

/**
 * 상호작용 안내 종류 (담당: UI 파트)
 * - 미션마다 누르는 방식이 다르고, 미션용 아이템이 없으면 "아이템 필요"로 잠가서 보여 준다.
 */
UENUM(BlueprintType)
enum class EQuitPromptKind : uint8
{
	/** 한 번 누르면 바로 완료 */
	Press	UMETA(DisplayName = "짧게 누르기"),

	/** 누르는 동안 게이지가 찬다. 키 둘레에 링 */
	Hold	UMETA(DisplayName = "꾹 누르기"),

	/** 빠르게 여러 번 누른다. 미션 이름 아래에 칸 */
	Mash	UMETA(DisplayName = "연타"),

	/** 미션용 아이템이 없어서 못 한다. 회색 키 + 자물쇠 + 필요한 아이템 */
	Locked	UMETA(DisplayName = "아이템 필요")
};

/**
 * 상호작용 안내 (WBP_HUD_Interact의 부모, 담당: UI 파트)
 * - 미션 오브젝트 가까이 가면 화면 아래쪽에 [E] 미션 이름 + 작은 글씨 한 줄을 띄운다.
 * - 꾹 누르기: 키 둘레 링이 찬다. (스킬 쿨타임 링과 같은 머티리얼 M_UI_CooldownRing)
 * - 연타: 미션 이름 아래 칸이 하나씩 채워진다. 칸은 게임에서 코드가 만든다.
 */
UCLASS(Abstract)
class QUIT_API UQuitInteractPromptWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 안내를 띄운다. LockedHint는 아이템 필요일 때만 쓴다. (예: "리모컨 필요 · 3층 부장실") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowPrompt(EQuitPromptKind Kind, const FText& MissionName, const FText& LockedHint);

	/** 꾹 누르기 진행을 바꾼다. (0 ~ 1. 0.62 → 링 62% + "62%") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetHoldProgress(float Progress);

	/** 연타 진행을 바꾼다. (예: 7, 12 → 12칸 중 7칸 채움) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetMashProgress(int32 Count, int32 MaxCount);

	/** 안내를 숨긴다. (오브젝트에서 멀어졌을 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HidePrompt();

protected:
	/** 게임에서만 불린다. 링 머티리얼 사본(MID)을 여기서 만든다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너에서는 Preview Kind 예시를 보여 주고, 게임에서는 숨긴 채로 시작한다. */
	virtual void NativePreConstruct() override;

	/** 키 모양 상자. 아이템 필요면 회색으로 바꾼다. (WBP 안 이름: KeyCap) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> KeyCap;

	/** 키 글자 "E" (WBP 안 이름: KeyText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> KeyText;

	/** 미션 이름 (WBP 안 이름: MissionText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MissionText;

	/** 아래 작은 글씨 (WBP 안 이름: SubText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SubText;

	/** 꾹 누르기 링. 브러시는 M_UI_CooldownRing (WBP 안 이름: RingImage) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> RingImage;

	/** 링 바탕 동그라미. 없어도 된다. (WBP 안 이름: RingTrack) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RingTrack;

	/** 연타 칸 자리. 연타일 때만 켠다. (WBP 안 이름: MashArea) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> MashArea;

	/** 연타 칸이 들어갈 가로 상자. 칸은 게임에서 코드가 만든다. (WBP 안 이름: MashBar) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> MashBar;

	/** 자물쇠 아이콘. 없어도 된다. (WBP 안 이름: LockIcon) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> LockIcon;

	/** 키 글자 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText KeyLabel = FText::FromString(TEXT("E"));

	/** 링 두께 (링 반지름 대비. 0.18이면 64px 링에서 약 6px) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.02", ClampMax = "0.5"))
	float RingThickness = 0.18f;

	/** 연타 칸 수를 따로 안 받았을 때 쓰는 칸 수 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "1", ClampMax = "40"))
	int32 DefaultMashCount = 12;

	/** 연타 칸 높이 (px) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float MashHeight = 8.f;

	/** 연타 칸 사이 간격 (px) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float MashGap = 3.f;

	/** 키 색 (#F2F4F7) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor KeyColor = FLinearColor(FColor(242, 244, 247));

	/** 키 글자색 (#16181C) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor KeyTextColor = FLinearColor(FColor(22, 24, 28));

	/** 아이템 필요일 때 키 색 (#4A505A) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor LockedKeyColor = FLinearColor(FColor(74, 80, 90));

	/** 아이템 필요일 때 키 글자색 (#8C939E) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor LockedKeyTextColor = FLinearColor(FColor(140, 147, 158));

	/** 미션 이름 색 (#F5F6F8) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NameColor = FLinearColor(FColor(245, 246, 248));

	/** 아이템 필요일 때 미션 이름 색 (#C3CAD3) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor LockedNameColor = FLinearColor(FColor(195, 202, 211));

	/** 작은 글씨 기본 색 (#C3CAD3) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HintColor = FLinearColor(FColor(195, 202, 211));

	/** 꾹 누르기 작은 글씨 색 (#5BE39A, 링과 같은 초록) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HoldColor = FLinearColor(FColor(91, 227, 154));

	/** 아이템 필요 작은 글씨 색 (#FFB27A) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor LockedHintColor = FLinearColor(FColor(255, 178, 122));

	/** 연타 채운 칸 색 (#FFB020) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor MashOnColor = FLinearColor(FColor(255, 176, 32));

	/** 연타 빈 칸 색 (흰색 16%) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor MashOffColor = FLinearColor(1.f, 1.f, 1.f, 0.16f);

	/** 에디터 미리보기: 어떤 종류를 볼지. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	EQuitPromptKind PreviewKind = EQuitPromptKind::Hold;

private:
	/** 아래 작은 글씨와 색을 바꾼다. */
	void SetSubText(const FText& Text, const FLinearColor& Color);

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);

	/** 링 머티리얼 사본. 게임에서만 만든다 */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;
};