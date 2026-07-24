#include "NGJChatWidget.h"
#include "Components/EditableText.h"
#include "Components/TextBlock.h"
#include "Subsystem/OpenAISubsystem.h"

void UNGJChatWidget::FocusChatInput()
{
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		ChatInputBox->SetUserFocus(PlayerController);
	}

	ChatInputBox->SetKeyboardFocus();
}

void UNGJChatWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(ChatInputBox && ChatOutputBox))
	{
		return;
	}

	SetCursor(EMouseCursor::None);
	ChatInputBox->SetCursor(EMouseCursor::None);
	ChatInputBox->SetClearKeyboardFocusOnCommit(false);
	ChatInputBox->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleChatCommitted);
}

void UNGJChatWidget::NativeConstruct()
{
	Super::NativeConstruct();

	OpenAISubsystem = &UOpenAISubsystem::Get(this);
	OpenAISubsystem->OnResponseReceived.AddUniqueDynamic(this, &ThisClass::HandleResponseReceived);
}

void UNGJChatWidget::NativeDestruct()
{
	if (OpenAISubsystem)
	{
		OpenAISubsystem->OnResponseReceived.RemoveDynamic(this, &ThisClass::HandleResponseReceived);
		OpenAISubsystem = nullptr;
	}

	Super::NativeDestruct();
}

void UNGJChatWidget::HandleChatCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod != ETextCommit::OnEnter)
	{
		return;
	}

	const FString Prompt = Text.ToString().TrimStartAndEnd();

	if (Prompt.IsEmpty())
	{
		return;
	}

	ChatInputBox->SetText(FText::GetEmpty());
	ChatInputBox->SetKeyboardFocus();

	if (OpenAISubsystem)
	{
		OpenAISubsystem->SendPrompt(Prompt);
	}
}

void UNGJChatWidget::HandleResponseReceived(FString ResponseText)
{
	ChatOutputBox->SetText(FText::FromString(ResponseText));
}
