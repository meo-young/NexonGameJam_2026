#include "NGJAfterImage.h"
#include "PaperFlipbookComponent.h"
#include "PaperZDAnimationComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	static const FName OpacityParameterName(TEXT("Opacity"));
}

ANGJAfterImage::ANGJAfterImage()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	FlipbookComponent = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("FlipbookComponent"));
	SetRootComponent(FlipbookComponent);
	FlipbookComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ANGJAfterImage::InitializeFromAnimationComponent(UPaperZDAnimationComponent* SourceAnimationComponent)
{
	UPaperFlipbookComponent* SourceFlipbook = SourceAnimationComponent ? Cast<UPaperFlipbookComponent>(SourceAnimationComponent->GetRenderComponent()) : nullptr;
	if (!SourceFlipbook)
	{
		return;
	}

	// 위치/회전/스케일까지 원본 렌더 컴포넌트와 동일하게 맞춥니다.
	SetActorTransform(SourceFlipbook->GetComponentTransform());

	// 현재 포즈(플립북 + 재생 프레임)를 그대로 복제하고 정지시킵니다.
	FlipbookComponent->SetPlaybackPositionInFrames(SourceFlipbook->GetPlaybackPositionInFrames(), false);
	FlipbookComponent->Stop();

	if (AfterImageMaterial && !DynamicMaterial)
	{
		DynamicMaterial = UMaterialInstanceDynamic::Create(AfterImageMaterial, this);
		FlipbookComponent->SetMaterial(0, DynamicMaterial);
	}

	Activate();
}

void ANGJAfterImage::Activate()
{
	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
	ElapsedTime = 0.0f;

	if (DynamicMaterial)
	{
		DynamicMaterial->SetScalarParameterValue(OpacityParameterName, 1.0f);
	}
}

void ANGJAfterImage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedTime += DeltaSeconds;

	if (FadeDuration <= 0.0f || ElapsedTime >= FadeDuration)
	{
		// 재사용을 위해 파괴하지 않고 숨기기만 합니다.
		SetActorHiddenInGame(true);
		SetActorTickEnabled(false);
		return;
	}

	if (DynamicMaterial)
	{
		const float Opacity = 1.0f - (ElapsedTime / FadeDuration);
		DynamicMaterial->SetScalarParameterValue(OpacityParameterName, Opacity);
	}
}