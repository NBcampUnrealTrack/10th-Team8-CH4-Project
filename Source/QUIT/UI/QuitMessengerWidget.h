// QuitMessengerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitMessengerReplyWidget.h"    // FOnQuitReplySelected를 쓰려고
#include "QuitMessengerWidget.generated.h"

class UDynamicEntryBox;
class UPanelWidget;
class UScrollBox;
class UTextBlock;
class UWidget;

// 플레이어가 메신저 창을 Esc로 닫으려 할 때 알리는 이벤트 (미션 취소)
// 메신저 창 · HUD가 같은 모양으로 쓴다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuitMessengerCancelled);

/**
 * 사내 메신저 창 (WBP_HUD_Messenger의 부모, 담당: UI 파트)
 * - 미션 7 "사내 메신저로 수다": 자기 자리에서 E를 누르면 열리는 대화창이다.
 * - 왼쪽은 대화 상대 목록, 오른쪽은 대화. 말풍선은 AddMessage로 하나씩 아래에 붙고, 넘치면 맨 아래로 저절로 스크롤된다.
 * - 대화 아래에 답장 버튼 3개(SetReplies)와 수다 진행 "수다 ●●○ 2 / 3 · 끝까지 하면 +10"(SetProgress)을 보여 준다.
 *   답장은 클릭하거나 1 · 2 · 3 키로 고른다. 고르면 그 답장이 내 말풍선으로 바로 붙고, 답장 버튼은 다음 답장이 올 때까지 숨는다.
 * - 부장이 가까이 오면 제목 줄 아래에 빨간 경고 띠 "부장 접근 중 · 6m  걸리면 잔소리 스턴, 창이 닫혀요"를 띄운다. (ShowBossWarning)
 *   띠가 나타나거나 사라지면 대화 칸 높이가 바뀌어서, 맨 아래 말풍선이 가려지지 않게 다시 맨 아래로 스크롤한다.
 * - 열려 있는 동안 키보드는 이 창이 받는다. Esc를 누르면 OnCancelRequested로 HUD에 알린다.
 *   창은 HUD가 닫는다. (닫을 때 커서 · 입력 모드도 같이 게임으로 돌려놔야 해서)
 * - 화면 전체를 덮고 클릭을 받는다. 창 밖을 눌러도 클릭이 게임으로 새지 않고, 키보드 포커스도 이 창에 남는다.
 * - 다른 코드는 HUD 함수(OpenMessenger · CloseMessenger · AddMessengerMessage · SetMessengerReplies · SetMessengerProgress
 *   · ShowMessengerBossWarning)로 쓴다.
 */
UCLASS(Abstract)
class QUIT_API UQuitMessengerWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 플레이어가 Esc를 누르면 방송된다. HUD가 바인딩해서 창을 닫고 밖(미션 쪽)에 알린다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitMessengerCancelled OnCancelRequested;

	/** 답장을 고르면 방송된다. (클릭 또는 1 · 2 · 3 키, 0 = 1번 답장)
	 *  방송될 때 고른 답장은 이미 내 말풍선으로 붙어 있고, 답장 버튼은 숨겨져 있다. HUD가 바인딩한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitReplySelected OnReplySelected;

	/** 창을 연다. 지난번 대화 · 답장 · 진행은 지우고 빈 대화로 시작한다.
	 *  PartnerName: 대화 상대 이름 (예: "옆 팀 김대리"). 비우면 WBP에 적어 둔 이름을 쓴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void OpenPanel(const FText& PartnerName);

	/** 창을 닫는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClosePanel();

	/** 창이 열려 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsOpen() const;

	/** 대화 맨 아래에 말풍선을 붙이고 맨 아래로 스크롤한다.
	 *  bMine true = 내 말(오른쪽 파란 말풍선), false = 상대 말(왼쪽 흰 말풍선) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddMessage(const FText& Message, bool bMine);

	/** 답장 버튼을 채운다. 최대 3개(1 · 2 · 3번 줄), 남는 줄은 숨는다. 빈 배열이면 답장을 모두 숨긴다. (상대가 말하는 중) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetReplies(const TArray<FText>& Replies);

	/** 수다 진행을 바꾼다. 예: (2, 3, 10) → 점 2개 초록 + "2 / 3 · 끝까지 하면 +10"
	 *  Total이 0 이하면 "수다 …" 묶음을 숨긴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetProgress(int32 Done, int32 Total, int32 Reward);

	/** 부장 경고 띠를 보인다. Meters = 부장까지 거리(m). 반올림해서 "부장 접근 중 · 6m"로 쓴다.
	 *  거리가 바뀔 때마다 다시 불러도 된다. 숫자가 바뀔 때만 글자를 바꾼다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowBossWarning(float Meters);

	/** 부장 경고 띠를 숨긴다. 띠 자리도 비워서 대화 칸이 그만큼 길어진다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideBossWarning();

	/** 부장 경고 띠가 보이고 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsBossWarningShown() const;

	/** 창은 클릭을 받아야 해서 Visible로 켠다. (부모 기본은 클릭이 통과하는 SelfHitTestInvisible) */
	virtual void ShowWidget() override;

