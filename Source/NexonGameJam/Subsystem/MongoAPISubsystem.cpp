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
#include <mongocxx/options/find.hpp>
#include <mongocxx/options/update.hpp>
#include <mongocxx/uri.hpp>
#include <stdexcept>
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
		FString& OutErrorMessage,
		const bool bUseRankCollection = false
	)
	{
		const UMongoSettings* Settings = GetDefault<UMongoSettings>();
		const FString Username = Settings->Username.TrimStartAndEnd();
		const FString Password = Settings->Password;
		FString ClusterAddress = Settings->ClusterAddress;

		OutDatabaseName = Settings->DatabaseName.TrimStartAndEnd();
		OutCollectionName = (
			bUseRankCollection
				? Settings->RankCollectionName
				: Settings->CollectionName
		).TrimStartAndEnd();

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

	bool TryReadInt32(const bsoncxx::document::element& Element, int32& OutValue)
	{
		if (!Element)
		{
			return false;
		}

		switch (Element.type())
		{
		case bsoncxx::type::k_int32:
			OutValue = Element.get_int32().value;
			return true;

		case bsoncxx::type::k_int64:
			OutValue = static_cast<int32>(FMath::Clamp<int64>(
				Element.get_int64().value,
				MIN_int32,
				MAX_int32
			));
			return true;

		case bsoncxx::type::k_double:
			OutValue = FMath::RoundToInt(Element.get_double().value);
			return true;

		default:
			return false;
		}
	}

	bool TryReadString(const bsoncxx::document::element& Element, FString& OutValue)
	{
		if (!Element || Element.type() != bsoncxx::type::k_string)
		{
			return false;
		}

		const bsoncxx::stdx::string_view Utf8View = Element.get_string().value;
		const std::string Utf8Value(Utf8View.data(), Utf8View.size());
		OutValue = UTF8_TO_TCHAR(Utf8Value.c_str());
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

void UMongoAPISubsystem::LoadRankData(
	const FString& CurrentPlayerName,
	const int32 CurrentPlayerScore,
	const int32 MaxRankCount,
	const int32 StageIndex
)
{
	RequestRankData(
		CurrentPlayerName,
		CurrentPlayerScore,
		MaxRankCount,
		StageIndex,
		false
	);
}

void UMongoAPISubsystem::SubmitRankData(
	const FString& CurrentPlayerName,
	const int32 CurrentPlayerScore,
	const int32 MaxRankCount,
	const int32 StageIndex
)
{
	RequestRankData(
		CurrentPlayerName,
		CurrentPlayerScore,
		MaxRankCount,
		StageIndex,
		true
	);
}

void UMongoAPISubsystem::CheckPlayerNameAvailability(const FString& PlayerName)
{
	const FString SafePlayerName = PlayerName.TrimStartAndEnd();
	if (SafePlayerName.IsEmpty())
	{
		OnPlayerNameChecked.Broadcast(false);
		return;
	}

	FString ConnectionUri;
	FString DatabaseName;
	FString CollectionName;
	FString SettingsError;

	if (!TryBuildConnectionSettings(
		ConnectionUri,
		DatabaseName,
		CollectionName,
		SettingsError,
		true
	))
	{
		OnRequestFailed.Broadcast(0, SettingsError);
		return;
	}

	const TWeakObjectPtr<UMongoAPISubsystem> WeakThis(this);
	Async(
		EAsyncExecution::ThreadPool,
		[
			WeakThis,
			ConnectionUri,
			DatabaseName,
			CollectionName,
			SafePlayerName
		]()
		{
			bool bSucceeded = false;
			bool bAvailable = false;
			FString ErrorMessage;

			try
			{
				GetMongoDriverInstance();

				const std::string ConnectionUriUtf8 = TCHAR_TO_UTF8(*ConnectionUri);
				const std::string DatabaseNameUtf8 = TCHAR_TO_UTF8(*DatabaseName);
				const std::string CollectionNameUtf8 = TCHAR_TO_UTF8(*CollectionName);
				const std::string PlayerNameUtf8 = TCHAR_TO_UTF8(*SafePlayerName);

				mongocxx::client Client{mongocxx::uri{ConnectionUriUtf8}};
				mongocxx::collection Collection =
					Client[DatabaseNameUtf8][CollectionNameUtf8];
				const auto PlayerFilter =
					bsoncxx::builder::basic::make_document(
						bsoncxx::builder::basic::kvp(
							"playerName",
							PlayerNameUtf8
						)
					);

				bAvailable =
					Collection.count_documents(PlayerFilter.view()) == 0;
				bSucceeded = true;
			}
			catch (const std::exception& Exception)
			{
				ErrorMessage = UTF8_TO_TCHAR(Exception.what());
			}

			AsyncTask(
				ENamedThreads::GameThread,
				[
					WeakThis,
					bSucceeded,
					bAvailable,
					ErrorMessage
				]()
				{
					if (!WeakThis.IsValid())
					{
						return;
					}

					if (bSucceeded)
					{
						WeakThis->OnPlayerNameChecked.Broadcast(bAvailable);
						return;
					}

					WeakThis->OnRequestFailed.Broadcast(0, ErrorMessage);
				}
			);
		}
	);
}

void UMongoAPISubsystem::RequestRankData(
	const FString& CurrentPlayerName,
	const int32 CurrentPlayerScore,
	const int32 MaxRankCount,
	const int32 StageIndex,
	const bool bSaveCurrentPlayer
)
{
	FString ConnectionUri;
	FString DatabaseName;
	FString CollectionName;
	FString SettingsError;

	if (!TryBuildConnectionSettings(
		ConnectionUri,
		DatabaseName,
		CollectionName,
		SettingsError,
		true
	))
	{
		OnRequestFailed.Broadcast(0, SettingsError);
		return;
	}

	const int32 SafeMaxRankCount = FMath::Clamp(MaxRankCount, 1, 100);
	const int32 SafeStageIndex = FMath::Max(0, StageIndex);
	const FString SafePlayerName = CurrentPlayerName.TrimStartAndEnd().IsEmpty()
		? TEXT("플레이어")
		: CurrentPlayerName.TrimStartAndEnd();
	const TWeakObjectPtr<UMongoAPISubsystem> WeakThis(this);

	Async(
		EAsyncExecution::ThreadPool,
		[
			WeakThis,
			ConnectionUri,
			DatabaseName,
			CollectionName,
			SafePlayerName,
			CurrentPlayerScore,
			SafeMaxRankCount,
			SafeStageIndex,
			bSaveCurrentPlayer
		]()
		{
			bool bLoaded = false;
			TArray<FNGJRankData> Rankings;
			FNGJRankData PlayerRank;
			FString ErrorMessage;

			PlayerRank.PlayerName = SafePlayerName;
			PlayerRank.Score = CurrentPlayerScore;
			PlayerRank.StageIndex = SafeStageIndex;

			try
			{
				GetMongoDriverInstance();

				const std::string ConnectionUriUtf8 = TCHAR_TO_UTF8(*ConnectionUri);
				const std::string DatabaseNameUtf8 = TCHAR_TO_UTF8(*DatabaseName);
				const std::string CollectionNameUtf8 = TCHAR_TO_UTF8(*CollectionName);

				mongocxx::client Client{mongocxx::uri{ConnectionUriUtf8}};
				mongocxx::collection Collection =
					Client[DatabaseNameUtf8][CollectionNameUtf8];

				int32 EffectivePlayerScore = CurrentPlayerScore;
				if (bSaveCurrentPlayer)
				{
					const std::string PlayerNameUtf8 =
						TCHAR_TO_UTF8(*SafePlayerName);
					const auto PlayerFilter =
						bsoncxx::builder::basic::make_document(
							bsoncxx::builder::basic::kvp(
								"playerName",
								PlayerNameUtf8
							),
							bsoncxx::builder::basic::kvp(
								"stageIndex",
								SafeStageIndex
							)
						);
					const auto BestScoreUpdate =
						bsoncxx::builder::basic::make_document(
							bsoncxx::builder::basic::kvp(
								"$max",
								bsoncxx::builder::basic::make_document(
									bsoncxx::builder::basic::kvp(
										"score",
										CurrentPlayerScore
									)
								)
							)
						);
					mongocxx::options::update UpdateOptions;
					UpdateOptions.upsert(true);

					const auto UpdateResult = Collection.update_one(
						PlayerFilter.view(),
						BestScoreUpdate.view(),
						UpdateOptions
					);
					if (!UpdateResult)
					{
						throw std::runtime_error(
							"MongoDB rank save returned no result."
						);
					}

					const auto SavedPlayerDocument =
						Collection.find_one(PlayerFilter.view());
					if (SavedPlayerDocument)
					{
						TryReadInt32(
							SavedPlayerDocument->view()["score"],
							EffectivePlayerScore
						);
					}
				}

				PlayerRank.Score = EffectivePlayerScore;

				mongocxx::options::find FindOptions;
				FindOptions.sort(
					bsoncxx::builder::basic::make_document(
						bsoncxx::builder::basic::kvp("score", -1)
					)
				);
				FindOptions.limit(SafeMaxRankCount);

				const auto StageFilter = bsoncxx::builder::basic::make_document(
					bsoncxx::builder::basic::kvp(
						"stageIndex",
						SafeStageIndex
					)
				);
				mongocxx::cursor Cursor = Collection.find(
					StageFilter.view(),
					FindOptions
				);

				int32 DisplayRank = 1;
				for (const bsoncxx::document::view Document : Cursor)
				{
					FString PlayerName;
					int32 Score = 0;

					if (!TryReadString(Document["playerName"], PlayerName)
						|| !TryReadInt32(Document["score"], Score))
					{
						continue;
					}

					FNGJRankData& RankData = Rankings.AddDefaulted_GetRef();
					RankData.Rank = DisplayRank++;
					RankData.PlayerName = MoveTemp(PlayerName);
					RankData.Score = Score;
					RankData.StageIndex = SafeStageIndex;
				}

				const auto BetterScoreFilter = bsoncxx::builder::basic::make_document(
					bsoncxx::builder::basic::kvp(
						"stageIndex",
						SafeStageIndex
					),
					bsoncxx::builder::basic::kvp(
						"score",
						bsoncxx::builder::basic::make_document(
							bsoncxx::builder::basic::kvp(
								"$gt",
								EffectivePlayerScore
							)
						)
					)
				);
				const int64 BetterScoreCount =
					Collection.count_documents(BetterScoreFilter.view());
				PlayerRank.Rank = static_cast<int32>(FMath::Clamp<int64>(
					BetterScoreCount + 1,
					1,
					MAX_int32
				));

				bLoaded = true;
			}
			catch (const std::exception& Exception)
			{
				ErrorMessage = UTF8_TO_TCHAR(Exception.what());
			}

			AsyncTask(
				ENamedThreads::GameThread,
				[
					WeakThis,
					bLoaded,
					Rankings = MoveTemp(Rankings),
					PlayerRank = MoveTemp(PlayerRank),
					ErrorMessage
				]() mutable
				{
					if (!WeakThis.IsValid())
					{
						return;
					}

					if (bLoaded)
					{
						WeakThis->OnRankDataLoaded.Broadcast(Rankings, PlayerRank);
						return;
					}

					WeakThis->OnRequestFailed.Broadcast(0, ErrorMessage);
				}
			);
		}
	);
}
