// QuitMenuWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "InputCoreTypes.h"                // FKey (메뉴를 닫는 두 번째 키)
#include "Styling/SlateTypes.h"            // FButtonStyle
#include "QuitMenuWidget.generated.h"

class UButton;
class UTextBlock;
class UWidget;
class UQuitSettingsWidget;

// 메뉴가 HUD에 알리는 이벤트 (메뉴를 닫아 달라 · 방을 나가겠다). 메뉴 · HUD가 같은 모양으로 쓴다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuitMenuRequest);

/** 메뉴 오른쪽에 띄우는 것 */
UENUM(BlueprintType)
enum class EQuitMenuPanel : uint8
{
	/** 아무것도 안 띄움 (메뉴만) */
	None			UMETA(DisplayName = "없음"),

	/** 설정 창 */
	Settings		UMETA(DisplayName = "설정"),

	/** "방을 나갈까요?" 확인 카드 */
	LeaveConfirm	UMETA(DisplayName = "방 나가기 확인"),

	/** "게임을 끌까요?" 확인 카드 */
	QuitConfirm		UMETA(DisplayName = "게임 종료 확인"),
};

/**
 * Esc 메뉴 (WBP_HUD_Menu의 부모, 담당: UI 파트)
 * - 게임 중에 Esc를 누르면 뜬다. 키는 HUD 매니저가 받는다. (PIE에서는 Esc가 플레이를 멈춰서 End로 연다)
 * - 멀티 게임이라 게임은 멈추지 않는다. 떠 있는 동안 키보드 · 마우스는 메뉴만 받아서 내 캐릭터만 서 있다. (그동안 몸통 박치기를 맞을 수 있음)
 * - 왼쪽 메뉴: 계속하기 · 설정 · 방 나가기 · 게임 종료. 맨 아래 "지금 방" 칸 (방 이름 · 인원 · 남은 근무 시간)
 * - 오른쪽: 설정을 누르면 설정 창(UQuitSettingsWidget), 방 나가기 · 게임 종료를 누르면 확인 카드가 뜬다.
 *   지금 띄운 것의 메뉴 버튼은 고른 모양(SelectedItemStyle)이 되고, 같은 버튼을 다시 누르면 닫힌다.
 * - Esc: 오른쪽에 뭐가 떠 있으면 그것만 닫고(한 단계씩 뒤로), 없으면 메뉴를 닫아 달라고 알린다(OnCloseRequested). 계속하기도 같다.
 *   메뉴는 HUD가 닫는다. (닫을 때 입력 모드를 밑에 떠 있는 창에 맞게 돌려놔야 해서)
 * - 방 나가기 확인 → OnLeaveRequested. 메인 메뉴로 가는 건 HUD 매니저가 한다. 방장이면 확인 카드에 "방이 닫혀요" 경고가 붙는다.
 * - 게임 종료 확인 → 게임을 끈다.
 * - 화면 전체를 덮고 클릭을 받는다. 어디를 눌러도 클릭이 게임으로 새지 않고, 키보드 포커스가 메뉴에 남는다. (Esc가 계속 먹게)
 */
UCLASS(Abstract)
class QUIT_API UQuitMenuWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 계속하기 · Esc로 메뉴를 닫으려 할 때 방송된다. HUD가 바인딩해서 메뉴를 닫고 입력 모드를 돌려놓는다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitMenuRequest OnCloseRequested;

	/** 방 나가기 확인 카드에서 "나가기"를 누르면 방송된다. 메인 메뉴로 가는 건 받는 쪽(HUD 매니저)이 한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitMenuRequest OnLeaveRequested;

	/** 메뉴를 연다. 오른쪽은 비운 채로 */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void OpenMenu();

	/** 메뉴를 닫는다. 설정 창이 열려 있었으면 볼륨은 저장하고, 적용 안 한 화면 설정은 버린다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void CloseMenu();

	/** 메뉴가 열려 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsOpen() const { return bOpen; }

	/** "지금 방" 칸을 채운다. RoomName이 비어 있으면(테스트 맵처럼 방이 없을 때) 칸을 숨긴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetRoom(const FText& RoomName, int32 PlayerCount, int32 MaxPlayers);

	/** "남은 근무 시간 04:12". 초가 바뀔 때만 글자를 바꾼다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetRemainingTime(float RemainingSeconds);

	/** 메뉴가 열려 있을 때 Esc처럼 "뒤로"로 쓸 두 번째 키. HUD 매니저가 메뉴를 여는 두 번째 키(PIE 테스트용 End)를 넣는다. */
	void SetAltKey(const FKey& Key) { AltKey = Key; }

	/** 클릭을 받도록 Visible로 켠다. (화면 전체를 덮어서 클릭이 게임으로 새지 않게) */
	virtual void ShowWidget() override;

