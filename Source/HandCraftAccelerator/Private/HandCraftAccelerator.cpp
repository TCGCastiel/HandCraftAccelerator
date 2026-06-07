#include "HandCraftAccelerator.h"
#include "Patching/NativeHookManager.h"
#include "FGWorkBench.h"
#include "FGRecipe.h"
#include "FGInventoryComponent.h"
#include "FGCharacterPlayer.h"
#include "HCA_ModConfigStruct.h"

IMPLEMENT_GAME_MODULE( FHandCraftAcceleratorModule, HandCraftAccelerator )

// ---------------------------------------------------------------------------
// Per-workbench craft counter
// ---------------------------------------------------------------------------
static TMap<UFGWorkBench*, uint16> GCraftCount;

static uint16 GetProducedCount( UFGWorkBench* bench )
{
    uint16* found = GCraftCount.Find( bench );
    return found ? *found : 0;
}

// ---------------------------------------------------------------------------
// Module lifecycle
// ---------------------------------------------------------------------------
void FHandCraftAcceleratorModule::StartupModule()
{
#if !WITH_EDITOR

    // HOOK 1 — TickProducing
    SUBSCRIBE_METHOD( UFGWorkBench::TickProducing,
        []( auto& scope, UFGWorkBench* self, float dt )
        {
            scope.Cancel();

            // Read config values live every tick so changes take effect immediately
            FHCA_ModConfigStruct Config = FHCA_ModConfigStruct::GetActiveConfig( self );

            uint16 producedCount = GetProducedCount( self );

            float craftTimeMultiplier = 1.0f + producedCount * Config.SpeedupPerCraft;
            craftTimeMultiplier = FMath::Clamp( craftTimeMultiplier, 1.0f, Config.MaxSpeedMultiplier );

            float progress = ( dt / self->mRecipeDuration );
            progress *= self->mCurrentFatigue;
            progress *= craftTimeMultiplier;

            self->mCurrentManufacturingProgress += progress;

            if ( self->mCurrentManufacturingProgress >= 1.0f )
            {
                UFGInventoryComponent* inventory = self->mInventory;
                if ( !inventory && self->mPlayerWorkingAtBench )
                    inventory = self->mPlayerWorkingAtBench->GetInventory();

                if ( inventory )
                {
                    while ( self->mCurrentManufacturingProgress >= 1.0f
                            && self->CanProduce( self->mCurrentRecipe, inventory ) )
                    {
                        self->CraftComplete();
                        self->mCurrentManufacturingProgress -= 1.0f;
                        GCraftCount.FindOrAdd( self )++;
                    }

                    self->mCurrentManufacturingProgress = 0.0f;
                }
            }
        });

    // HOOK 2 — SetRecipe
    SUBSCRIBE_METHOD( UFGWorkBench::SetRecipe,
        []( auto& scope, UFGWorkBench* self, TSubclassOf<UFGRecipe> recipe )
        {
            GCraftCount.Remove( self );
            scope( self, recipe );
        });

    // HOOK 3 — SetWorkBenchUser
    SUBSCRIBE_METHOD( UFGWorkBench::SetWorkBenchUser,
        []( auto& scope, UFGWorkBench* self, AFGCharacterPlayer* player )
        {
            GCraftCount.Remove( self );
            scope( self, player );
        });

#endif // !WITH_EDITOR
}

void FHandCraftAcceleratorModule::ShutdownModule()
{
    GCraftCount.Empty();
}