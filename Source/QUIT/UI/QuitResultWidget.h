// QuitResultWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitResultRowWidget.h"     // FQuitResultEntry를 쓰려고
#include "QuitResultWidget.generated.h"

class UBorder;
class UButton;
class UDynamicEntryBox;
class UTextBlock;
class UWidget;
class UWidgetAnimation;

// 결과 화면의 버튼(나가기 · 로비로 돌아가기)이 눌렸을 때 알리는 이벤트
// 결과 화면 · HUD가 같은 모양으로 쓴다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuitResultButtonClicked);

/**
 * 경기 결과 한 판의 정보 (담당: UI 파트)
 * 결과 화면을 띄우는 쪽(HUD 매니저)이 채워서 HUD의 ShowResult에 넘긴다.
 */
USTRUCT(BlueprintType)
struct FQuitResultInfo
{
	GENERATED_BODY()

	/** 누가 퇴사에 성공해서 끝났는지.
	 *  true = "퇴사 성공!" + 1등 사원증 카드에 퇴사 도장
	 *  false = 아무도 퇴사 못 하고 근무 시간이 끝남. "전원 야근 확정", 도장 · 퇴사 시각 줄은 숨는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bSomeoneQuit = true;

	/** 경기가 끝난 시각(시작부터 몇 초). 예: 550 → "09:10". 퇴사 성공이면 사원증 카드의 "퇴사 시각"도 이 값이다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI", meta = (ClampMin = "0"))
	float MatchSeconds = 0.f;

	/** 전체 근무 시간(초). 기본 12분 → "/ 12:00" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI", meta = (ClampMin = "0"))
	float TotalSeconds = 720.f;

	/** 방 이름. 비우면 WBP에 적어 둔 글자 그대로 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText RoomName;

	/** 로비로 돌아갈 때까지 남은 초. 0이면 아래 안내 "10초 뒤 다 같이 로비로 돌아가요"를 숨긴다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI", meta = (ClampMin = "0"))
	float ReturnSeconds = 10.f;

	/** 순위표. 1등부터 순서대로 한 사람씩 (최대 4명). 맨 앞(1등)은 왼쪽 큰 사원증 카드에도 나온다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	TArray<FQuitResultEntry> Entries;
};

/**
 * 경기 결과 화면 (WBP_Result의 부모, 담당: UI 파트)
 * - 경기가 끝나면 화면 전체를 덮고 뜬다.
 *   위: "퇴사 성공!" + 누가 나갔는지 · 방 이름 · 경기 시간 / 왼쪽: 1등 사원증 카드(퇴사 도장) / 오른쪽: 순위표
 *   아래: "10초 뒤 다 같이 로비로 돌아가요" + 나가기 · 로비로 돌아가기 버튼
 * - 아무도 퇴사 못 하고 시간이 끝나면(bSomeoneQuit = false) 제목이 "전원 야근 확정"으로 바뀌고, 도장 · 퇴사 시각 줄이 숨는다.
 * - "10초"는 띄운 순간부터 1초씩 줄어든다. 0이 돼도 화면은 그대로다. (실제 로비 이동은 서버가 한다)
 * - 버튼이 눌리면 OnLeaveClicked · OnLobbyClicked로 알리기만 한다. 실제로 나가거나 로비로 옮기는 건 받는 쪽(게임 쪽)이 한다.
 * - 다른 코드는 HUD 함수(ShowResult · HideResult)로 쓴다. 커서 · 입력 모드는 HUD가 같이 바꾼다.
 */
UCLASS(Abstract)
class QUIT_API UQuitResultWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** "나가기" 버튼이 눌리면 방송된다. HUD가 바인딩해서 밖으로 알린다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitResultButtonClicked OnLeaveClicked;

	/** "로비로 돌아가기" 버튼이 눌리면 방송된다. HUD가 바인딩해서 밖으로 알린다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitResultButtonClicked OnLobbyClicked;

	/** 결과를 채우고 화면을 보인다. "10초 뒤 …" 카운트다운도 여기서 시작한다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowResult(const FQuitResultInfo& Info);

	/** 화면을 숨긴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideResult();

	/** 화면이 떠 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsShown() const;

	/** 테스트 · 미리보기용 결과. 시안의 4명(TIL장인 · 깃충돌러 · 새벽코딩 · 에러해결사)으로 채운다. 나 = TIL장인
	 *  bTimeUp false = TIL장인 퇴사 성공(09:10), true = 아무도 퇴사 못 하고 12:00에 끝남
	 *  레벨 BP에서 Show Result의 Info 핀에 바로 연결해서 쓴다. 디자이너 미리보기도 이걸 쓴다. */
	UFUNCTION(BlueprintPure, Category = "Quit|UI|Test")
	static FQuitResultInfo MakePreviewResult(bool bTimeUp);

