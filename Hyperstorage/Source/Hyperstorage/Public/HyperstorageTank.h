#pragma once
#include "CoreMinimal.h"
#include "Buildables/FGBuildableFactory.h"
#include "FGFactoryClipboard.h"
#include "FGFluidIntegrantInterface.h"
#include "FGPipeConnectionComponent.h"
#include "HAL/CriticalSection.h"
#include "Hologram/FGFactoryHologram.h"
#include "Resources/FGItemDescriptor.h"
#include "HyperstorageTank.generated.h"

/** When a tank's port is open. */
UENUM()
enum class EHyperstorageFlow : uint8
{
    Always,
    Above, // an output: only what is over At
    Below, // an input: only up to At
    Batch, // an output: from At until down to Stop
    Off
};

USTRUCT()
struct HYPERSTORAGE_API FHyperstorageFlow
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    EHyperstorageFlow When = EHyperstorageFlow::Always;
    /** Percent of the tank. */
    UPROPERTY(SaveGame)
    int32 At = 95;
    UPROPERTY(SaveGame)
    int32 Stop = 20;
    bool operator==(const FHyperstorageFlow &) const = default;
    /** The levels each kind starts with. */
    static FHyperstorageFlow Of(EHyperstorageFlow When);
};

enum class EHyperstorageTankPreset : uint8
{
    Normal,
    Overflow,  // the last output takes only what is over 95%
    Reserve,   // the outputs after the first stop at half
    Byproduct, // the last input only tops up to 30%
    Batches    // the outputs run from 80% down to 20%
};

USTRUCT()
struct HYPERSTORAGE_API FHyperstorageTankRules
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    TArray<FHyperstorageFlow> Ins;
    UPROPERTY(SaveGame)
    TArray<FHyperstorageFlow> Outs;
    /** For each room, the one fluid it takes, or null for the first that comes while it is empty. */
    UPROPERTY(SaveGame)
    TArray<TSubclassOf<UFGItemDescriptor>> Only;
    bool operator==(const FHyperstorageTankRules &) const = default;

    /** For a tank with this many, whatever a client, an old save or another size sent. */
    void Fit(int32 InCount, int32 OutCount, int32 Rooms);
    /** For as many ports as these rules; what each room is kept to stays. */
    FHyperstorageTankRules Preset(EHyperstorageTankPreset Which) const;
};

/** Why a port that is open passes nothing. */
UENUM()
enum class EHyperstorageTankTrouble : uint8
{
    None,
    FluidIn, // an input's pipe has a fluid the tank doesn't take, or not on top of what is in it
    FluidOut // an output's pipe is still full of another fluid
};

/** Tank rules on the game's clipboard. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankClipboard : public UFGFactoryClipboardSettings
{
    GENERATED_BODY()
  public:
    UPROPERTY()
    FHyperstorageTankRules Rules;
};

/** A pipe port with a little fluid of its own, on a pipe network of its own. The game gives a building one flow limit for all its pipes
 *  and one level for them all, so this is what lets every port have a rule: the tank moves fluid between its ports and itself. */
UCLASS()
class HYPERSTORAGE_API UHyperstoragePipePort : public UFGPipeConnectionComponent, public IFGFluidIntegrantInterface
{
    GENERATED_BODY()
  public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual FFluidBox *GetFluidBox() override { return &Box; }
    virtual TArray<UFGPipeConnectionComponent *> GetPipeConnections() override { return {this}; }
    /** What it can pass, m³/s: as much as the pipe on it. Sizes the box for that. */
    float FitToPipe();

    UPROPERTY(SaveGame)
    FFluidBox Box;
    /** A batch is on its way out. */
    UPROPERTY(SaveGame)
    bool bRunning = false;
    bool bIn = false;
    int32 Room = 0;
    float Head = 0;   // m, how high an output lifts by itself
    double Moved = 0; // m³, since it was loaded
};

struct FHyperstoragePipeAt
{
    float Turn, Reach, Side; // where it faces, how far out it ends, and how far to the side of the middle
    int32 Room = 0;
};

