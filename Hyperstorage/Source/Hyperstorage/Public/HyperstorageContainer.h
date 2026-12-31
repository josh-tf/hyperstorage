#pragma once
#include "CoreMinimal.h"
#include "Buildables/FGBuildableStorage.h"
#include "HAL/CriticalSection.h"
#include "HyperstorageRules.h"
#include "HyperstorageContainer.generated.h"

/** A port: x across the container and the height of its floor, cm. Its belt comes in 1 m above that. */
struct FHyperstoragePort
{
    float X, Floor;
};

/** Every Hyperstorage container. A size is a child that calls Shape in its constructor; the models are scripts/make-models.py's. */
UCLASS(Abstract)
class HYPERSTORAGE_API AHyperstorageContainer : public AFGBuildableStorage
{
    GENERATED_BODY()
  public:
    AHyperstorageContainer();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
    virtual void GetDismantleRefund_Implementation(TArray<FInventoryStack> &Refund, bool bNoBuildCost) const override;
    // Build 520140's default blocks the Use key on C++ buildings (as Teleport Logistics found).
    virtual bool ShouldBlockInteraction_Implementation(AFGCharacterPlayer *, const FHitResult &) const override { return false; }

    virtual void OnUse_Implementation(class AFGCharacterPlayer *Character, const FUseState &State) override;
    // Taken from the game's build designer, a container brings its rules but not items on their way through.
    virtual void PostSerializedFromBlueprint(bool bInDesigner) override;
    virtual bool CanUseFactoryClipboard_Implementation() override { return true; }
    virtual TSubclassOf<UObject> GetClipboardMappingClass_Implementation() override { return AHyperstorageContainer::StaticClass(); }
    virtual UFGFactoryClipboardSettings *CopySettings_Implementation() override;
    virtual bool PasteSettings_Implementation(UFGFactoryClipboardSettings *Settings, class AFGPlayerController *Player) override;

    const FHyperstorageRules &GetRules() const { return Rules; }
    /** Server. */
    void SetRules(const FHyperstorageRules &New);
    /** From anywhere: on a client, by way of the server. */
    void AskForRules(const FHyperstorageRules &New, class AFGPlayerController *Player);
    /** While the rules window copies or pastes: what it shows, instead of the rules in force. */
    const FHyperstorageRules *CopyInstead = nullptr;
    TFunction<void(const FHyperstorageRules &)> PasteInstead;
    EHyperstorageTrouble GetTrouble() const { return Trouble; }
    /** Turned away and not yet on a belt. Server. */
    int32 GetWaiting() const { return WaitingItems; }
    /** Its ports, by number; the side port is the last output. */
    const TArray<class UFGFactoryConnectionComponent *> &GetInputs() const { return Ins; }
    const TArray<class UFGFactoryConnectionComponent *> &GetOutputs() const { return Outs; }

    /** How full, in FillSteps: 0 only when empty, FillSteps only when no slot has room. */
    uint8 GetFill() const { return Fill; }
    static constexpr int32 FillSteps = 20;
    static uint8 FillOf(const UFGInventoryComponent &Inventory);

    /** Makes the game's own ways of dragging out of a big slot take what fits and leave the rest. Off only while testing. */
    static void GuardBigSlots();
    static inline bool bGuardBigSlots = true;

  protected:
    /** In cm. Belts join 1 m inside each end, as on the game's containers (Length 1000). GaugeBase is where the fill bars start. */
    void Shape(const TCHAR *Model, float Width, float Height, int32 Columns, int32 Rows, const TArray<FHyperstoragePort> &Inputs, const TArray<FHyperstoragePort> &Outputs,
               float Length = 1000, float GaugeBase = 103); // GAUGE in make-models.py