	/** 클릭을 받아야 해서(버튼 · 뒤 게임으로 클릭이 새지 않게) Visible로 켠다. */
	virtual void ShowWidget() override;

protected:
	/** 게임에서만 한 번 불린다. 버튼 클릭을 연결하고, WBP에 적어 둔 방 이름을 기억해 둔다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너와 게임 둘 다에서 불린다. 디자이너에서는 미리보기 결과를 깔고, 게임에서는 닫힌 채로 시작한다. */
	virtual void NativePreConstruct() override;

	/** 떠 있는 동안 매 프레임 "N초 뒤" 숫자를 줄인다. (숨어 있으면 불리지 않는다) */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 도장이 카드에 닿는 순간: 쾅 소리 + 살짝 튕김 + 카드가 눌리듯 흔들린다. */
	virtual void OnMotionFinished(UWidget* Target) override;

	// ---------- 등장 움직임 (없어도 된다. 있으면 차례로 올라온다) ----------

	/** 왼쪽 사원증 카드 전체 (WBP 안 이름: Card) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Card;

	/** 오른쪽 순위표 전체 (WBP 안 이름: RankPanel) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RankPanel;

	/** 아래 줄 (안내 · 버튼) (WBP 안 이름: BottomBar) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> BottomBar;

	/** 위쪽 색종이 (WBP 안 이름: Confetti) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Confetti;

	/** 제목 "퇴사 성공!" / "전원 야근 확정" (WBP 안 이름: TitleText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** 제목 아래 줄의 이름 부분. 파란 굵은 글씨 "TIL장인" (WBP 안 이름: WinnerNameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> WinnerNameText;

	/** 제목 아래 줄의 나머지 "님이 가장 먼저 사직서를 들고 정문을 나섰어요" (WBP 안 이름: SubtitleText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SubtitleText;

	/** 방 이름 "8조 야근방" (WBP 안 이름: RoomNameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RoomNameText;

	/** 경기 시간 "09:10" (WBP 안 이름: MatchTimeText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MatchTimeText;

	/** 전체 시간 "/ 12:00" (WBP 안 이름: TotalTimeText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TotalTimeText;

	/** 사원증 카드 머리띠. 1등 자리 색으로 칠한다. (WBP 안 이름: CardHeader) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> CardHeader;

	/** 사원증 카드 "1번 자리" (WBP 안 이름: CardSeatText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CardSeatText;

	/** 사원증 카드 닉네임 (WBP 안 이름: CardNameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CardNameText;

	/** 사원증 카드 "나" 꼬리표. 1등이 나일 때만 보인다. 없어도 된다. (WBP 안 이름: CardMeBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CardMeBadge;

	/** 사원증 카드 순위 꼬리표 "1등" (WBP 안 이름: CardRankText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CardRankText;

	/** 사원증 카드 "100 / 100" (WBP 안 이름: CardAngerText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CardAngerText;

	/** 사원증 카드 "6개". 줄을 빼도 된다. (WBP 안 이름: CardMissionText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CardMissionText;

	/** 사원증 카드 "3회". 줄을 빼도 된다. (WBP 안 이름: CardBodySlamText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CardBodySlamText;

	/** 사원증 카드 "경기 09:10" (WBP 안 이름: CardQuitTimeText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CardQuitTimeText;

	/** 사원증 카드 "퇴사 시각" 줄 전체. 아무도 퇴사 못 하면 숨는다. (WBP 안 이름: CardQuitTimeRow) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CardQuitTimeRow;

	/** 퇴사 도장. 퇴사 성공일 때만 보인다. (WBP 안 이름: Stamp) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Stamp;

	/** 순위표 줄들. Entry Widget Class = WBP_Result_Row (WBP 안 이름: RankList) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDynamicEntryBox> RankList;

	/** 아래 안내 줄 전체 "10초 뒤 다 같이 로비로 돌아가요 …". 없어도 된다. (WBP 안 이름: ReturnNotice) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ReturnNotice;

	/** 안내 줄의 "10초" (WBP 안 이름: ReturnText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ReturnText;

	/** "나가기" 버튼 (WBP 안 이름: LeaveButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> LeaveButton;

	/** "로비로 돌아가기" 버튼 (WBP 안 이름: LobbyButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> LobbyButton;

	/** 도장이 쾅 찍히는 애니메이션. WBP에 StampIn이라는 이름으로 만들면 퇴사 성공 화면이 뜰 때 재생한다. 없어도 된다. */
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> StampIn;

