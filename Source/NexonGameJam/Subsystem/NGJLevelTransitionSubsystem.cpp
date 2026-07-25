#include "Subsystem/NGJLevelTransitionSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"

namespace
{
	constexpr int32 FadeOverlayZOrder = 100000;
}

UNGJLevelTransitionSubsystem& UNGJLevelTransitionSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(
		WorldContextObject,
		EGetWorldErrorMode::Assert
	);
	check(World);

	UNGJLevelTransitionSubsystem* Subsystem =
		UGameInstance::GetSubsystem<UNGJLevelTransitionSubsystem>(World->GetGameInstance());
	check(Subsystem);
	return *Subsystem;
}

void UNGJLevelTransitionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(
		this,
		&ThisClass::HandlePostLoadMap
	);
}

void UNGJLevelTransitionSubsystem::Deinitialize()
{
	if (TransitionTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TransitionTickerHandle);
		TransitionTickerHandle.Reset();
	}

	if (PostLoadMapHandle.IsValid())
	{
		FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
		PostLoadMapHandle.Reset();
	}

	RemoveFadeOverlay();
	PendingLevel.Reset();
	PendingLevelName = NAME_None;
	TransitionState = ETransitionState::Idle;

	Super::Deinitialize();
}

bool UNGJLevelTransitionSubsystem::TransitionToLevel(
	const TSoftObjectPtr<UWorld>& Level,
	const float FadeOutDuration,
	const float FadeInDuration
)
{
	if (IsTransitioning() || Level.IsNull() || !AddFadeOverlay())
	{
		return false;
	}

	PendingLevel = Level;
	PendingLevelName = NAME_None;
	CurrentFadeOutDuration = FMath::Max(0.0f, FadeOutDuration);
	CurrentFadeInDuration = FMath::Max(0.0f, FadeInDuration);
	TransitionElapsed = 0.0f;
	TransitionState = ETransitionState::FadingOut;
	SetFadeOpacity(0.0f);

	TransitionTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &ThisClass::TickTransition)
	);
	return true;
}

bool UNGJLevelTransitionSubsystem::TransitionToLevel(
	const FName LevelName,
	const float FadeOutDuration,
	const float FadeInDuration
)
{
	if (IsTransitioning() || LevelName.IsNone() || !AddFadeOverlay())
	{
		return false;
	}

	PendingLevel.Reset();
	PendingLevelName = LevelName;
	CurrentFadeOutDuration = FMath::Max(0.0f, FadeOutDuration);
	CurrentFadeInDuration = FMath::Max(0.0f, FadeInDuration);
	TransitionElapsed = 0.0f;
	TransitionState = ETransitionState::FadingOut;
	SetFadeOpacity(0.0f);

	TransitionTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &ThisClass::TickTransition)
	);
	return true;
}

bool UNGJLevelTransitionSubsystem::IsTransitioning() const
{
	return TransitionState != ETransitionState::Idle;
}

bool UNGJLevelTransitionSubsystem::TickTransition(const float DeltaTime)
{
	switch (TransitionState)
	{
	case ETransitionState::FadingOut:
	{
		TransitionElapsed += DeltaTime;
		const float Progress = CurrentFadeOutDuration <= KINDA_SMALL_NUMBER
			? 1.0f
			: FMath::Clamp(TransitionElapsed / CurrentFadeOutDuration, 0.0f, 1.0f);
		SetFadeOpacity(FMath::SmoothStep(0.0f, 1.0f, Progress));

		if (Progress >= 1.0f)
		{
			// 검정 화면이 한 프레임 렌더링된 뒤 레벨 로딩을 시작합니다.
			TransitionState = ETransitionState::ReadyToLoad;
		}
		return true;
	}

	case ETransitionState::ReadyToLoad:
		TransitionState = ETransitionState::WaitingForLoad;
		if (!PendingLevel.IsNull())
		{
			UGameplayStatics::OpenLevelBySoftObjectPtr(GetGameInstance(), PendingLevel);
		}
		else
		{
			UGameplayStatics::OpenLevel(GetGameInstance(), PendingLevelName);
		}
		return true;

	case ETransitionState::WaitingForLoad:
		return true;

	case ETransitionState::FadingIn:
	{
		TransitionElapsed += DeltaTime;
		const float Progress = CurrentFadeInDuration <= KINDA_SMALL_NUMBER
			? 1.0f
			: FMath::Clamp(TransitionElapsed / CurrentFadeInDuration, 0.0f, 1.0f);
		SetFadeOpacity(1.0f - FMath::SmoothStep(0.0f, 1.0f, Progress));

		if (Progress >= 1.0f)
		{
			RemoveFadeOverlay();
			PendingLevel.Reset();
			PendingLevelName = NAME_None;
			TransitionState = ETransitionState::Idle;
			TransitionTickerHandle.Reset();
			return false;
		}
		return true;
	}

	default:
		TransitionTickerHandle.Reset();
		return false;
	}
}

void UNGJLevelTransitionSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (TransitionState != ETransitionState::WaitingForLoad
		|| !LoadedWorld
		|| LoadedWorld->GetGameInstance() != GetGameInstance())
	{
		return;
	}

	// 새 맵에서도 오버레이가 최상단에 있도록 다시 등록합니다.
	if (UGameViewportClient* ViewportClient = GetGameInstance()->GetGameViewportClient())
	{
		if (FadeImage.IsValid())
		{
			ViewportClient->RemoveViewportWidgetContent(FadeImage.ToSharedRef());
			ViewportClient->AddViewportWidgetContent(FadeImage.ToSharedRef(), FadeOverlayZOrder);
		}
	}

	SetFadeOpacity(1.0f);
	TransitionElapsed = 0.0f;
	TransitionState = ETransitionState::FadingIn;
}

bool UNGJLevelTransitionSubsystem::AddFadeOverlay()
{
	UGameInstance* GameInstance = GetGameInstance();
	UGameViewportClient* ViewportClient =
		GameInstance ? GameInstance->GetGameViewportClient() : nullptr;
	if (!ViewportClient)
	{
		UE_LOG(LogTemp, Error, TEXT("레벨 전환 Fade를 표시할 GameViewport가 없습니다."));
		return false;
	}

	if (!FadeImage.IsValid())
	{
		SAssignNew(FadeImage, SImage)
			.Image(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.ColorAndOpacity(FLinearColor::Transparent);
	}

	ViewportClient->AddViewportWidgetContent(FadeImage.ToSharedRef(), FadeOverlayZOrder);
	return true;
}

void UNGJLevelTransitionSubsystem::RemoveFadeOverlay()
{
	if (FadeImage.IsValid())
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UGameViewportClient* ViewportClient = GameInstance->GetGameViewportClient())
			{
				ViewportClient->RemoveViewportWidgetContent(FadeImage.ToSharedRef());
			}
		}
		FadeImage.Reset();
	}
}

void UNGJLevelTransitionSubsystem::SetFadeOpacity(const float Opacity)
{
	if (FadeImage.IsValid())
	{
		FadeImage->SetColorAndOpacity(
			FLinearColor(0.0f, 0.0f, 0.0f, FMath::Clamp(Opacity, 0.0f, 1.0f))
		);
	}
}
