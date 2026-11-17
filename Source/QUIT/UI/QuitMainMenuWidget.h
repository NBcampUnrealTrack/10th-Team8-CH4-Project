// QuitMainMenuWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "Types/SlateEnums.h"          // ETextCommit (IP 칸에서 Enter를 쳤는지)
#include "QuitMainMenuWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UWorld;
class USoundBase;
class UAudioComponent;

/**
 * 메인 메뉴 화면 (WBP_MainMenu의 부모, 담당: UI 파트)
 * - 게임을 켜면 처음 뜨는 화면. 메뉴만 있는 작은 맵(L_MainMenu)의 레벨 BP가 띄운다.
 * - 닉네임(최대 8자)을 정하고
 *     방 만들기 = 게임 맵(MainMap)을 리슨 서버로 연다. 이 컴퓨터가 방장(서버)이 된다.
 *     참가      = 방장 IP로 접속한다.
 *     게임 종료 = 게임을 끈다.
 * - 닉네임은 UQuitNicknameSubsystem(맵이 바뀌어도 남는 곳)에 넣어 둔다. 맵이 열리면 HUD 매니저가 꺼내서
 *   서버에 내 이름을 바꿔 달라고 하고(SetName), HUD(사원증 · 순위 · 명찰 · 결과 화면)는 그 이름을 쓴다.
 *   성은님 GameInstance 닉네임(UQTGameInstance::set_nickname)에도 같은 값을 넣는다. 안 넣으면 성은님 쪽이 시작할 때 만든
 *   랜덤 닉네임을 서버에 보내서, 순서에 따라 메뉴에서 쓴 이름이 랜덤 닉네임으로 덮인다.
 *   (접속 주소 뒤 "?Name=닉네임"도 붙이지만, 엔진이 온라인 서브시스템 이름 "PC-…"로 덮어써서 이것만으로는 안 바뀐다)
 * - 마지막에 쓴 닉네임 · IP를 기억해 두었다가 다음에 켜면 채워 둔다. (Saved/Config의 GameUserSettings.ini)
 * - 화면이 뜨면 마우스 커서를 보이고 키보드 · 마우스를 이 화면에만 보낸다. (UI Only, 닉네임 칸에 바로 입력)
 * - 화면이 뜨면 메뉴 배경음(MenuMusic)을 반복해서 튼다. 방 만들기 · 참가로 맵을 옮기면 맵과 같이 저절로 꺼진다.
 */
UCLASS(Abstract)
class QUIT_API UQuitMainMenuWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 방 만들기: 닉네임을 확인하고 게임 맵을 리슨 서버로 연다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HostGame();

	/** 참가: 닉네임 · IP를 확인하고 방장 컴퓨터로 접속한다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void JoinGame();

	/** 게임 종료 */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void QuitGame();

