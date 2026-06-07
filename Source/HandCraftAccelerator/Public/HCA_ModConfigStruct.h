#pragma once
#include "CoreMinimal.h"
#include "Configuration/ConfigManager.h"
#include "Engine/Engine.h"
#include "HCA_ModConfigStruct.generated.h"

/* Struct generated from Mod Configuration Asset '/HandCraftAccelerator/HCA_ModConfig' */
USTRUCT(BlueprintType)
struct FHCA_ModConfigStruct {
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadWrite)
    float SpeedupPerCraft{};

    UPROPERTY(BlueprintReadWrite)
    float MaxSpeedMultiplier{};

    /* Retrieves active configuration value and returns object of this struct containing it */
    static FHCA_ModConfigStruct GetActiveConfig(UObject* WorldContext) {
        FHCA_ModConfigStruct ConfigStruct{};
        FConfigId ConfigId{"HandCraftAccelerator", ""};
        if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull)) {
            UConfigManager* ConfigManager = World->GetGameInstance()->GetSubsystem<UConfigManager>();
            ConfigManager->FillConfigurationStruct(ConfigId, FDynamicStructInfo{FHCA_ModConfigStruct::StaticStruct(), &ConfigStruct});
        }
        return ConfigStruct;
    }
};