protected:
	/** 게임에서만 한 번 불린다. 버튼을 연결하고, 메뉴 버튼의 지금 모양을 "안 고른 모양"으로 기억한다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너에서는 Preview Panel을 띄운 모습을, 게임에서는 닫힌 상태를 칠한다. */
	virtual void NativePreConstruct() override;

	/** Esc(또는 두 번째 키): 오른쪽에 뜬 것을 닫거나 메뉴를 닫아 달라고 알린다. */
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** 메뉴 바탕 · 어두운 배경 어디를 눌러도 여기서 끝낸다. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// ---------- 왼쪽 메뉴 ----------

	/** 왼쪽 서류철 전체. 메뉴가 열릴 때 왼쪽에서 밀려 들어온다. 없으면 화면 전체만 밝아진다. (WBP 안 이름: MenuPanel) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MenuPanel;

	/** 계속하기 (WBP 안 이름: ContinueButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ContinueButton;

	/** 설정 (WBP 안 이름: SettingsButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SettingsButton;

	/** 방 나가기 (WBP 안 이름: LeaveButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> LeaveButton;

	/** 게임 종료 (WBP 안 이름: QuitGameButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> QuitGameButton;

	/** "지금 방" 칸 전체. 방이 없으면 숨긴다. 없어도 된다. (WBP 안 이름: RoomBox) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RoomBox;

	/** 방 이름 "TIL장인의 방" (WBP 안 이름: RoomNameText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RoomNameText;

	/** "4 / 4 · 남은 근무 시간 04:12" (WBP 안 이름: RoomInfoText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RoomInfoText;

	// ---------- 오른쪽 ----------

	/** 설정 창 WBP_HUD_Settings (WBP 안 이름: SettingsWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitSettingsWidget> SettingsWidget;

	/** 확인 카드 전체. 방 나가기 · 게임 종료가 글자만 바꿔서 같이 쓴다. (WBP 안 이름: ConfirmCard) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ConfirmCard;

	/** 확인 카드 제목 "방을 나갈까요?" (WBP 안 이름: ConfirmTitleText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ConfirmTitleText;

	/** 확인 카드 설명 (WBP 안 이름: ConfirmBodyText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ConfirmBodyText;

	/** 방장 경고 띠 "방장이 나가면 방이 닫혀서…". 방장이 방 나가기를 누를 때만 보인다. 없어도 된다. (WBP 안 이름: ConfirmWarning) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ConfirmWarning;

	/** 확인 카드 취소 (WBP 안 이름: ConfirmCancelButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ConfirmCancelButton;

	/** 확인 카드 빨간 버튼 (WBP 안 이름: ConfirmOkButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ConfirmOkButton;

	/** 빨간 버튼 글자 "나가기" / "종료" (WBP 안 이름: ConfirmOkText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ConfirmOkText;

	// ---------- 글자 ----------

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Text")
	FText LeaveConfirmTitle = FText::FromString(TEXT("방을 나갈까요?"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Text")
	FText LeaveConfirmBody = FText::FromString(TEXT("나가면 지금까지 모은 분노 게이지와 아이템은 사라져요."));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Text")
	FText LeaveConfirmButtonText = FText::FromString(TEXT("나가기"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Text")
	FText QuitConfirmTitle = FText::FromString(TEXT("게임을 끌까요?"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Text")
	FText QuitConfirmBody = FText::FromString(TEXT("방에서 나가고 게임이 꺼져요."));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Text")
	FText QuitConfirmButtonText = FText::FromString(TEXT("종료"));

	/** "지금 방" 아래 줄. {0} = 지금 인원, {1} = 최대 인원, {2} = 남은 근무 시간 "04:12" */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Text")
	FText RoomInfoFormat = FText::FromString(TEXT("{0} / {1} · 남은 근무 시간 {2}"));

	// ---------- 모양 ----------

	/** true면 오른쪽에 띄운 것의 메뉴 버튼을 SelectedItemStyle로 바꾼다. (꾸미기 스크립트가 켠다. 꺼져 있으면 WBP 버튼 모양 그대로) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Style")
	bool bSwapSelectedStyle = false;

	/** 고른 메뉴 버튼 모양 (파란 테두리). 안 고른 버튼은 WBP에 꾸며 둔 모양 그대로 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Style", meta = (EditCondition = "bSwapSelectedStyle"))
	FButtonStyle SelectedItemStyle;

	// ---------- 소리 (비워 두면 소리 없음) ----------

	/** 메뉴 · 오른쪽 신청서(설정 창 · 확인 카드)가 열릴 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> OpenSound;

	/** 메뉴 · 오른쪽 신청서가 닫힐 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> CloseSound;

	// ---------- 디자이너 미리보기 (게임에는 영향 없음) ----------

	/** 디자이너에서 메뉴를 보이게 한다. WBP_HUD에 놓은 메뉴는 끄고(다른 칸을 가리지 않게), WBP_HUD_Menu에서 볼 때만 켠다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	bool bPreviewOpen = true;

	/** 디자이너에서 오른쪽에 띄워 볼 것 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	EQuitMenuPanel PreviewPanel = EQuitMenuPanel::Settings;

	/** 디자이너에서 방장으로 보기 (방 나가기 확인 카드에 경고 띠) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	bool bPreviewHost = true;

private:
	UFUNCTION()
	void HandleContinueClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleLeaveClicked();

	UFUNCTION()
	void HandleQuitGameClicked();

	UFUNCTION()
	void HandleConfirmCancelClicked();

	UFUNCTION()
	void HandleConfirmOkClicked();

	/** 오른쪽에 Panel을 띄운다. (None = 비움) 메뉴 버튼의 고른 모양도 맞춘다. */
	void ShowPanel(EQuitMenuPanel Panel);

	/** 같은 버튼을 다시 누르면 닫고, 아니면 띄운다. */
	void TogglePanel(EQuitMenuPanel Panel);

	/** 메뉴 버튼 하나를 고른 모양 / 안 고른 모양으로 */
	void SetItemSelected(UButton* Button, const FButtonStyle& NormalStyle, bool bSelected);

	/** "4 / 4 · 남은 근무 시간 04:12"를 다시 쓴다. */
	void RefreshRoomInfo();

	/** 내가 방장(리슨 서버)이면 true */
	bool IsHost() const;

	bool bOpen = false;
	EQuitMenuPanel CurrentPanel = EQuitMenuPanel::None;

	/** 메뉴 버튼의 안 고른 모양 (WBP에 꾸며 둔 모양) */
	FButtonStyle SettingsNormalStyle;
	FButtonStyle LeaveNormalStyle;
	FButtonStyle QuitGameNormalStyle;

	/** "지금 방" 칸에 쓸 값 */
	bool bHasRoom = false;
	int32 RoomPlayerCount = 0;
	int32 RoomMaxPlayers = 4;

	/** 마지막으로 쓴 남은 시간(초). 같으면 글자를 다시 쓰지 않는다. */
	int32 ShownSeconds = INDEX_NONE;

	/** Esc처럼 "뒤로"로 쓸 두 번째 키 (비어 있으면 Esc만) */
	FKey AltKey;
};
