// QuitLobbyWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitLobbyCardWidget.h"   // FQuitLobbyPlayer를 쓰려고
#include "Styling/SlateTypes.h"        // FButtonStyle
#include "Fonts/SlateFontInfo.h"       // FSlateFontInfo
#include "Types/SlateEnums.h"          // ETextCommit (채팅 칸에서 Enter를 쳤는지)
#include "QuitLobbyWidget.generated.h"

class UButton;
class UTextBlock;
class UPanelWidget;
class UScrollBox;
class UEditableTextBox;
class UWidget;
class UQuitNameplateWidget;

/** 로비 화면의 버튼(준비 · 나가기)을 눌렀을 때 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuitLobbyButtonClicked);

/** 로비 채팅 칸에서 Enter로 글을 보냈을 때. Message = 앞뒤 공백을 자른 글 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuitLobbyChatSubmitted, const FString&, Message);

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
 * - 아래: 규칙 안내 · 로비 소식(들어옴 · 나감 · 준비 · 채팅을 한 줄씩) · 내 사원증(닉네임, 머리 위 명찰 미리보기, 준비 버튼)
 * - 준비 · 나가기 버튼은 OnReadyClicked · OnLeaveClicked로 알리기만 한다. 준비 상태를 서버에 보내는 건 받는 쪽(게임 쪽)이 한다.
 * - 채팅 칸(ChatInput)에서 Enter를 치면 OnChatSubmitted로 알리기만 한다. 서버로 보내고 모두에게 돌려받는 건 HUD가 한다.
 *   돌려받은 채팅은 AddChat으로 로비 소식 칸에 한 줄씩 붙는다. (내 글도 서버를 거쳐서 붙는다 → 모두의 화면에 같은 순서)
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

	/** 채팅 한 줄을 로비 소식 칸 아래에 붙인다. 이름은 자리 색(NameColor), 글은 ChatTextColor
	 *  bIsMe = 내가 보낸 글: 소리를 안 내고, 지난 글을 보던 중이어도 맨 아래로 내린다. (HUD가 서버에서 받은 채팅을 넣는다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddChat(const FText& PlayerName, const FText& Message, FLinearColor NameColor, bool bIsMe);

	/** 채팅 칸을 켜고 끈다. 꺼져 있으면 흐리게 보이고 칠 수 없다. (내 채팅 연결이 오기 전 · 경기가 시작된 뒤) */
	void SetChatEnabled(bool bEnabled);

	/** 채팅 칸을 보이거나 숨긴다. (HUD의 bEnableLobbyChat이 꺼져 있으면 숨긴다) */
	void SetChatShown(bool bShown);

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

	/** 채팅 칸에서 Enter로 보내면 방송된다. 서버로 보내는 건 받는 쪽(HUD)이 한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitLobbyChatSubmitted OnChatSubmitted;

protected:
	/** 게임에서만 한 번 불린다. 버튼을 연결하고, 숨긴 채로 시작한다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너: Preview Open이 켜져 있으면 시안의 4명으로 채운다. */
	virtual void NativePreConstruct() override;

	/** 키를 자식(버튼 · 채팅 칸)보다 먼저 받는다. Enter = 채팅 칸으로 (준비 버튼을 누른 뒤 Enter가 버튼을 또 누르지 않게) */
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** 로비 빈 곳을 눌러도 여기서 끝낸다. 키보드가 로비에 남아서 Enter로 채팅 칸을 열 수 있다. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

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

	/** 로비 소식 · 채팅 줄이 쌓이는 곳 (Vertical Box) (WBP 안 이름: NoticeBox) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> NoticeBox;

	/** NoticeBox를 감싼 스크롤 칸. 줄이 넘치면 스크롤되고, 새 줄이 오면 맨 아래로 내려간다. (WBP 안 이름: NoticeScroll, Scroll Box)
	 *  Optional: 없으면 MaxNotices줄까지만 남긴다. (그보다 길면 종이 칸 밖으로 삐져나온다) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UScrollBox> NoticeScroll;

	/** 채팅 입력 칸. Enter로 보낸다. (WBP 안 이름: ChatInput, Text Box)
	 *  Optional: 없으면 채팅 없이 소식만 나온다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UEditableTextBox> ChatInput;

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

	/** 스크롤 칸(NoticeScroll)이 없을 때 로비 소식 최대 줄 수. 넘으면 오래된 줄부터 지운다. (종이 칸에 6줄까지 들어가서 6) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "1"))
	int32 MaxNotices = 6;

	/** 스크롤 칸(NoticeScroll)이 있을 때 남겨 두는 최대 줄 수. 칸보다 많으면 스크롤해서 보고, 이보다 많으면 오래된 줄부터 지운다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "1"))
	int32 MaxScrollLines = 50;

	/** 채팅 글자색 (이름은 그 사람 자리 색) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor ChatTextColor = FLinearColor(FColor(36, 38, 44));

	/** 채팅 이름과 글 사이 간격 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0"))
	float ChatNameGap = 10.f;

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

	/** 채팅 칸에서 Enter: 글을 OnChatSubmitted로 알리고 칸을 비운다. (Enter가 아닌 것 = 다른 곳을 누름 · Esc는 안 보낸다) */
	UFUNCTION()
	void HandleChatCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	/** 보내고 조금 뒤: 칸에 남은 한글 조합 글자를 지우고, 키보드를 다시 채팅 칸에 둔다. */
	void FinishChatCommit();

	/** 채팅 칸에 키보드가 있는지 (칸 안의 글자 칸까지 본다) */
	bool IsChatFocused() const;

	/** 소식 · 채팅 한 줄에 쓰는 글자를 만든다. (글꼴 = NoticeFont) */
	UTextBlock* MakeLineText(const FText& Text, const FLinearColor& Color, bool bWrap);

	/** 한 줄을 소식 칸 맨 아래에 붙인다: 위 간격 · 오래된 줄 지우기 · 밀려 들어오기 · 맨 아래로 스크롤
	 *  bScrollToEnd: 지난 글을 보려고 위로 올려 둔 중이어도 맨 아래로 내린다. (false면 맨 아래를 보고 있을 때만) */
	void AddLine(UWidget* Line, bool bScrollToEnd);

	/** 마지막으로 보낸 채팅. 칸에 남은 글자가 이 글의 끝 글자인지(한글 조합 찌꺼기) 알아보려고 */
	FString LastSentChat;
};