/** Every fluid tank. A kind is a child that calls Shape in its constructor; the models are scripts/tanks.py's. */
UCLASS(Abstract)
class HYPERSTORAGE_API AHyperstorageTank : public AFGBuildableFactory
{
    GENERATED_BODY()
  public:
    AHyperstorageTank();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
    virtual void Factory_Tick(float Dt) override;
    // As the containers.
    virtual bool ShouldBlockInteraction_Implementation(AFGCharacterPlayer *, const FHitResult &) const override { return false; }
    /** From the game's build designer it brings its rules, but no fluid. */
    virtual void PostSerializedFromBlueprint(bool bInDesigner) override;
    virtual bool CanUseFactoryClipboard_Implementation() override { return true; }
    virtual TSubclassOf<UObject> GetClipboardMappingClass_Implementation() override { return AHyperstorageTank::StaticClass(); }
    virtual UFGFactoryClipboardSettings *CopySettings_Implementation() override;
    virtual bool PasteSettings_Implementation(UFGFactoryClipboardSettings *Settings, class AFGPlayerController *Player) override;

    const FHyperstorageTankRules &GetRules() const { return Rules; }
    /** Server. */
    void SetRules(const FHyperstorageTankRules &New);
    /** Server: throws away what is in a room and in its ports. With bPipes also all that is in the pipe networks on them, as the game's own
     *  flush does: what stays in a pipe runs back in, and keeps the tank and the pipe to the old fluid. */
    void Empty(int32 Room, bool bPipes = false);
    /** From anywhere: on a client, by way of the server. */
    void AskForRules(const FHyperstorageTankRules &New, class AFGPlayerController *Player);
    void AskToEmpty(int32 Room, bool bPipes, class AFGPlayerController *Player);
    /** While the window copies or pastes: what it shows, instead of the rules in force. */
    const FHyperstorageTankRules *CopyInstead = nullptr;
    TFunction<void(const FHyperstorageTankRules &)> PasteInstead;

    const TArray<UHyperstoragePipePort *> &GetIns() const { return Ins; }
    const TArray<UHyperstoragePipePort *> &GetOuts() const { return Outs; }
    int32 GetRooms() const { return Rooms; }
    float GetCapacity() const { return Capacity; } // m³, each room
    EHyperstorageTankTrouble GetTrouble() const { return Trouble; }
    TSubclassOf<UFGItemDescriptor> GetFluid(int32 Room) const { return Fluids.IsValidIndex(Room) ? Fluids[Room] : nullptr; }
    /** In LevelSteps, on clients too: 0 only when empty, LevelSteps only when full. */
    uint8 GetLevel(int32 Room) const { return Levels.IsValidIndex(Room) ? Levels[Room] : 0; }
    static constexpr int32 LevelSteps = 200;
    /** Server, m³. */
    double GetStored(int32 Room) const { return Stored.IsValidIndex(Room) ? Stored[Room] : 0; }
    void SetStored(int32 Room, TSubclassOf<UFGItemDescriptor> Fluid, double Amount);
    /** Server. For other mods (Hypermonitors finds it by this name): m³ in all rooms together, and the fluid, or none if they differ. */
    UFUNCTION(BlueprintPure, Category = "Hyperstorage")
    void GetTankReading(float &Content, float &MaxContent, TSubclassOf<UFGItemDescriptor> &Fluid) const;
    /** The kind of tank takes it, and the room isn't kept to another. */
    bool Takes(int32 Room, TSubclassOf<UFGItemDescriptor> Fluid) const;
    /** The fluids it is made for, or none for any. */
    const TArray<TSubclassOf<UFGItemDescriptor>> &GetKinds() const { return Kinds; }
    /** How far up another of its kind stands on it, cm, or 0 for one that does not stack. */
    float GetStackHeight() const { return StackHeight; }

  protected:
    virtual void OnSkinCustomizationApplied_Implementation(TSubclassOf<class UFGFactoryCustomizationDescriptor_Skin> Skin) override;
    /** In cm and m³. GaugeBase is where the fill bars start; Lift is how high its outputs push without a pump, m. */
    void Shape(const TCHAR *Model, const FVector &Size, float Holds, float GaugeBase, float Lift, const TArray<FHyperstoragePipeAt> &Inputs, const TArray<FHyperstoragePipeAt> &Outputs, int32 RoomCount = 1, bool bBand = true);
    /** Full names of the only fluids it takes. */
    TArray<const TCHAR *> KindNames;
    /** Set before Shape. FRAMES in tanks.py has the same. */
    float StackHeight = 0;

