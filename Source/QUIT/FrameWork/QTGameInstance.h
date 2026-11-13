#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "QTGameInstance.generated.h"

/** 게임을 실행하는 동안 유지할 로컬 정보를 관리함 **/
UCLASS()
class QUIT_API UQTGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** 서버·로컬. 기본 닉네임 후보의 기본값을 설정함 **/
	UQTGameInstance();

	/** 서버·로컬. 실행할 때 기본 닉네임을 한 번 생성함 **/
	virtual void Init() override;

	/** 로컬. 대기실에서 닉네임을 저장하고, 참가 중이면 자기 PlayerState에 변경을 요청함 **/
	UFUNCTION(BlueprintCallable, Category = "QT|Nickname")
	void set_nickname(const FString& in_nickname);

	/** 로컬. 현재 실행 중에 저장된 닉네임을 조회함 **/
	UFUNCTION(BlueprintPure, Category = "QT|Nickname")
	FString get_nickname() const;

	/** 로컬. 대기실 닉네임을 자기 PlayerState에 반영하도록 요청함. 서버가 WaitingToStart인지 최종 판정함. **/
	void submit_local_nickname(const FString& in_nickname);

protected:
	/** 서버·로컬. 기본 닉네임을 만들 때 무작위로 선택할 이름 목록 **/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "QT|Nickname")
	TArray<FString> default_nicknames;

	/** 로컬. 디스크에 저장하거나 네트워크로 복제하지 않는 닉네임 **/
	UPROPERTY(Transient)
	FString nickname;
};
