#pragma once
#include "CoreMinimal.h"
#include "FGFactoryClipboard.h"
#include "FGRemoteCallObject.h"
#include "HyperstorageTank.h"
#include "Resources/FGItemDescriptor.h"
#include "Templates/SubclassOf.h"
#include "HyperstorageRules.generated.h"

using FHyperstorageItems = TArray<TSubclassOf<UFGItemDescriptor>>;

/** What a container keeps. */
UENUM()
enum class EHyperstorageKeep : uint8
{
    Anything,
    Only,   // with an empty list, the first item that arrives becomes the list
    Except,
    Asked   // what an output is set to give
};

/** What an output gives. */
UENUM()
enum class EHyperstorageGive : uint8
{
    Anything,
    Only,
    Leftovers, // what the container turned away
    Off
};

USTRUCT()
struct HYPERSTORAGE_API FHyperstorageOutput
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    EHyperstorageGive Give = EHyperstorageGive::Anything;
    UPROPERTY(SaveGame)
    TArray<TSubclassOf<UFGItemDescriptor>> Items;
    /** Stays in the container, of each item. */
    UPROPERTY(SaveGame)
    int32 Leave = 0;
    bool operator==(const FHyperstorageOutput &) const = default;
};

/** Sets of rules to start from. */
enum class EHyperstoragePreset : uint8
{
    Normal,
    One,    // a container for one item, the first that arrives
    Sorter, // an item for each output, those in the container already
    Overflow
};

/** A container's rules. As made, it behaves as the game's own, and what it has no room for leaves by the side port. */
USTRUCT()
struct HYPERSTORAGE_API FHyperstorageRules
{
    GENERATED_BODY()
    static constexpr int32 MaxItems = 12;

    UPROPERTY(SaveGame)
    EHyperstorageKeep Keep = EHyperstorageKeep::Anything;
    UPROPERTY(SaveGame)
    TArray<TSubclassOf<UFGItemDescriptor>> Items;
    /** Of each item, or 0 for no limit. */
    UPROPERTY(SaveGame)
    int32 Most = 0;
    UPROPERTY(SaveGame)
    TArray<FHyperstorageOutput> Outputs;
    /** The side port. */
    UPROPERTY(SaveGame)
    FHyperstorageOutput Reject = {EHyperstorageGive::Leftovers};
    UPROPERTY(SaveGame)
    TArray<bool> Closed; // inputs
    bool operator==(const FHyperstorageRules &) const = default;

    /** For a container with this many ports, whatever a client, an old save or another size sent. */
    void Fit(int32 InputCount, int32 OutputCount);
    /** For as many ports as these rules. Inside: the items in the container. */
    FHyperstorageRules Preset(EHyperstoragePreset Which, const FHyperstorageItems &Inside) const;
    bool Keeps(const UClass *Item) const;
    /** An item for a belt: solid, with a name and an icon. */
    static bool IsItem(const UClass *Class);
};

/** Why items wait at an input. */
UENUM()
enum class EHyperstorageTrouble : uint8
{
    None,
    NoWay,  // turned away, and no Leftovers output has a belt
    Blocked // the Leftovers outputs can't get rid of them fast enough
};

/** Rules on the game's clipboard. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageClipboard : public UFGFactoryClipboardSettings
{
    GENERATED_BODY()
  public:
    UPROPERTY()
    FHyperstorageRules Rules;
};

/** Carries a client's choice to the server. */
UCLASS(NotBlueprintable)
class HYPERSTORAGE_API UHyperstorageRemoteCallObject : public UFGRemoteCallObject
{
    GENERATED_BODY()
  public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
    UFUNCTION(Server, Reliable)
    void Server_SetRules(class AHyperstorageContainer *Box, const FHyperstorageRules &Rules);
    UFUNCTION(Server, Reliable)
    void Server_SetTankRules(class AHyperstorageTank *Tank, const FHyperstorageTankRules &Rules);
    UFUNCTION(Server, Reliable)
    void Server_EmptyTank(class AHyperstorageTank *Tank, int32 Room, bool bPipes);

  private:
    UPROPERTY(Replicated)
    bool mForceNetField_UHyperstorageRemoteCallObject = false;
};
