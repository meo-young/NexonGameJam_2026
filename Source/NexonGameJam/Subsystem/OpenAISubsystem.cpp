#include "OpenAISubsystem.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Setting/OpenAISettings.h"

namespace
{
    bool ExtractResponseText(
        const TSharedPtr<FJsonObject>& Root,
        FString& OutText)
    {
        if (!Root.IsValid())
        {
            return false;
        }

        const TArray<TSharedPtr<FJsonValue>>* OutputArray = nullptr;

        if (!Root->TryGetArrayField(TEXT("output"), OutputArray))
        {
            return false;
        }

        for (const TSharedPtr<FJsonValue>& OutputValue : *OutputArray)
        {
            const TSharedPtr<FJsonObject> OutputObject =
                OutputValue->AsObject();

            if (!OutputObject.IsValid())
            {
                continue;
            }

            const TArray<TSharedPtr<FJsonValue>>* ContentArray = nullptr;

            if (!OutputObject->TryGetArrayField(
                    TEXT("content"),
                    ContentArray))
            {
                continue;
            }

            for (const TSharedPtr<FJsonValue>& ContentValue : *ContentArray)
            {
                const TSharedPtr<FJsonObject> ContentObject =
                    ContentValue->AsObject();

                if (ContentObject.IsValid() &&
                    ContentObject->TryGetStringField(
                        TEXT("text"),
                        OutText))
                {
                    return true;
                }
            }
        }

        return false;
    }
}

UOpenAISubsystem& UOpenAISubsystem::Get(const UObject* WorldContextObject)
{
    UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
    check(World);
    UOpenAISubsystem* Router = UGameInstance::GetSubsystem<UOpenAISubsystem>(World->GetGameInstance());
    check(Router);
    return *Router;
}

void UOpenAISubsystem::SendPrompt(const FString& Prompt)
{
    SendPromptInternal(Prompt, FString());
}

void UOpenAISubsystem::SendPromptWithInstructions(
    const FString& Prompt,
    const FString& AdditionalInstructions)
{
    SendPromptInternal(Prompt, AdditionalInstructions);
}

void UOpenAISubsystem::SendPromptInternal(
    const FString& Prompt,
    const FString& AdditionalInstructions)
{
    if (Prompt.TrimStartAndEnd().IsEmpty())
    {
        OnRequestFailed.Broadcast(0, TEXT("Prompt가 비어 있습니다."));
        return;
    }

    const UOpenAISettings* Settings = GetDefault<UOpenAISettings>();

    if (Settings->ApiKey.IsEmpty())
    {
        OnRequestFailed.Broadcast(0, TEXT("Project Settings에 OpenAI API Key가 없습니다."));
        return;
    }

    const FString ApiKey = Settings->ApiKey;

    TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();

    FString CombinedInstructions = Settings->Instructions.TrimStartAndEnd();
    const FString TrimmedAdditionalInstructions =
        AdditionalInstructions.TrimStartAndEnd();
    if (!TrimmedAdditionalInstructions.IsEmpty())
    {
        if (!CombinedInstructions.IsEmpty())
        {
            CombinedInstructions += TEXT("\n\n");
        }
        CombinedInstructions += TEXT("[현재 캐릭터의 성격과 말투]\n");
        CombinedInstructions += TrimmedAdditionalInstructions;
    }

    Payload->SetStringField(TEXT("model"), Settings->Model);
    Payload->SetStringField(TEXT("instructions"), CombinedInstructions);
    Payload->SetStringField(TEXT("input"), Prompt);
    Payload->SetNumberField(TEXT("max_output_tokens"), MaxOutputTokens);

    if (bKeepConversation && !PreviousResponseId.IsEmpty())
    {
        Payload->SetStringField(TEXT("previous_response_id"), PreviousResponseId);
    }

    FString RequestBody;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&RequestBody);

    FJsonSerializer::Serialize(Payload, Writer);

    const TSharedRef<IHttpRequest> Request = FHttpModule::Get().CreateRequest();

    Request->SetURL(TEXT("https://api.openai.com/v1/responses"));
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *ApiKey));
    Request->SetContentAsString(RequestBody);
    Request->SetTimeout(60.0f);

    const TWeakObjectPtr<UOpenAISubsystem> WeakThis(this);

    Request->OnProcessRequestComplete().BindLambda(
        [WeakThis](
            FHttpRequestPtr,
            FHttpResponsePtr HttpResponse,
            bool bSucceeded)
        {
            if (!WeakThis.IsValid())
            {
                return;
            }

            const int32 StatusCode = HttpResponse.IsValid()? HttpResponse->GetResponseCode() : 0;

            const FString ResponseBody = HttpResponse.IsValid() ? HttpResponse->GetContentAsString() : TEXT("HTTP 응답이 없습니다.");

            if (!bSucceeded || !HttpResponse.IsValid() || StatusCode < 200 || StatusCode >= 300)
            {
                WeakThis->OnRequestFailed.Broadcast(StatusCode, ResponseBody);
                return;
            }

            TSharedPtr<FJsonObject> RootObject;
            const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseBody);

            if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
            {
                WeakThis->OnRequestFailed.Broadcast(StatusCode, TEXT("응답 JSON 해석에 실패했습니다."));
                return;
            }

            if (WeakThis->bKeepConversation)
            {
                FString ResponseId;

                if (RootObject->TryGetStringField(TEXT("id"), ResponseId))
                {
                    WeakThis->PreviousResponseId = ResponseId;
                }
            }

            FString ResponseText;

            if (!ExtractResponseText(RootObject, ResponseText))
            {
                WeakThis->OnRequestFailed.Broadcast(StatusCode, TEXT("응답에서 output_text를 찾지 못했습니다."));
                return;
            }

            WeakThis->OnResponseReceived.Broadcast(ResponseText);
        });

    Request->ProcessRequest();
}

void UOpenAISubsystem::ResetConversation()
{
    PreviousResponseId.Reset();
}
