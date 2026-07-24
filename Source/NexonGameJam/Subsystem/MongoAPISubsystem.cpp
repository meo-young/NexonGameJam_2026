#include "MongoAPISubsystem.h"
#include "Async/Async.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "Setting/MongoSettings.h"

THIRD_PARTY_INCLUDES_START
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/types.hpp>
#include <mongocxx/client.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/uri.hpp>
THIRD_PARTY_INCLUDES_END

namespace
{
	mongocxx::instance& GetMongoDriverInstance()
	{
		static mongocxx::instance Instance;
		return Instance;
	}

	bool NormalizeClusterAddress(FString& ClusterAddress)
	{
		ClusterAddress = ClusterAddress.TrimStartAndEnd();
		ClusterAddress.RemoveFromStart(TEXT("mongodb+srv://"), ESearchCase::IgnoreCase);
		ClusterAddress.RemoveFromEnd(TEXT("/"));

		FString Host;
		FString Port;

		if (ClusterAddress.Split(
			TEXT(":"),
			&Host,
			&Port,
			ESearchCase::CaseSensitive,
			ESearchDir::FromEnd
		) && Port.IsNumeric())
		{
			ClusterAddress = Host;
		}

		return
			!ClusterAddress.IsEmpty() &&
			!ClusterAddress.Contains(TEXT("://")) &&
			!ClusterAddress.Contains(TEXT(":")) &&
			!ClusterAddress.Contains(TEXT("/")) &&
			!ClusterAddress.Contains(TEXT("?")) &&
			!ClusterAddress.Contains(TEXT("@")) &&
			!ClusterAddress.Contains(TEXT(" "));
	}

	bool TryBuildConnectionSettings(
		FString& OutConnectionUri,
		FString& OutDatabaseName,
		FString& OutCollectionName,
		FString& OutErrorMessage
	)
	{
		const UMongoSettings* Settings = GetDefault<UMongoSettings>();
		const FString Username = Settings->Username.TrimStartAndEnd();
		const FString Password = Settings->Password;
		FString ClusterAddress = Settings->ClusterAddress;

		OutDatabaseName = Settings->DatabaseName.TrimStartAndEnd();
		OutCollectionName = Settings->CollectionName.TrimStartAndEnd();

		if (Username.IsEmpty() || Password.IsEmpty())
		{
			OutErrorMessage = TEXT("Project Settings에 MongoDB 아이디 또는 비밀번호가 없습니다.");
			return false;
		}

		if (!NormalizeClusterAddress(ClusterAddress))
		{
			OutErrorMessage =
				TEXT("MongoDB 클러스터 주소 형식이 올바르지 않습니다. 예: cluster0.abcde.mongodb.net");
			return false;
		}

		if (OutDatabaseName.IsEmpty() || OutCollectionName.IsEmpty())
		{
			OutErrorMessage = TEXT("MongoDB 데이터베이스 또는 컬렉션 이름이 비어 있습니다.");
			return false;
		}

		const FString EncodedUsername = FGenericPlatformHttp::UrlEncode(Username);
		const FString EncodedPassword = FGenericPlatformHttp::UrlEncode(Password);

		OutConnectionUri = FString::Printf(
			TEXT("mongodb+srv://%s:%s@%s/?retryWrites=true&w=majority"),
			*EncodedUsername,
			*EncodedPassword,
			*ClusterAddress
		);

		return true;
	}
}

UMongoAPISubsystem& UMongoAPISubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
	check(World);
	UMongoAPISubsystem* Subsystem = UGameInstance::GetSubsystem<UMongoAPISubsystem>(World->GetGameInstance());
	check(Subsystem);
	return *Subsystem;
}