protected:
	/** 게임에서만 한 번 불린다. 키보드 포커스를 받을 수 있게 하고, 상대 이름을 기억하고, 답장 줄 클릭을 연결한다. */
	virtual void NativeOnInitialized() override;

	/** 답장 줄에 번호를 정해 주고, 디자이너에서는 미리보기 대화 · 답장 · 진행을 깔고, 게임에서는 닫혀 있으면 숨긴다. */
	virtual void NativePreConstruct() override;

	/** 키보드 입력. Esc = 닫아 달라고 HUD에 알린다. 1 · 2 · 3(숫자패드 포함) = 그 번호 답장을 고른다. */
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** 창 바탕이나 창 밖을 눌렀을 때 클릭을 여기서 끝낸다. (게임으로 안 넘김) */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** 가운데 창 전체. 열릴 때 살짝 작게 있다가 톡 튀어나온다. 없어도 된다. (WBP 안 이름: Window) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Window;

	/** 창 뒤 그림자. 창과 같이 움직인다. 없어도 된다. (WBP 안 이름: ShadowBox) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ShadowBox;

	/** 왼쪽 목록 맨 위, 지금 대화 중인 상대 이름 (WBP 안 이름: PartnerNameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PartnerNameText;

	/** 대화 칸. 말풍선이 넘치면 스크롤된다. (WBP 안 이름: ChatScroll, Scroll Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> ChatScroll;

	/** 말풍선 목록. 말풍선은 코드가 만든다. (WBP 안 이름: ChatList, Dynamic Entry Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDynamicEntryBox> ChatList;

	/** 1번 답장 줄 (WBP 안 이름: ReplyRow1, WBP_HUD_MessengerReply) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitMessengerReplyWidget> ReplyRow1;

	/** 2번 답장 줄 (WBP 안 이름: ReplyRow2) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitMessengerReplyWidget> ReplyRow2;

	/** 3번 답장 줄 (WBP 안 이름: ReplyRow3) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitMessengerReplyWidget> ReplyRow3;

	/** "수다 ●●○ 2 / 3 · 끝까지 하면 +10" 묶음. 진행이 없으면 통째로 숨긴다. (WBP 안 이름: ProgressBox) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ProgressBox;

	/** 진행 점들을 담은 칸 (WBP 안 이름: ProgressDots, Horizontal Box)
	 *  안에 Image를 놓기만 하면 된다. 점 모양 · 색은 코드가 그린다. 앞에서부터 Total개만 보이고 나머지는 숨는다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> ProgressDots;

	/** 진행 글자 "2 / 3 · 끝까지 하면 +10" (WBP 안 이름: ProgressText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ProgressText;

	/** 부장 경고 띠 전체. 제목 줄과 본문 사이에 둔다. 숨길 때는 자리도 비운다(Collapsed). (WBP 안 이름: BossWarningBar, Size Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> BossWarningBar;

	/** 부장 경고 글자 "부장 접근 중 · 6m" (WBP 안 이름: BossWarningText)
	 *  뒤에 붙는 "걸리면 잔소리 스턴, 창이 닫혀요"는 바뀌지 않는 글자라 WBP에만 적어 둔다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> BossWarningText;

	/** 진행 글자 모양. {0} = 한 번 수, {1} = 전체 수, {2} = 보상 점수 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText ProgressFormat = FText::FromString(TEXT("{0} / {1} · 끝까지 하면 +{2}"));

	/** 부장 경고 글자 모양. {0} = 부장까지 거리(m) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText BossWarningFormat = FText::FromString(TEXT("부장 접근 중 · {0}m"));

	/** 진행 점: 한 것은 초록으로 채움 (#2FA866) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor DotDoneColor = FLinearColor(FColor(47, 168, 102));

	/** 진행 점: 아직 안 한 것은 속이 빈 회색 테두리 (#9AA3AF) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor DotTodoColor = FLinearColor(FColor(154, 163, 175));

	/** 진행 점 크기 (시안 10) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "1.0"))
	float DotSize = 10.f;

	/** 빈 점 테두리 두께 (시안 2) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float DotRingWidth = 2.f;

	// ---------- 소리 (비워 두면 소리 없음) ----------

	/** 메신저 창이 열릴 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> OpenSound;

	/** 상대 말풍선이 올 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> MessageSound;

	/** 내 답장 말풍선이 붙을 때 (답장 줄은 버튼이 아니라서 누를 때 소리가 따로 없다) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> SendSound;

	/** 부장 접근 띠가 처음 뜰 때 (거리 숫자만 바뀔 때는 안 낸다) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> WarningSound;

	/** 디자이너 미리보기: 창을 보이게. WBP_HUD에 놓은 창은 꺼 두면 HUD 디자이너를 안 가린다. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewOpen = true;

	/** 디자이너 미리보기 대화. 0번 · 2번 · 4번…은 상대 말, 1번 · 3번…은 내 말. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TArray<FText> PreviewMessages = {
		FText::FromString(TEXT("오늘도 야근이에요?")),
		FText::FromString(TEXT("저 오늘 퇴사할 거예요")),
		FText::FromString(TEXT("에이 또 그런다… 진짜요?"))
	};

	/** 디자이너 미리보기 답장 (최대 3개). 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TArray<FText> PreviewReplies = {
		FText::FromString(TEXT("진짜예요, 사직서 위치도 봐 뒀어요")),
		FText::FromString(TEXT("부장님한테는 비밀이에요")),
		FText::FromString(TEXT("그냥 점심 메뉴나 정해요"))
	};

	/** 디자이너 미리보기 진행: 한 번 수 · 전체 수 · 보상 점수. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0"))
	int32 PreviewProgressDone = 2;

	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0"))
	int32 PreviewProgressTotal = 3;

	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0"))
	int32 PreviewProgressReward = 10;

	/** 디자이너 미리보기: 부장 경고 띠를 보이게. 게임에는 영향 없음 (게임에서는 꺼진 채로 시작) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewBossWarning = true;

	/** 디자이너 미리보기: 부장까지 거리(m). 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float PreviewBossMeters = 6.f;

private:
	/** 답장 줄이 클릭되었을 때: 그 번호 답장을 고른다. */
	UFUNCTION()
	void HandleReplyClicked(int32 ReplyIndex);

	/** ReplyIndex 번 답장을 고른다. 빈 줄이면 아무것도 안 한다.
	 *  답장 버튼을 숨기고 → 고른 답장을 내 말풍선으로 붙이고 → OnReplySelected로 알린다. */
	void SelectReply(int32 ReplyIndex);

	/** 답장 줄 3개를 번호 순서대로 (배열 0번 = 1번 줄) */
	TArray<UQuitMessengerReplyWidget*> GetReplyRows() const;

	/** 답장 줄을 모두 비우고 숨긴다. */
	void ClearReplies();

	/** 진행 점 하나를 칠한다. bDone이면 초록으로 채운 동그라미, 아니면 속이 빈 회색 동그라미 */
	void PaintDot(UWidget* Dot, bool bDone) const;

	/** 키가 1 · 2 · 3(숫자패드 포함)이면 답장 번호 0 · 1 · 2, 아니면 -1 */
	static int32 GetReplyIndexFromKey(const FKey& Key);

	/** 부장 경고 띠를 보이거나 숨긴다. 보임 ↔ 숨김이 바뀔 때만 대화를 맨 아래로 다시 내린다. */
	void SetBossWarningVisible(bool bVisible);

	/** 열려 있는지 */
	bool bOpen = false;

	/** 부장 경고 띠가 보이는지 */
	bool bBossWarningShown = false;

	/** 띠에 지금 쓰여 있는 거리(m). 같은 숫자면 글자를 다시 쓰지 않는다. (-1 = 아직 안 씀) */
	int32 ShownBossMeters = INDEX_NONE;

	/** WBP에 적어 둔 상대 이름. 이름을 비워서 열면 이 이름으로 돌아간다. */
	FText DefaultPartnerName;
};
