// QuitLobbyWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitLobbyCardWidget.h"   // FQuitLobbyPlayer를 쓰려고
#include "Styling/SlateTypes.h"        // FButtonStyle
#include "Fonts/SlateFontInfo.h"       // FSlateFontInfo
#include "QuitLobbyWidget.generated.h"

class UButton;
class UTextBlock;
class UPanelWidget;
class UQuitNameplateWidget;

/** 로비 화면의 버튼(준비 · 나가기)을 눌렀을 때 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuitLobbyButtonClicked);

/** 로비 화면에 넣을 값 */
USTRUCT(BlueprintType)
struct FQuitLobbyInfo
{
	GENERATED_BODY()

	/** 방 이름. 예: "TIL장인의 방". 비어 있으면 WBP에 적어 둔 글자 그대로 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText RoomName;

	/** 최대 인원. 인원 "3 / 4"의 4 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI", meta = (ClampMin = "1"))
	int32 MaxPlayers = 4;

	/** 참가자. 자리 번호(SeatNumber)를 보고 그 자리 카드에 넣는다. 사람이 없는 자리는 빈 자리 카드 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	TArray<FQuitLobbyPlayer> Players;
};

/**
 * 로비 화면 (WBP_Lobby의 부모, 담당: UI 파트)
 * - 경기 시작 전(대기 시간)에 WBP_HUD 안에서 화면 전체를 덮는다. 경기가 시작되면 HUD가 닫는다.
 * - 위: "QUIT!" + 방 이름 · 인원 "3 / 4" · 나가기 버튼
 * - 가운데: 빨랫줄에 걸린 사원증 카드 4장 (CardRow 안의 WBP_Lobby_Card, 왼쪽부터 1번 자리)
 * - 아래: 규칙 안내 · 로비 소식(들어옴 · 나감 · 준비를 한 줄씩) · 내 사원증(닉네임, 머리 위 명찰 미리보기, 준비 버튼)
 * - 준비 · 나가기 버튼은 OnReadyClicked · OnLeaveClicked로 알리기만 한다. 준비 상태를 서버에 보내는 건 받는 쪽(게임 쪽)이 한다.
 */
UCLASS(Abstract)
class QUIT_API UQuitLobbyWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 로비 내용을 바꾼다. (방 이름, 인원, 카드 4장, 내 사원증, 준비 버튼) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetLobby(const FQuitLobbyInfo& Info);

	/** 로비 소식 한 줄을 아래에 붙인다. 예: "깃충돌러 님이 들어왔어요 · 2 / 4". MaxNotices를 넘으면 오래된 줄부터 지운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddNotice(const FText& Message);

	/** 로비 소식을 모두 지운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearNotices();

	/** 로비 화면을 보인다. (HUD가 부른다) */
	void ShowLobby();

	/** 로비 화면을 숨긴다. (HUD가 부른다) */
	void HideLobby();

	/** 떠 있으면 true */
	bool IsShown() const;

	/** 테스트용 로비 값 (시안의 4명). 1번 자리 = 나 · 방장, 2 · 3번 자리는 준비 완료, 4번 자리는 대기 중
	 *  PlayerCount: 들어온 사람 수(1 ~ 4, 모자란 자리는 빈 자리), bMeReady: 내가 준비했는지 */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	static FQuitLobbyInfo MakePreviewLobby(int32 PlayerCount = 4, bool bMeReady = true);

	/** "준비" / "준비 취소" 버튼을 누르면 방송된다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitLobbyButtonClicked OnReadyClicked;

	/** "나가기" 버튼을 누르면 방송된다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitLobbyButtonClicked OnLeaveClicked;

protected:
	/** 게임에서만 한 번 불린다. 버튼을 연결하고, 숨긴 채로 시작한다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너: Preview Open이 켜져 있으면 시안의 4명으로 채운다. */
	virtual void NativePreConstruct() override;