  private:
#if HYPERSTORAGE_SELFTEST
    friend struct FHyperstorageSelfTest;
#endif
    friend struct FHyperstorageShot; // the wiki's pictures, Private/Tests
    void Measure();
    UFUNCTION()
    void ShowRules();
    UFUNCTION()
    void ShowLevels();
    /** As a Silo's ring. */
    void ShowFrame();

    float Capacity = 0;
    int32 Rooms = 1;
    UPROPERTY(SaveGame, ReplicatedUsing = ShowRules)
    FHyperstorageTankRules Rules;
    UPROPERTY(SaveGame)
    TArray<double> Stored;
    UPROPERTY(SaveGame, ReplicatedUsing = ShowLevels)
    TArray<TSubclassOf<UFGItemDescriptor>> Fluids;
    UPROPERTY(ReplicatedUsing = ShowLevels)
    TArray<uint8> Levels;
    UPROPERTY(Replicated)
    EHyperstorageTankTrouble Trouble = EHyperstorageTankTrouble::None;
    UPROPERTY(Transient)
    TArray<TSubclassOf<UFGItemDescriptor>> Kinds;
    TArray<TSubclassOf<UFGItemDescriptor>> Shown; // Fluids, as last sent to clients
    TArray<UHyperstoragePipePort *> Ins, Outs;
    /** What the factory tick, off the game thread, shares with the rest. */
    mutable FCriticalSection Lock;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UFGColoredInstanceMeshProxy> Body;
    /** For each room: its fill bars in one mesh, scaled from its foot, and what is always in the fluid's colour. */
    UPROPERTY(VisibleAnywhere)
    TArray<TObjectPtr<class UStaticMeshComponent>> Gauges;
    UPROPERTY(VisibleAnywhere)
    TArray<TObjectPtr<class UStaticMeshComponent>> Bands;
    FTimerHandle MeasureTimer;
    FString Model;
    UPROPERTY(Transient)
    TObjectPtr<class UFGColoredInstanceMeshProxy> Frame;
    FTimerHandle FrameTimer;
};

/** Puts a tank on top of another of its kind, as the game does with its own buffers. */
UCLASS()
class HYPERSTORAGE_API AHyperstorageTankHologram : public AFGFactoryHologram
{
    GENERATED_BODY()
  public:
    virtual bool IsValidHitResult(const FHitResult &Hit) const override;
    virtual bool TrySnapToActor(const FHitResult &Hit) override;

  protected:
    virtual int32 GetRotationStep() const override { return bOnTank ? 90 : Super::GetRotationStep(); }
    /** The game wants a floor close under its middle, where the Multi Tank has the gap between its domes. */
    virtual void CheckValidFloor() override;

  private:
    const AHyperstorageTank *Below(const FHitResult &Hit) const;
    bool bOnTank = false;
};

UCLASS()
class HYPERSTORAGE_API AHyperstorageTankSmall : public AHyperstorageTank
{
    GENERATED_BODY()
  public:
    AHyperstorageTankSmall();
};
UCLASS()
class HYPERSTORAGE_API AHyperstorageTankLarge : public AHyperstorageTank
{
    GENERATED_BODY()
  public:
    AHyperstorageTankLarge();
};
UCLASS()
class HYPERSTORAGE_API AHyperstorageTankSilo : public AHyperstorageTank
{
    GENERATED_BODY()
  public:
    AHyperstorageTankSilo();
};
UCLASS()
class HYPERSTORAGE_API AHyperstorageTankMulti : public AHyperstorageTank
{
    GENERATED_BODY()
  public:
    AHyperstorageTankMulti();
};
UCLASS()
class HYPERSTORAGE_API AHyperstorageTankOil : public AHyperstorageTank
{
    GENERATED_BODY()
  public:
    AHyperstorageTankOil();
};
UCLASS()
class HYPERSTORAGE_API AHyperstorageTankFuel : public AHyperstorageTank
{
    GENERATED_BODY()
  public:
    AHyperstorageTankFuel();
};
UCLASS()
class HYPERSTORAGE_API AHyperstorageTankWater : public AHyperstorageTank
{
    GENERATED_BODY()
  public:
    AHyperstorageTankWater();
};
UCLASS()
class HYPERSTORAGE_API AHyperstorageTankGas : public AHyperstorageTank
{
    GENERATED_BODY()
  public:
    AHyperstorageTankGas();
};
