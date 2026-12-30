#pragma once
#include "CoreMinimal.h"
#include "Configuration/ModConfiguration.h"
#include "FGBuildCategory.h"
#include "FGBuildSubCategory.h"
#include "FGRecipe.h"
#include "FGSchematic.h"
#include "Module/GameInstanceModule.h"
#include "Module/GameWorldModule.h"
#include "Resources/FGBuildingDescriptor.h"
#include "Subsystem/ModSubsystem.h"
#include "Unlocks/FGUnlockRecipe.h"
#include "Hyperstorage.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogHyperstorage, Log, All);

/** Build menu entry; one child per container. Filled in at startup (SetUp in Hyperstorage.cpp). */
UCLASS(Abstract)
class HYPERSTORAGE_API UHyperstorageDescriptor : public UFGBuildingDescriptor
{
    GENERATED_BODY()
  public:
    /** Named as the container, and placed Order after the game's own (VanillaDescriptor) in the build menu. */
    void Setup(TSubclassOf<class AFGBuildable> Buildable, UClass *VanillaDescriptor, UTexture2D *Small, UTexture2D *Big, float Order);
    /** Into the Hyper tab, or back to the game's, in our own sections in both. */
    void Place(bool bInTab);
    const UClass *GetBeside() const { return Beside; }

  private:
    const UClass *Beside = nullptr; // the game's descriptor, kept loaded by SetUp
};

/** The shared "Hyper" build menu tab. The other Hyper mods define the same one; all use the first one loaded, ours last. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageHyperCategory : public UFGBuildCategory
{
    GENERATED_BODY()
  public:
    UHyperstorageHyperCategory();
};

/** The containers' section: after the game's Storage, or in the Hyper tab. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageSubCategory : public UFGBuildSubCategory
{
    GENERATED_BODY()
  public:
    UHyperstorageSubCategory();
    /** This section and the tanks' into their Hyper tab order, or after Vanilla. */
    static void Place(bool bInTab, TSubclassOf<UFGCategory> Vanilla);
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankSubCategory : public UHyperstorageSubCategory
{
    GENERATED_BODY()
  public:
    UHyperstorageTankSubCategory();
};

/** Client-side preferences (pause menu > Mods): where the build menu shows ours. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageConfig : public UModConfiguration
{
    GENERATED_BODY()
  public:
    UHyperstorageConfig();
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageHalfDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageStandardDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTallDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageDoubleDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageVaultDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageSplitterDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageCollectorDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageSiloDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankSmallDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankLargeDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankSiloDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankMultiDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankOilDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankFuelDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankWaterDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankGasDescriptor : public UHyperstorageDescriptor
{
    GENERATED_BODY()
};

UCLASS(Abstract)
class HYPERSTORAGE_API UHyperstorageRecipe : public UFGRecipe
{
    GENERATED_BODY()
  public:
    UHyperstorageRecipe();
    void Setup(TSubclassOf<UFGItemDescriptor> Descriptor, const TArray<FItemAmount> &Cost)
    {
        mProduct = {FItemAmount(Descriptor, 1)};
        mIngredients = Cost;
    }
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageHalfRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageStandardRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTallRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageDoubleRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageVaultRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageSplitterRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageCollectorRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageSiloRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankSmallRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankLargeRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankSiloRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankMultiRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankOilRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankFuelRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankWaterRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankGasRecipe : public UHyperstorageRecipe
{
    GENERATED_BODY()
};

UCLASS()
class HYPERSTORAGE_API UHyperstorageContainerUnlock : public UFGUnlockRecipe
{
    GENERATED_BODY()
  public:
    UHyperstorageContainerUnlock()
    {
        mRecipes = {UHyperstorageHalfRecipe::StaticClass(), UHyperstorageStandardRecipe::StaticClass(), UHyperstorageTallRecipe::StaticClass(), UHyperstorageDoubleRecipe::StaticClass(), UHyperstorageVaultRecipe::StaticClass(), UHyperstorageSplitterRecipe::StaticClass(), UHyperstorageCollectorRecipe::StaticClass(), UHyperstorageSiloRecipe::StaticClass()};
    }
};
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankUnlock : public UFGUnlockRecipe
{
    GENERATED_BODY()
  public:
    UHyperstorageTankUnlock()
    {
        mRecipes = {UHyperstorageTankSmallRecipe::StaticClass(), UHyperstorageTankLargeRecipe::StaticClass(), UHyperstorageTankSiloRecipe::StaticClass(), UHyperstorageTankMultiRecipe::StaticClass(), UHyperstorageTankOilRecipe::StaticClass(), UHyperstorageTankFuelRecipe::StaticClass(), UHyperstorageTankWaterRecipe::StaticClass(), UHyperstorageTankGasRecipe::StaticClass()};
    }
};
/** All of them. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageUnlock : public UFGUnlockRecipe
{
    GENERATED_BODY()
  public:
    UHyperstorageUnlock()
    {
        mRecipes = GetDefault<UHyperstorageContainerUnlock>()->GetRecipesToUnlock();
        mRecipes.Append(GetDefault<UHyperstorageTankUnlock>()->GetRecipesToUnlock());
    }
};

/** Up to 0.4.2 every save was given this one, with everything in it. No longer given, but saves that have it keep it all. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageSchematic : public UFGSchematic
{
    GENERATED_BODY()
  public:
    UHyperstorageSchematic();
};

/** The containers, once the game's Industrial Storage Container is unlocked. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageContainerSchematic : public UFGSchematic
{
    GENERATED_BODY()
  public:
    UHyperstorageContainerSchematic();
};
/** The tanks, once the game's Industrial Fluid Buffer is. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankSchematic : public UFGSchematic
{
    GENERATED_BODY()
  public:
    UHyperstorageTankSchematic();
};

/** Server: unlocks ours with the game's own. */
UCLASS()
class HYPERSTORAGE_API AHyperstorageSubsystem : public AModSubsystem
{
    GENERATED_BODY()
  public:
    AHyperstorageSubsystem();
    virtual void BeginPlay() override;

  private:
    void Unlock();
    FTimerHandle Checking;
};

UCLASS()
class HYPERSTORAGE_API UHyperstorageGameInstanceModule : public UGameInstanceModule
{
    GENERATED_BODY()
  public:
    UHyperstorageGameInstanceModule();
    virtual void DispatchLifecycleEvent(ELifecyclePhase Phase) override;

  private:
    /** Applies the "Show in the Hyper build menu tab" setting; bound to its change so the build menu follows at once. */
    UFUNCTION()
    void PlaceInMenu();
};

UCLASS()
class HYPERSTORAGE_API UHyperstorageWorldModule : public UGameWorldModule
{
    GENERATED_BODY()
  public:
    UHyperstorageWorldModule();
};