void UMongoAPISubsystem::SaveData()
{
	FString ConnectionUri;
	FString DatabaseName;
	FString CollectionName;
	FString SettingsError;

	if (!TryBuildConnectionSettings(
		ConnectionUri,
		DatabaseName,
		CollectionName,
		SettingsError
	))
	{
		OnRequestFailed.Broadcast(0, SettingsError);
		return;
	}

	const TWeakObjectPtr<UMongoAPISubsystem> WeakThis(this);

	Async(
		EAsyncExecution::ThreadPool,
		[WeakThis, ConnectionUri, DatabaseName, CollectionName]()
		{
			bool bSaved = false;
			FString ErrorMessage;

			try
			{
				GetMongoDriverInstance();

				const std::string ConnectionUriUtf8 = TCHAR_TO_UTF8(*ConnectionUri);
				const std::string DatabaseNameUtf8 = TCHAR_TO_UTF8(*DatabaseName);
				const std::string CollectionNameUtf8 = TCHAR_TO_UTF8(*CollectionName);

				mongocxx::client Client{mongocxx::uri{ConnectionUriUtf8}};
				mongocxx::collection Collection =
					Client[DatabaseNameUtf8][CollectionNameUtf8];

				const auto Document = bsoncxx::builder::basic::make_document(
					bsoncxx::builder::basic::kvp("value", 1)
				);

				bSaved = Collection.insert_one(Document.view()).has_value();

				if (!bSaved)
				{
					ErrorMessage = TEXT("MongoDB가 저장 결과를 반환하지 않았습니다.");
				}
			}
			catch (const std::exception& Exception)
			{
				ErrorMessage = UTF8_TO_TCHAR(Exception.what());
			}

			AsyncTask(
				ENamedThreads::GameThread,
				[WeakThis, bSaved, ErrorMessage]()
				{
					if (!WeakThis.IsValid())
					{
						return;
					}

					if (bSaved)
					{
						WeakThis->OnDataSaved.Broadcast(TEXT("숫자 1 저장 완료"));
						return;
					}

					WeakThis->OnRequestFailed.Broadcast(0, ErrorMessage);
				}
			);
		}
	);
}

void UMongoAPISubsystem::LoadAllData()
{
	FString ConnectionUri;
	FString DatabaseName;
	FString CollectionName;
	FString SettingsError;

	if (!TryBuildConnectionSettings(
		ConnectionUri,
		DatabaseName,
		CollectionName,
		SettingsError
	))
	{
		OnRequestFailed.Broadcast(0, SettingsError);
		return;
	}

	const TWeakObjectPtr<UMongoAPISubsystem> WeakThis(this);

	Async(
		EAsyncExecution::ThreadPool,
		[WeakThis, ConnectionUri, DatabaseName, CollectionName]()
		{
			bool bLoaded = false;
			TArray<int32> Numbers;
			FString ErrorMessage;

			try
			{
				GetMongoDriverInstance();

				const std::string ConnectionUriUtf8 = TCHAR_TO_UTF8(*ConnectionUri);
				const std::string DatabaseNameUtf8 = TCHAR_TO_UTF8(*DatabaseName);
				const std::string CollectionNameUtf8 = TCHAR_TO_UTF8(*CollectionName);

				mongocxx::client Client{mongocxx::uri{ConnectionUriUtf8}};
				mongocxx::collection Collection =
					Client[DatabaseNameUtf8][CollectionNameUtf8];

				const auto EmptyFilter = bsoncxx::builder::basic::make_document();
				mongocxx::cursor Cursor = Collection.find(EmptyFilter.view());

				for (const bsoncxx::document::view Document : Cursor)
				{
					const bsoncxx::document::element ValueElement = Document["value"];

					if (!ValueElement)
					{
						continue;
					}

					switch (ValueElement.type())
					{
					case bsoncxx::type::k_int32:
						Numbers.Add(ValueElement.get_int32().value);
						break;

					case bsoncxx::type::k_int64:
						Numbers.Add(static_cast<int32>(FMath::Clamp<int64>(
							ValueElement.get_int64().value,
							MIN_int32,
							MAX_int32
						)));
						break;

					case bsoncxx::type::k_double:
						Numbers.Add(FMath::RoundToInt(ValueElement.get_double().value));
						break;

					default:
						break;
					}
				}

				bLoaded = true;
			}
			catch (const std::exception& Exception)
			{
				ErrorMessage = UTF8_TO_TCHAR(Exception.what());
			}

			AsyncTask(
				ENamedThreads::GameThread,
				[WeakThis, bLoaded, Numbers = MoveTemp(Numbers), ErrorMessage]() mutable
				{
					if (!WeakThis.IsValid())
					{
						return;
					}

					if (bLoaded)
					{
						WeakThis->OnDataLoaded.Broadcast(Numbers);
						return;
					}

					WeakThis->OnRequestFailed.Broadcast(0, ErrorMessage);
				}
			);
		}
	);
}