	/** 방 이름 (WBP 안 이름: RoomNameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RoomNameText;

	/** 인원 "3 / 4" (WBP 안 이름: PlayerCountText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PlayerCountText;

	/** 나가기 버튼 (WBP 안 이름: LeaveButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> LeaveButton;

	/** 사원증 카드 4장이 든 줄 (Horizontal Box). 안에 WBP_Lobby_Card를 1번 자리부터 순서대로 바로 넣는다. (WBP 안 이름: CardRow) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> CardRow;

	/** 로비 소식 줄이 쌓이는 곳 (Vertical Box) (WBP 안 이름: NoticeBox) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> NoticeBox;

	/** 내 닉네임 (WBP 안 이름: MyNameText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MyNameText;

	/** 머리 위 명찰 미리보기. WBP_Nameplate를 그대로 넣는다. (WBP 안 이름: NameplatePreview) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UQuitNameplateWidget> NameplatePreview;

	/** 준비 버튼 (WBP 안 이름: ReadyButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ReadyButton;

	/** 준비 버튼 글자 (WBP 안 이름: ReadyButtonText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ReadyButtonText;

	/** 준비 버튼 아래 안내 "모두 준비하면 바로 시작해요 · 준비 3 / 4" (WBP 안 이름: ReadyHintText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ReadyHintText;

	/** 인원 글자 형식. {0} = 들어온 사람, {1} = 최대 인원 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PlayerCountFormat = FText::FromString(TEXT("{0} / {1}"));

	/** 아직 준비 안 했을 때 버튼 글자 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText ReadyLabel = FText::FromString(TEXT("준비"));

	/** 준비했을 때 버튼 글자 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText UnreadyLabel = FText::FromString(TEXT("준비 취소"));

	/** 준비 안내 형식. {0} = 준비한 사람, {1} = 들어온 사람 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText ReadyHintFormat = FText::FromString(TEXT("모두 준비하면 바로 시작해요 · 준비 {0} / {1}"));

	/** true면 준비 상태에 따라 버튼 모양을 아래 두 개로 바꾼다. (꾸미기 스크립트가 켠다. 꺼져 있으면 WBP 버튼 모양 그대로) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bSwapReadyButtonStyle = false;

	/** 아직 준비 안 했을 때 버튼 모양 (파랑) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (EditCondition = "bSwapReadyButtonStyle"))
	FButtonStyle ReadyButtonStyle;

	/** 준비했을 때 버튼 모양 (흰 바탕 + 테두리) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (EditCondition = "bSwapReadyButtonStyle"))
	FButtonStyle UnreadyButtonStyle;

	/** 아직 준비 안 했을 때 버튼 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor ReadyTextColor = FLinearColor::White;

	/** 준비했을 때 버튼 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor UnreadyTextColor = FLinearColor(FColor(30, 34, 40));

	/** 로비 소식 글꼴. 비어 있으면 엔진 기본 글꼴 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FSlateFontInfo NoticeFont;

	/** 로비 소식 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NoticeColor = FLinearColor(FColor(92, 99, 109));

	/** 로비 소식 줄 사이 간격 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0"))
	float NoticeGap = 10.f;

	/** 로비 소식 최대 줄 수. 넘으면 오래된 줄부터 지운다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "1"))
	int32 MaxNotices = 8;

	/** 로비 소식이 한 줄 들어올 때 소리. 비워 두면 소리 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> NoticeSound;

	/** 디자이너 미리보기: 로비를 보이게 한다. WBP_HUD에 넣은 로비는 꺼야 HUD 디자이너에서 다른 칸이 보인다. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	bool bPreviewOpen = true;

	/** 디자이너 미리보기: 들어온 사람 수 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview", meta = (ClampMin = "1", ClampMax = "4"))
	int32 PreviewPlayerCount = 4;

	/** 디자이너 미리보기: 내가 준비했는지 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	bool bPreviewMeReady = true;

private:
	/** 준비 버튼: 그대로 OnReadyClicked로 알린다. */
	UFUNCTION()
	void HandleReadyClicked();

	/** 나가기 버튼: 그대로 OnLeaveClicked로 알린다. */
	UFUNCTION()
	void HandleLeaveClicked();

	/** CardRow 안의 카드들 (왼쪽부터 1번 자리) */
	TArray<UQuitLobbyCardWidget*> GetCards() const;
};
