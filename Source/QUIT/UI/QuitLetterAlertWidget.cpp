#include "UI/QuitLetterAlertWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

// 이 파일 안에서만 쓰는 도우미 함수들
namespace
{
	// 층 번호를 글자로 바꾼다. (0 → "지하 1층", 2 → "2층")
	FString FloorToString(int32 FloorIndex)
	{
		return FloorIndex <= 0 ? FString(TEXT("지하 1층")) : FString::Printf(TEXT("%d층"), FloorIndex);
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

void UQuitLetterAlertWidget::ShowLetterOnFloor(int32 FloorIndex)
{
	ApplyAlert(FString::Printf(TEXT("사직서가 %s 바닥에 떨어져 있어요"), *FloorToString(FloorIndex)), false);
}

void UQuitLetterAlertWidget::ShowLetterHolder(const FText& HolderName, int32 FloorIndex)
{
	const FString Name = HolderName.ToString();
	ApplyAlert(FString::Printf(TEXT("사직서 · %s%s 들고 있음 · %s"), *Name, *SubjectParticle(Name), *FloorToString(FloorIndex)), false);
}

void UQuitLetterAlertWidget::ShowMyLetter()
{
	ApplyAlert(TEXT("내가 사직서를 들고 있어요 · 모두에게 내 위치가 보여요"), true);
}

void UQuitLetterAlertWidget::ApplyAlert(const FString& Message, bool bIsMine)
{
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