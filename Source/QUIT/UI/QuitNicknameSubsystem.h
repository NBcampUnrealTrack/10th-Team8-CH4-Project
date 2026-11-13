// QuitNicknameSubsystem.h
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "QuitNicknameSubsystem.generated.h"

/**
 * 메인 메뉴에서 정한 닉네임을 들고 있는 곳 (담당: UI 파트)
 * - GameInstance에 붙어 있어서 맵이 바뀌어도(메뉴 → MainMap) 사라지지 않는다. 따로 설정하지 않아도 엔진이 알아서 만든다.
 * - 왜 필요한가: 접속 주소 뒤 "?Name=닉네임"은 엔진이 온라인 서브시스템 이름("PC-…")으로 덮어써 버린다.
 *   그래서 메뉴가 여기에 닉네임을 넣어 두고, 맵이 열리면 HUD 매니저(AQuitHUD)가 꺼내서 서버에 내 이름을 바꿔 달라고 한다.
 * - PIE로 창을 여러 개 띄워도 창마다 GameInstance가 따로라 닉네임이 섞이지 않는다.
 */
UCLASS()
class QUIT_API UQuitNicknameSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** 메뉴에서 방 만들기 · 참가를 누를 때 넣는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetNickname(const FString& InNickname) { Nickname = InNickname; }

	/** 이번에 정한 닉네임. 메뉴를 거치지 않았으면(맵을 바로 열어 테스트) 빈 글자 */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	FString GetNickname() const { return Nickname; }

private:
	/** 이번에 정한 닉네임 */
	FString Nickname;
};
