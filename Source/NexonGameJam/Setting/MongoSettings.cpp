#include "MongoSettings.h"

FName UMongoSettings::GetCategoryName() const
{
	return TEXT("Game");
}

FName UMongoSettings::GetSectionName() const
{
	return TEXT("MongoDB");
}