	/** 제목: 퇴사 성공 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText QuitTitle = FText::FromString(TEXT("퇴사 성공!"));

	/** 제목: 아무도 퇴사 못 함 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText TimeUpTitle = FText::FromString(TEXT("전원 야근 확정"));

	/** 제목 아래 줄(이름 뒤): 퇴사 성공 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText QuitSubtitle = FText::FromString(TEXT("님이 가장 먼저 사직서를 들고 정문을 나섰어요"));

	/** 제목 아래 줄: 아무도 퇴사 못 함 (이름 부분은 숨는다) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText TimeUpSubtitle = FText::FromString(TEXT("아무도 퇴사하지 못하고 근무 시간이 끝났어요"));

	/** 사원증 카드 자리 번호. {0} = 번호 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText SeatFormat = FText::FromString(TEXT("{0}번 자리"));

	/** 사원증 카드 자리 칸: 1등이 결과가 나온 뒤 방을 나가서 자리를 모를 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LeftSeatText = FText::FromString(TEXT("출장 중"));

	/** 사원증 카드 순위 꼬리표. {0} = 순위 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText RankFormat = FText::FromString(TEXT("{0}등"));

	/** 사원증 카드 분노 게이지. {0} = 게이지 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText AngerFormat = FText::FromString(TEXT("{0} / 100"));

	/** 사원증 카드 미션 수. {0} = 개수 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText MissionFormat = FText::FromString(TEXT("{0}개"));

	/** 사원증 카드 몸통 박치기 횟수. {0} = 횟수 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText BodySlamFormat = FText::FromString(TEXT("{0}회"));

	/** 사원증 카드 퇴사 시각. {0} = "09:10" */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText QuitTimeFormat = FText::FromString(TEXT("경기 {0}"));

	/** 경기 시간 옆 전체 시간. {0} = "12:00" */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText TotalTimeFormat = FText::FromString(TEXT("/ {0}"));

	/** 아래 안내의 남은 초. {0} = 초 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText ReturnFormat = FText::FromString(TEXT("{0}초"));

	/** 횟수를 모를 때(-1) 쓰는 글자 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText UnknownCountText = FText::FromString(TEXT("-"));

	/** 결과 화면이 뜰 때 소리. 비워 두면 소리 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> ShowSound;

	/** 퇴사 성공 화면에서 "퇴사 승인" 도장이 찍힐 때 소리. 비워 두면 소리 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> StampSound;

	/** 디자이너 미리보기: 결과 화면 보이기. WBP_HUD에 놓은 것은 꺼 둔다. (게임에는 영향 없음) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	bool bPreviewOpen = true;

	/** 디자이너 미리보기: 아무도 퇴사 못 한 화면("전원 야근 확정")으로 보기 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	bool bPreviewTimeUp = false;

private:
	/** 받은 결과로 제목 · 사원증 카드 · 순위표 · 안내를 다 채운다. (보이기 · 카운트다운은 안 건드림) */
	void ApplyResult(const FQuitResultInfo& Info);

	/** 남은 초가 바뀌었으면 "N초"를 다시 쓴다. */
	void RefreshReturnText();

	/** 초를 "09:10"처럼 분:초 글자로 바꾼다. */
	static FText FormatClock(float Seconds);

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. (숨길 때는 자리도 비움) */
	static void SetShown(UWidget* Widget, bool bShow);

	/** "나가기"가 눌렸을 때: OnLeaveClicked로 알린다. */
	UFUNCTION()
	void HandleLeaveClicked();

	/** "로비로 돌아가기"가 눌렸을 때: OnLobbyClicked로 알린다. */
	UFUNCTION()
	void HandleLobbyClicked();

	/** 지금 떠 있는지 */
	bool bShown = false;

	/** 도장이 떨어지는 중이면 true. 닿는 순간(OnMotionFinished) 소리를 한 번만 내고 끈다. */
	bool bStampLanding = false;

	/** 로비로 돌아가는 시각(World 시간). 0이면 카운트다운 없음 */
	double ReturnAtTime = 0.0;

	/** 지금 "N초"에 쓰여 있는 숫자. 바뀔 때만 글자를 바꾼다. (-1 = 아직 안 씀) */
	int32 ShownReturnSeconds = INDEX_NONE;

	/** WBP에 적어 둔 방 이름. Info의 RoomName이 비어 있으면 이걸 쓴다. */
	FText DefaultRoomName;
};
