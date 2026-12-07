#include "HW2BuildCommandlet.h"
#include "HW2BehaviorBuilder.h"
#include "HW2WorldBuilder.h"
#include "HW3Materials.h"
#include "Misc/Parse.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"

UHW2BuildCommandlet::UHW2BuildCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

int32 UHW2BuildCommandlet::Main(const FString& Params)
{
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().SearchAllAssets(true);
    const bool bNight = FParse::Param(*Params, TEXT("Night"));
    UMaterial* Ghost = nullptr;
    UMaterial* Fire = nullptr;
    if ((bNight && !BuildHW3Materials(Ghost, Fire)) || !BuildHW2BehaviorAssets(bNight) || !BuildHW2World(Ghost, Fire))
    {
        UE_LOG(LogTemp, Error, TEXT("Courtyard asset generation failed."));
        return 1;
    }
    UE_LOG(LogTemp, Display, TEXT("Courtyard assets saved."));
    return 0;
}
