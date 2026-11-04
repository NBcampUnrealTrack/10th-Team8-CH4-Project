// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/QuitUserWidget.h"

void UQuitUserWidget::ShowWidget()
{
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UQuitUserWidget::HideWidget()
{
	SetVisibility(ESlateVisibility::Collapsed);
}