#include "UI/QuitLetterAlertWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "Components/Border.h"
#include "Components/TextBlock.h"

// 이 파일 안에서만 쓰는 도우미 함수들
namespace
{
	// 층 번호를 글자로 바꾼다. (0 → "지하 1층", 2 → "2층")
	// 몇 층인지 모르면(-1) 빈 글자를 돌려준다. 부르는 쪽에서 층 글자를 빼고 문장을 만든다.
	FString FloorToString(int32 FloorIndex)
	{
		if (FloorIndex < 0)
		{
			return FString();
		}
		return FloorIndex == 0 ? FString(TEXT("지하 1층")) : FString::Printf(TEXT("%d층"), FloorIndex);
	}

	// 이름 뒤에 붙일 조사를 고른다. 마지막 글자에 받침이 있으면 "이", 없으면 "가"
	// (예: "TIL장인" → "이", "깃충돌러" → "가")
	FString SubjectParticle(const FString& Name)
	{
		if (Name.IsEmpty())
		{
			return TEXT("가");
		}

		const TCHAR LastChar = Name[Name.Len() - 1];

		// 한글 글자(가 ~ 힣)는 유니코드 번호로 받침 여부를 계산할 수 있다.
		// 한 글자 안에서 받침 종류가 28가지라서, 28로 나눈 나머지가 0이면 받침이 없다.
		if (LastChar >= 0xAC00 && LastChar <= 0xD7A3)
		{
			const bool bHasFinalConsonant = ((LastChar - 0xAC00) % 28) != 0;
			return bHasFinalConsonant ? TEXT("이") : TEXT("가");
		}

		// 영어 · 숫자로 끝나는 이름은 "가"로 둔다.
		return TEXT("가");
	}
}

void UQuitLetterAlertWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 사직서가 맵에 나오기 전까지는 숨겨 둔다. (디자이너 미리보기에는 영향 없음)
	HideWidget();
}

void UQuitLetterAlertWidget::ShowLetterAppeared(int32 FloorIndex)
{
	// 층을 알면 "사직서가 2층 사무실에 나타났어요", 모르면 "사직서가 나타났어요"
	const FString Message = FloorIndex >= 0
		? FString::Printf(TEXT("사직서가 %s %s에 나타났어요"), *FloorToString(FloorIndex), *AppearPlace.ToString())
		: FString(TEXT("사직서가 나타났어요"));
	ApplyAlert(Message, false, TEXT("appeared"));
}

void UQuitLetterAlertWidget::ShowLetterOnFloor(int32 FloorIndex)
{
	const FString Message = FloorIndex >= 0
		? FString::Printf(TEXT("사직서가 %s 바닥에 떨어져 있어요"), *FloorToString(FloorIndex))
		: FString(TEXT("사직서가 바닥에 떨어져 있어요"));
	ApplyAlert(Message, false, TEXT("floor"));
}

void UQuitLetterAlertWidget::ShowLetterHolder(const FText& HolderName, int32 FloorIndex)
{
	const FString Name = HolderName.ToString();
	FString Message = FString::Printf(TEXT("사직서 · %s%s 들고 있음"), *Name, *SubjectParticle(Name));

	// 층을 알 때만 " · 2층"을 붙인다.
	if (FloorIndex >= 0)
	{
		Message += FString::Printf(TEXT(" · %s"), *FloorToString(FloorIndex));
	}
	// 들고 있는 사람이 층만 옮기면 소리 없이 글자만 바뀐다. (SoundKey에 층은 안 넣음)
	ApplyAlert(Message, false, TEXT("holder:") + Name);
}

void UQuitLetterAlertWidget::ShowMyLetter()
{
	ApplyAlert(TEXT("내가 사직서를 들고 있어요 · 모두에게 내 위치가 보여요"), true, TEXT("mine"));
}

void UQuitLetterAlertWidget::ApplyAlert(const FString& Message, bool bIsMine, const FString& SoundKey)
{
	// 상황이 바뀌었을 때만 소리. 내가 주운 건 배너("사직서 획득!")가 소리를 낸다.
	// 알약은 상황이 바뀔 때마다 크게 튀었다가 제자리로 돌아온다. (눈에 띄게)
	if (SoundKey != LastSoundKey)
	{
		LastSoundKey = SoundKey;
		if (!bIsMine)
		{
			PlayUISound(AlertSound);
		}

		UWidget* PopTarget = PillBorder ? static_cast<UWidget*>(PillBorder.Get()) : static_cast<UWidget*>(this);
		PlayMotion(PopTarget, 0.32f, 0.f, 1.18f, FVector2D::ZeroVector, -1.f, EQuitMotionEase::OutBack);
	}

	if (AlertText)
	{
		AlertText->SetText(FText::FromString(Message));
		AlertText->SetColorAndOpacity(FSlateColor(bIsMine ? MyTextColor : NormalTextColor));
	}

	if (PillBorder)
	{
		PillBorder->SetBrushColor(bIsMine ? MyPillColor : NormalPillColor);
	}

	// 숨겨져 있었으면 다시 보이게 한다.
	ShowWidget();
}