protected:
	/** 게임에서만 한 번 불린다. 버튼 클릭 · 글자 입력을 연결한다. */
	virtual void NativeOnInitialized() override;

	/** 화면에 붙을 때마다 불린다. 지난번 닉네임 · IP를 채우고, 커서를 보이고, 닉네임 칸에 입력 커서를 둔다. */
	virtual void NativeConstruct() override;

	/** 닉네임 입력 칸 (WBP 안 이름: NicknameBox) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> NicknameBox;

	/** 방장 IP 입력 칸. 여기서 Enter를 쳐도 참가한다. (WBP 안 이름: IpBox) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> IpBox;

	/** "방 만들기" 버튼 (WBP 안 이름: HostButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> HostButton;

	/** "참가" 버튼 (WBP 안 이름: JoinButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> JoinButton;

	/** "게임 종료" 버튼 (WBP 안 이름: QuitButton) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> QuitButton;

	/** 안내 · 오류 한 줄 ("닉네임을 입력해 주세요", "접속하는 중…"). 비어 있으면 자리만 남기고 안 보인다. 없어도 된다. (WBP 안 이름: MessageText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MessageText;

	/** 방 만들기로 열 게임 맵. 기본은 MainMap. 다른 맵으로 테스트할 때 WBP_MainMenu의 Class Defaults에서 바꾼다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TSoftObjectPtr<UWorld> GameLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Level/MainMap.MainMap")));

	/** 닉네임 최대 글자 수 (로비 시안: "최대 8자 · 머리 위 명찰에 표시돼요") */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "1", ClampMax = "20"))
	int32 MaxNicknameLength = 8;

	/** 안내 문구들 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Message")
	FText EmptyNicknameMessage = FText::FromString(TEXT("닉네임을 입력해 주세요"));

	/** {0} = 최대 글자 수 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Message")
	FText TooLongMessage = FText::FromString(TEXT("닉네임은 {0}자까지 쓸 수 있어요"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Message")
	FText BadNicknameMessage = FText::FromString(TEXT("닉네임에 띄어쓰기나 ? = / 같은 기호는 쓸 수 없어요"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Message")
	FText EmptyIpMessage = FText::FromString(TEXT("방장 IP를 입력해 주세요"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Message")
	FText BadIpMessage = FText::FromString(TEXT("IP에는 숫자와 점만 써 주세요 (예: 192.168.0.12)"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI|Message")
	FText HostingMessage = FText::FromString(TEXT("방을 여는 중…"));

	/** {0} = 접속하는 IP */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Message")
	FText JoiningMessage = FText::FromString(TEXT("{0}에 접속하는 중…"));

	/** 메뉴에서 반복해서 트는 배경음. 비우면 안 튼다. 로비와 같은 곡을 넣으면 메뉴 → 로비로 넘어가도 분위기가 이어진다.
	 *  반복은 소리 에셋의 Looping, 볼륨은 에셋의 Sound Class(SC_BGM = 설정 창 배경음 슬라이더)를 따른다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> MenuMusic;

private:
	UFUNCTION()
	void HandleHostClicked();

	UFUNCTION()
	void HandleJoinClicked();

	UFUNCTION()
	void HandleQuitClicked();

	/** 닉네임을 칠 때마다: 최대 글자 수를 넘으면 안내를 띄운다.
	 *  글자를 직접 잘라 내지 않는 이유: 한글은 조합 중(ㅎ → 하 → 한)에도 이 함수가 불려서, 그때 글자를 바꾸면 입력이 깨진다. */
	UFUNCTION()
	void HandleNicknameChanged(const FText& Text);

	/** IP 칸에서 Enter를 치면 참가 */
	UFUNCTION()
	void HandleIpCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	/** 닉네임 칸의 글자를 확인해서 돌려준다. 문제가 있으면 안내를 띄우고 빈 글자를 돌려준다. */
	FString GetValidNickname();

	/** 맵이 바뀌어도 남는 곳(UQuitNicknameSubsystem)에 닉네임을 넣어 두고, 성은님 GameInstance 닉네임도 같은 값으로 맞춘다. */
	void RememberNickname(const FString& Nickname) const;

	/** Text에 Forbidden 안의 글자나 띄어쓰기가 하나라도 있으면 true */
	static bool HasForbiddenChar(const FString& Text, const TCHAR* Forbidden);

	/** 안내 한 줄을 바꾼다. 빈 글자면 숨긴다. (자리는 남겨서 카드 높이가 흔들리지 않게) */
	void ShowMessage(const FText& Message);

	/** 닉네임 · IP를 저장한다. */
	void SaveLastInput(const FString& Nickname, const FString& Ip) const;

	/** 저장해 둔 닉네임 · IP를 칸에 채운다. */
	void LoadLastInput();

	/** 메뉴 배경음 컴포넌트. 화면이 다시 붙어도(NativeConstruct가 또 불려도) 두 번 틀지 않게 기억해 둔다. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MenuMusicComponent;
};