    virtual void OnSkinCustomizationApplied_Implementation(TSubclassOf<class UFGFactoryCustomizationDescriptor_Skin> Skin) override;
    virtual void Factory_CollectInput_Implementation() override;
    virtual bool Factory_PeekOutput_Implementation(const class UFGFactoryConnectionComponent *Port, TArray<FInventoryItem> &Items, TSubclassOf<UFGItemDescriptor> Type) const override;
    virtual bool Factory_GrabOutput_Implementation(class UFGFactoryConnectionComponent *Port, FInventoryItem &Item, float &Offset, TSubclassOf<UFGItemDescriptor> Type) override;

    /** Items to a slot whatever they are, or 0 for the item's own stack size. */
    int32 SlotSize = 0;

  private:
    enum class EWhere : uint8
    {
        Kept,
        PassedOn,
        Full, // waits, as at the game's containers
        NoWay,
        Blocked
    };
    /** What to do with an item at an input. Under Lock. */
    EWhere Sort(const FInventoryItem &Item);
    void PassOn(const FInventoryStack &Stack); // under Lock
    /** The rule of an output, or null for a port that isn't one. */
    const FHyperstorageOutput *RuleOf(const class UFGFactoryConnectionComponent *Port) const;
    /** The place of the item that rule gives next, in Waiting for leftovers and in the storage otherwise, or -1. Under Lock. */
    int32 Next(const FHyperstorageOutput &Rule, TSubclassOf<UFGItemDescriptor> Type) const;
    /** The inventory asks this before it looks for room, on clients too. */
    bool Allows(TSubclassOf<UObject> Item, int32) const;

    friend struct FHyperstorageShot; // the wiki's pictures, Private/Tests
    UPROPERTY(SaveGame, ReplicatedUsing = ShowRules)
    FHyperstorageRules Rules;
    /** Turned away, in order. */
    UPROPERTY(SaveGame)
    TArray<FInventoryStack> Waiting;
    int32 WaitingItems = 0;
    UPROPERTY(Replicated)
    EHyperstorageTrouble Trouble = EHyperstorageTrouble::None;
    EHyperstorageTrouble Seen = EHyperstorageTrouble::None; // by the last factory tick
    bool bLearned = false;                                  // the first item that came is now the rule; not yet sent to clients
    TArray<class UFGFactoryConnectionComponent *> Ins, Outs;
    /** Belts take from the outputs on several threads at once. Never held while calling another building, which has its own. */
    mutable FCriticalSection Lock;

    UFUNCTION()
    void ShowRules();
    void MeasureFill();
    UFUNCTION()
    void ShowFill();

    UPROPERTY(ReplicatedUsing = ShowFill)
    uint8 Fill = 0;

  protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UFGColoredInstanceMeshProxy> Body;

  private:
    /** All the fill bars in one mesh, scaled from its foot. */
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UStaticMeshComponent> Gauge;
    FTimerHandle FillTimer;
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageHalf : public AHyperstorageContainer
{
    GENERATED_BODY()
  public:
    AHyperstorageHalf();
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageStandard : public AHyperstorageContainer
{
    GENERATED_BODY()
  public:
    AHyperstorageStandard();
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageTall : public AHyperstorageContainer
{
    GENERATED_BODY()
  public:
    AHyperstorageTall();
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageDouble : public AHyperstorageContainer
{
    GENERATED_BODY()
  public:
    AHyperstorageDouble();
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageVault : public AHyperstorageContainer
{
    GENERATED_BODY()
  public:
    AHyperstorageVault();
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageSplitter : public AHyperstorageContainer
{
    GENERATED_BODY()
  public:
    AHyperstorageSplitter();
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageCollector : public AHyperstorageContainer
{
    GENERATED_BODY()
  public:
    AHyperstorageCollector();
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageSilo : public AHyperstorageContainer
{
    GENERATED_BODY()
  public:
    AHyperstorageSilo();
    virtual void BeginPlay() override;

  private:
    /** Under something stacked on its hatch, a Silo wears a ring as wide as its base. Each machine sees to its own. */
    void ShowRing();
    UPROPERTY(Transient)
    TObjectPtr<class UFGColoredInstanceMeshProxy> Ring;
    FTimerHandle RingTimer;
};
