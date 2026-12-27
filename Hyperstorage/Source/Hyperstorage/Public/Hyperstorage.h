#pragma once
#include "CoreMinimal.h"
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
    /** Named as the container, and placed Order after the game's Industrial Storage Container in the build menu. */
    void Setup(TSubclassOf<class AFGBuildable> Buildable, UClass *VanillaDescriptor, UTexture2D *Small, UTexture2D *Big, float Order);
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
class HYPERSTORAGE_API UHyperstorageUnlock : public UFGUnlockRecipe
{
    GENERATED_BODY()
  public:
    UHyperstorageUnlock()
    {
        mRecipes = {UHyperstorageHalfRecipe::StaticClass(), UHyperstorageStandardRecipe::StaticClass(), UHyperstorageTallRecipe::StaticClass(), UHyperstorageDoubleRecipe::StaticClass(), UHyperstorageVaultRecipe::StaticClass(), UHyperstorageSplitterRecipe::StaticClass(), UHyperstorageCollectorRecipe::StaticClass(), UHyperstorageSiloRecipe::StaticClass()};
    }
};

/** Unlocks everything from the start. For now: docs/design.md has the MAM research that replaces it. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageSchematic : public UFGSchematic
{
    GENERATED_BODY()
  public:
    UHyperstorageSchematic();
};

/** Server: gives the schematic to every save. */
UCLASS()
class HYPERSTORAGE_API AHyperstorageSubsystem : public AModSubsystem
{
    GENERATED_BODY()
  public:
    AHyperstorageSubsystem();
    virtual void BeginPlay() override;

  private:
    void Unlock();
    FTimerHandle Retry;
};

UCLASS()
class HYPERSTORAGE_API UHyperstorageGameInstanceModule : public UGameInstanceModule
{
    GENERATED_BODY()
  public:
    UHyperstorageGameInstanceModule();
    virtual void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
};

UCLASS()
class HYPERSTORAGE_API UHyperstorageWorldModule : public UGameWorldModule
{
    GENERATED_BODY()
  public:
    UHyperstorageWorldModule();
};
