// The containers: ports, slots and models of each size, and the fill gauge.
#include "HyperstorageContainer.h"
#include "HyperstorageWindow.h"
#include "Components/StaticMeshComponent.h"
#include "FGColoredInstanceMeshProxy.h"
#include "FGFactoryConnectionComponent.h"
#include "FGFactoryLegsComponent.h"
#include "FGCharacterPlayer.h"
#include "FGInventoryComponent.h"
#include "FGPlayerController.h"
#include "Hologram/FGStackableStorageHologram.h"
#include "Hyperstorage.h"
#include "HyperstorageParts.h"
#include "Misc/ScopeLock.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace HyperstorageParts
{
constexpr float SidePort = 477.f;  // SIDE in make-models.py
const TCHAR *const Reject = TEXT("Reject0");
/** Turned away items that may wait for a belt, for each input: more than a frame's worth at 240,000 a minute and 30 fps. */
constexpr int32 WaitingRoom = 200;
/** Two by two, on a 10 m wide end. */
const TArray<FHyperstoragePort> Four = {{-250, 0}, {250, 0}, {-250, 400}, {250, 400}};

/** The stack itself, not a copy: the game keeps that function to its own classes and those made from them. */
const FInventoryStack &StackAt(const UFGInventoryComponent &Inventory, int32 Slot)
{
    struct FOpen : UFGInventoryComponent
    {
        static auto Get() { return static_cast<const FInventoryStack &(UFGInventoryComponent::*)(int32) const>(&FOpen::GetStackFromIndex); }
    };
    return (Inventory.*FOpen::Get())(Slot);
}
} // namespace HyperstorageParts

AHyperstorageContainer::AHyperstorageContainer()
{
    bReplicates = true;
    // Both private in the game's class. Set by name: an access transformer would recompile the game for every mod here.
    CastFieldChecked<FBoolProperty>(AFGBuildable::StaticClass()->FindPropertyByName(TEXT("mIsUseable")))->SetPropertyValue_InContainer(this, true);
    CastFieldChecked<FSoftClassProperty>(AFGBuildable::StaticClass()->FindPropertyByName(TEXT("mInteractWidgetSoftClass")))
        ->SetPropertyValue_InContainer(this, FSoftObjectPtr(FSoftObjectPath(TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_Storage.Widget_Storage_C"))));
    mHologramClass = AFGStackableStorageHologram::StaticClass();
    mAllowColoring = true;
    mAllowPatterning = true;
    mShouldApplyCustomizationData = true;
    if (!RootComponent)
        SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("HyperstorageRoot")));
    // The same component as the game's containers: one draw for all of a kind, and it takes the player's paint.
    Body = CreateDefaultSubobject<UFGColoredInstanceMeshProxy>(TEXT("Body"));
    Body->SetupAttachment(RootComponent);
    Body->SetCollisionProfileName(TEXT("BlockAll"));
    Body->SetMobility(EComponentMobility::Static);
    Body->SetOptimizationCategory(EDistanceCullCategory::FGDCC_BuildingBig);
    Gauge = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gauge"));
    for (const TCHAR *Name : {TEXT("Any"), TEXT("Chosen"), TEXT("Leftovers"), TEXT("Off")})
        HyperstorageParts::Colour(Name); // loaded now, for ShowRules
    // No sockets, so no legs are drawn. But the stacking hologram uses it unchecked: without one, placing a container on another crashes the game.
    CreateDefaultSubobject<UFGFactoryLegsComponent>(TEXT("Legs"))->SetupAttachment(RootComponent);
}

void AHyperstorageContainer::Shape(const TCHAR *Model, float Width, float Height, int32 Columns, int32 Rows, const TArray<FHyperstoragePort> &Inputs, const TArray<FHyperstoragePort> &Outputs,
                                   float Length, float GaugeBase)
{
    mInventorySizeX = Columns;
    mInventorySizeY = Rows;
    mStackingHeight = Height;
    FFGClearanceData Clearance;
    Clearance.ClearanceBox = FBox(FVector(-Width / 2, -Length / 2 - 50, 0), FVector(Width / 2, Length / 2 + 50, Height));
    mClearanceData = {Clearance};
#if !WITH_EDITOR
    // Not in the editor: its stand-in for this component asks for the world, and a class default object has none (it crashed every
    // editor start, 2026-12-26). By property, as SetStaticMesh would ask the same of the game's own version.
    CastFieldChecked<FObjectPropertyBase>(UStaticMeshComponent::StaticClass()->FindPropertyByName(TEXT("StaticMesh")))
        ->SetObjectPropertyValue_InContainer(Body, HyperstorageParts::Mesh(Model));
#endif
    HyperstorageParts::Light(Gauge, RootComponent, FString(Model) + TEXT("Gauge"));
    Gauge->SetMobility(EComponentMobility::Movable);
    Gauge->SetRelativeLocation(FVector(0, 0, GaugeBase));
    Gauge->SetVisibility(false);
    // The names are in saves, as what belts are connected to: never renumber them. A model stands as if its port were on an end;
    // Turn and At move both to where the port is.
    const auto Port = [this](const FString &Name, bool bIn, const FVector &At, float Turn, const TCHAR *Colour) {
        const FRotator Way(0, Turn, 0);
        auto *Connection = CreateDefaultSubobject<UFGFactoryConnectionComponent>(*Name);
        Connection->SetupAttachment(RootComponent);
        Connection->SetMobility(EComponentMobility::Static);
        Connection->SetDirection(bIn ? EFactoryConnectionDirection::FCD_INPUT : EFactoryConnectionDirection::FCD_OUTPUT);
        Connection->SetForwardPeekAndGrabToBuildable(!bIn);
        Connection->SetRelativeLocation(At + Way.RotateVector(FVector(0, bIn ? -400 : 400, 100)));
        Connection->SetRelativeRotation(FRotator(0, Turn + (bIn ? -90 : 90), 0));
        auto *Light = CreateDefaultSubobject<UStaticMeshComponent>(*(Name + TEXT("Light")));
        HyperstorageParts::Light(Light, RootComponent, bIn ? TEXT("PortIn") : TEXT("PortOut"), Colour);
        Light->SetMobility(EComponentMobility::Static);
        Light->SetRelativeLocationAndRotation(At, Way);
    };
    const float Nearer = 500 - Length / 2; // than the ends of a 10 m container
    for (int32 Index = 0; Index < Inputs.Num(); ++Index)
        Port(FString::Printf(TEXT("Input%d"), Index), true, FVector(Inputs[Index].X, Nearer, Inputs[Index].Floor), 0, nullptr);
    for (int32 Index = 0; Index < Outputs.Num(); ++Index)
        Port(FString::Printf(TEXT("Output%d"), Index), false, FVector(Outputs[Index].X, -Nearer, Outputs[Index].Floor), 0, nullptr);
    // On the side at +X, for what the container doesn't keep. The body is 5 cm narrower than its space each side.
    Port(HyperstorageParts::Reject, false, FVector(Width / 2 - 5 - HyperstorageParts::SidePort, 0, 0), -90, TEXT("Leftovers"));
}

AHyperstorageHalf::AHyperstorageHalf()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "Half", "Hyperstorage Half Container");
    mDescription = NSLOCTEXT("Hyperstorage", "HalfInfo", "Holds 24 stacks, as many as the game's Storage Container, in half its length. One belt in, one out.");
    Shape(TEXT("Half"), 500, 400, 6, 4, {{0, 0}}, {{0, 0}}, 500);
}

AHyperstorageStandard::AHyperstorageStandard()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "Standard", "Hyperstorage Container");
    mDescription = NSLOCTEXT("Hyperstorage", "StandardInfo", "Holds 48 stacks in the space of the game's Storage Container. One belt in, one out.");
    Shape(TEXT("Standard"), 500, 400, 8, 6, {{0, 0}}, {{0, 0}});
}

AHyperstorageTall::AHyperstorageTall()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "Tall", "Hyperstorage Tall Container");
    mDescription = NSLOCTEXT("Hyperstorage", "TallInfo", "Holds 96 stacks in the space of the game's Industrial Storage Container. Two belts in, two out, one above the other.");
    Shape(TEXT("Tall"), 500, 800, 8, 12, {{0, 0}, {0, 400}}, {{0, 0}, {0, 400}});
}

AHyperstorageDouble::AHyperstorageDouble()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "Double", "Hyperstorage Double Container");
    mDescription = NSLOCTEXT("Hyperstorage", "DoubleInfo", "Holds 96 stacks. Low and wide: two belts in, two out, side by side.");
    Shape(TEXT("Double"), 1000, 400, 8, 12, {{-250, 0}, {250, 0}}, {{-250, 0}, {250, 0}});
}

AHyperstorageVault::AHyperstorageVault()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "Vault", "Hyperstorage Vault");
    mDescription = NSLOCTEXT("Hyperstorage", "VaultInfo", "Holds 200 stacks. Four belts in, four out.");
    Shape(TEXT("Vault"), 1000, 800, 10, 20, HyperstorageParts::Four, HyperstorageParts::Four);
}

AHyperstorageSplitter::AHyperstorageSplitter()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "Splitter", "Hyperstorage Splitter Vault");
    mDescription = NSLOCTEXT("Hyperstorage", "SplitterInfo", "Holds 200 stacks. One belt in, four out.");
    Shape(TEXT("Splitter"), 1000, 800, 10, 20, {{0, 0}}, HyperstorageParts::Four);
}

AHyperstorageCollector::AHyperstorageCollector()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "Collector", "Hyperstorage Collector Vault");
    mDescription = NSLOCTEXT("Hyperstorage", "CollectorInfo", "Holds 200 stacks. Four belts in, one out.");
    Shape(TEXT("Collector"), 1000, 800, 10, 20, HyperstorageParts::Four, {{0, 0}});
}

AHyperstorageSilo::AHyperstorageSilo()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "Silo", "Hyperstorage Silo");
    mDescription = NSLOCTEXT("Hyperstorage", "SiloInfo", "Holds 1,000,000 of a single item. Two belts in, two out.");
    SlotSize = 1000000;
    Shape(TEXT("Silo"), 1000, 1600, 1, 1, {{-250, 0}, {250, 0}}, {{-250, 0}, {250, 0}}, 1000, 460); // SILO_GAUGE in make-models.py
    HyperstorageParts::Mesh(TEXT("SiloRing")); // loaded now, for ShowRing
}

void AHyperstorageSilo::BeginPlay()
{
    Super::BeginPlay();
    // ponytail: a look twice a second, as nothing tells a container what is built on it, least of all the game's own.
    GetWorldTimerManager().SetTimer(RingTimer, this, &AHyperstorageSilo::ShowRing, .5f, true, FMath::FRandRange(.05f, .5f));
}

void AHyperstorageSilo::ShowRing()
{
    const FVector Top = GetActorLocation() + FVector(0, 0, mStackingHeight);
    FHitResult Hit;
    FCollisionQueryParams Not(SCENE_QUERY_STAT(HyperstorageSiloRing), false, this);
    GetWorld()->LineTraceSingleByChannel(Hit, Top - FVector(0, 0, 20), Top + FVector(0, 0, 100), ECC_Visibility, Not);
    const auto *On = Cast<AFGBuildableStorage>(Hit.GetActor());
    const bool bStacked = On && On->GetActorLocation().Equals(Top, 5);
    if (bStacked == (Ring != nullptr))
        return;
    if (!bStacked)
    {
        Ring->DestroyComponent();
        Ring = nullptr;
        return;
    }
    // Made when needed, as Hyperpipes' lights are: hiding a part does not take it out of the game's instances.
    Ring = NewObject<UFGColoredInstanceMeshProxy>(this);
    Ring->SetStaticMesh(HyperstorageParts::Mesh(TEXT("SiloRing")));
    Ring->SetCollisionProfileName(TEXT("BlockAll"));
    Ring->SetMobility(EComponentMobility::Static);
    Ring->SetOptimizationCategory(EDistanceCullCategory::FGDCC_BuildingBig);
    Ring->SetupAttachment(RootComponent);
    Ring->RegisterComponent();
    Ring->SetCustomizationData(GetCustomizationData_Native()); // the Silo's paint; later paint reaches it with the rest
}

void AHyperstorageContainer::BeginPlay()
{
    Super::BeginPlay();
    TInlineComponentArray<UFGFactoryConnectionComponent *> Ports(this);
    const auto Find = [&Ports](const FString &Name) -> UFGFactoryConnectionComponent * {
        UFGFactoryConnectionComponent **Found = Ports.FindByPredicate([&Name](const UFGFactoryConnectionComponent *Each) { return Each->GetName() == Name; });
        return Found ? *Found : nullptr;
    };
    while (auto *Port = Find(FString::Printf(TEXT("Input%d"), Ins.Num())))
        Ins.Add(Port);
    while (auto *Port = Find(FString::Printf(TEXT("Output%d"), Outs.Num())))
        Outs.Add(Port);
    Outs.Add(Find(HyperstorageParts::Reject));
    // On clients too, where the window asks what may be put in.
    if (GetStorageInventory())
        GetStorageInventory()->mItemFilter.BindUObject(this, &AHyperstorageContainer::Allows);
    if (HasAuthority())
    {
        Rules.Fit(Ins.Num(), Outs.Num() - 1);
        // An item of a mod that is gone loads without a class.
        Waiting.RemoveAll([](const FInventoryStack &Each) { return !Each.HasItems(); });
        WaitingItems = 0;
        for (const FInventoryStack &Each : Waiting)
            WaitingItems += Each.NumItems;
        for (int32 Slot = 0; SlotSize && Slot < GetStorageInventory()->GetSizeLinear(); ++Slot)
            if (GetStorageInventory()->GetSlotSize(Slot) != SlotSize)
                GetStorageInventory()->AddArbitrarySlotSize(Slot, SlotSize);
        // ponytail: a timer each, spread over the second. One round for all of them if someone builds thousands.
        GetWorldTimerManager().SetTimer(FillTimer, this, &AHyperstorageContainer::MeasureFill, 1.f, true, FMath::FRandRange(.05f, 1.f));
    }
    ShowFill();
    ShowRules();
}

bool AHyperstorageContainer::Allows(TSubclassOf<UObject> Item, int32) const
{
    // An item from a player remembers its stack size, and the game takes a slot with exactly that many for full, however big the
    // slot is: a Silo with one stack in it took no more. Forgotten, not set to ours: what leaves would take that along.
    const UFGInventoryComponent *Storage = SlotSize ? const_cast<AHyperstorageContainer *>(this)->GetStorageInventory() : nullptr;
    for (int32 Slot = 0; Storage && Slot < Storage->GetSizeLinear(); ++Slot)
        HyperstorageParts::StackAt(*Storage, Slot).Item.CachedStackSize = INDEX_NONE;
    return Rules.Keeps(Item);
}

void AHyperstorageContainer::PostSerializedFromBlueprint(bool bInDesigner)
{
    Super::PostSerializedFromBlueprint(bInDesigner);
    Waiting.Empty();
}

void AHyperstorageContainer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AHyperstorageContainer, Fill);
    DOREPLIFETIME(AHyperstorageContainer, Rules);
    DOREPLIFETIME(AHyperstorageContainer, Trouble);
}

void AHyperstorageContainer::GetDismantleRefund_Implementation(TArray<FInventoryStack> &Refund, bool bNoBuildCost) const
{
    Super::GetDismantleRefund_Implementation(Refund, bNoBuildCost);
    {
        FScopeLock Guard(&Lock);
        Refund.Append(Waiting);
    }
    // A refund is handed out a stack to a slot, so what came from a big slot, or was waiting, goes back in whole stacks.
    TArray<FInventoryStack> Whole;
    for (const FInventoryStack &Stack : Refund)
    {
        const int32 Size = Stack.Item.GetItemClass() ? FMath::Max(1, UFGItemDescriptor::GetStackSize(Stack.Item.GetItemClass())) : MAX_int32;
        for (int32 Left = Stack.NumItems; Left > 0; Left -= Size)
            Whole.Add_GetRef(Stack).NumItems = FMath::Min(Left, Size);
    }
    Refund = MoveTemp(Whole);
}

uint8 AHyperstorageContainer::FillOf(const UFGInventoryComponent &Inventory)
{
    const int32 Slots = Inventory.GetSizeLinear();
    double Sum = 0; // full slots
    for (int32 Index = 0; Index < Slots; ++Index)
    {
        FInventoryStack Stack;
        if (Inventory.GetStackFromIndex(Index, Stack) && Stack.HasItems())
            Sum += FMath::Min(1., double(Stack.NumItems) / FMath::Max(1, Inventory.GetSlotSize(Index, Stack.Item.GetItemClass())));
    }
    return Sum <= 0 ? 0 : uint8(FMath::Clamp(FMath::FloorToInt32(Sum / Slots * FillSteps + 1e-6), 1, FillSteps));
}

void AHyperstorageContainer::MeasureFill()
{
    const uint8 Now = FillOf(*GetStorageInventory());
    if (Now == Fill && Seen == Trouble && !bLearned)
        return;
    Fill = Now;
    Trouble = Seen;
    bLearned = false;
    FlushNetDormancy(); // containers sleep on the network until something changes
    ShowFill();
}

// --- Rules ------------------------------------------------------------------------------------------------------------

void AHyperstorageContainer::SetRules(const FHyperstorageRules &New)
{
    if (!HasAuthority())
        return;
    FHyperstorageRules Fitted = New;
    Fitted.Fit(Ins.Num(), Outs.Num() - 1);
    {
        FScopeLock Guard(&Lock);
        Rules = MoveTemp(Fitted);
        // What was turned away may be wanted now, or have no way out any more.
        for (FInventoryStack &Each : Waiting)
        {
            const int32 Room = Rules.Most ? Rules.Most - GetStorageInventory()->GetNumItems(Each.Item.GetItemClass()) : Each.NumItems;
            FInventoryStack Part = Each;
            Part.NumItems = FMath::Min(Each.NumItems, Room);
            if (Part.NumItems > 0 && Rules.Keeps(Each.Item.GetItemClass()))
            {
                const int32 Added = GetStorageInventory()->AddStack(Part, true);
                Each.NumItems -= Added;
                WaitingItems -= Added;
            }
        }
        Waiting.RemoveAll([](const FInventoryStack &Each) { return Each.NumItems <= 0; });
    }
    FlushNetDormancy();
    ShowRules();
}

void AHyperstorageContainer::AskForRules(const FHyperstorageRules &New, AFGPlayerController *Player)
{
    if (HasAuthority())
        SetRules(New);
    else if (auto *Remote = Player ? Player->GetRemoteCallObjectOfClass<UHyperstorageRemoteCallObject>() : nullptr)
        Remote->Server_SetRules(this, New);
}

void AHyperstorageContainer::OnUse_Implementation(AFGCharacterPlayer *Character, const FUseState &State)
{
    Super::OnUse_Implementation(Character, State);
    auto *Player = Character ? Cast<APlayerController>(Character->GetController()) : nullptr;
    if (Player && Player->IsLocalController())
        UHyperstorageWindow::OfferIn(this, Player);
}

UFGFactoryClipboardSettings *AHyperstorageContainer::CopySettings_Implementation()
{
    auto *Copy = NewObject<UHyperstorageClipboard>();
    Copy->Rules = CopyInstead ? *CopyInstead : Rules;
    return Copy;
}

bool AHyperstorageContainer::PasteSettings_Implementation(UFGFactoryClipboardSettings *Settings, AFGPlayerController *Player)
{
    const auto *Copy = Cast<UHyperstorageClipboard>(Settings);
    if (Copy && PasteInstead)
        PasteInstead(Copy->Rules);
    else if (Copy)
        AskForRules(Copy->Rules, Player);
    return Copy != nullptr;
}

/** Each port's light: white for anything, cyan for chosen items, amber for leftovers, dark when off. */
void AHyperstorageContainer::ShowRules()
{
    TInlineComponentArray<UStaticMeshComponent *> Parts(this);
    const auto Light = [&Parts](const UFGFactoryConnectionComponent *Port, const TCHAR *Colour) {
        const FString Name = GetNameSafe(Port) + TEXT("Light");
        for (UStaticMeshComponent *Each : Parts)
            if (Each->GetName() == Name)
                if (UMaterialInterface *Material = HyperstorageParts::Colour(Colour))
                    Each->SetMaterial(0, Material);
    };
    for (int32 Index = 0; Index < Ins.Num(); ++Index)
        Light(Ins[Index], Rules.Closed.IsValidIndex(Index) && Rules.Closed[Index] ? TEXT("Off") : TEXT("Any"));
    for (const UFGFactoryConnectionComponent *Port : Outs)
    {
        const FHyperstorageOutput *Rule = RuleOf(Port);
        const EHyperstorageGive Give = Rule ? Rule->Give : EHyperstorageGive::Anything;
        Light(Port, Give == EHyperstorageGive::Only ? TEXT("Chosen") : Give == EHyperstorageGive::Leftovers ? TEXT("Leftovers") : Give == EHyperstorageGive::Off ? TEXT("Off") : TEXT("Any"));
    }
}

const FHyperstorageOutput *AHyperstorageContainer::RuleOf(const UFGFactoryConnectionComponent *Port) const
{
    const int32 Index = Outs.IndexOfByKey(Port);
    if (Index == INDEX_NONE)
        return nullptr;
    return Index == Outs.Num() - 1 ? &Rules.Reject : Rules.Outputs.IsValidIndex(Index) ? &Rules.Outputs[Index] : nullptr;
}

AHyperstorageContainer::EWhere AHyperstorageContainer::Sort(const FInventoryItem &Item)
{
    UFGInventoryComponent *Storage = GetStorageInventory();
    const TSubclassOf<UFGItemDescriptor> Class = Item.GetItemClass();
    if (Rules.Keep == EHyperstorageKeep::Only && Rules.Items.IsEmpty())
    {
        const int32 First = Storage->GetFirstIndexWithItem();
        Rules.Items = {First == INDEX_NONE ? Class : Storage->GetItemClassAtIndex(First)};
        bLearned = true;
    }
    const bool bWanted = Rules.Keeps(Class) && (!Rules.Most || Storage->GetNumItems(Class) < Rules.Most);
    if (bWanted && Storage->HasEnoughSpaceForItem(Item))
        return EWhere::Kept;
    const bool bWay = Outs.ContainsByPredicate([this](const UFGFactoryConnectionComponent *Port) {
        const FHyperstorageOutput *Rule = Port && Port->IsConnected() ? RuleOf(Port) : nullptr;
        return Rule && Rule->Give == EHyperstorageGive::Leftovers;
    });
    if (!bWay)
        return bWanted ? EWhere::Full : EWhere::NoWay;
    return WaitingItems < HyperstorageParts::WaitingRoom * Ins.Num() ? EWhere::PassedOn : EWhere::Blocked;
}

void AHyperstorageContainer::PassOn(const FInventoryStack &Stack)
{
    if (Waiting.Num() && Waiting.Last().Item.GetItemClass() == Stack.Item.GetItemClass() && !Waiting.Last().Item.HasState() && !Stack.Item.HasState())
        Waiting.Last().NumItems += Stack.NumItems;
    else
        Waiting.Add(Stack);
    WaitingItems += Stack.NumItems;
}

void AHyperstorageContainer::Factory_CollectInput_Implementation()
{
    if (!HasAuthority())
        return;
    EHyperstorageTrouble Worst = EHyperstorageTrouble::None;
    TArray<FInventoryItem> Offered;
    for (int32 Index = 0; Index < Ins.Num(); ++Index)
    {
        UFGFactoryConnectionComponent *Input = Ins[Index];
        if (!Input->IsConnected() || (Rules.Closed.IsValidIndex(Index) && Rules.Closed[Index]))
            continue;
        // A belt offers the item at its end, so this ends soon.
        for (int32 Taken = 0; Taken < HyperstorageParts::WaitingRoom; ++Taken)
        {
            Offered.Reset();
            if (!Input->Factory_PeekOutput(Offered))
                break;
            TSubclassOf<UFGItemDescriptor> Chosen;
            EWhere Where = EWhere::Full;
            for (const FInventoryItem &Item : Offered)
            {
                if (!Item.IsValid())
                    continue;
                FScopeLock Guard(&Lock);
                Where = Sort(Item);
                if (Where == EWhere::Kept || Where == EWhere::PassedOn)
                {
                    Chosen = Item.GetItemClass();
                    break;
                }
                if (Where != EWhere::Full)
                    Worst = FMath::Max(Worst, Where == EWhere::Blocked ? EHyperstorageTrouble::Blocked : EHyperstorageTrouble::NoWay);
            }
            FInventoryItem Item;
            float Offset = 0;
            if (!Chosen || !Input->Factory_GrabOutput(Item, Offset, Chosen))
                break;
            FScopeLock Guard(&Lock);
            // Only outputs ran in between, and those make room. Should it not fit all the same, it waits; it is never lost.
            if (Where != EWhere::Kept || GetStorageInventory()->AddStack(FInventoryStack(Item)) != 1)
                PassOn(FInventoryStack(Item));
        }
    }
    Seen = Worst;
}

int32 AHyperstorageContainer::Next(const FHyperstorageOutput &Rule, TSubclassOf<UFGItemDescriptor> Type) const
{
    if (Rule.Give == EHyperstorageGive::Off)
        return INDEX_NONE;
    if (Rule.Give == EHyperstorageGive::Leftovers)
        return Waiting.IndexOfByPredicate([&Type](const FInventoryStack &Each) { return !Type || Each.Item.GetItemClass() == Type; });
    const UFGInventoryComponent *Storage = const_cast<AHyperstorageContainer *>(this)->GetStorageInventory();
    TArray<const UClass *, TInlineAllocator<16>> Short; // no more of these than must stay
    for (int32 Slot = 0; Slot < Storage->GetSizeLinear(); ++Slot)
    {
        if (Storage->IsIndexEmpty_Unsafe(Slot))
            continue;
        const TSubclassOf<UFGItemDescriptor> Item = Storage->GetItemClassAtIndex(Slot);
        if (!Item || (Type && Item != Type) || (Rule.Give == EHyperstorageGive::Only && !Rule.Items.Contains(Item)) || Short.Contains(Item.Get()))
            continue;
        if (!Rule.Leave || Storage->GetNumItems(Item) > Rule.Leave)
            return Slot;
        Short.Add(Item);
    }
    return INDEX_NONE;
}

bool AHyperstorageContainer::Factory_PeekOutput_Implementation(const UFGFactoryConnectionComponent *Port, TArray<FInventoryItem> &Items, TSubclassOf<UFGItemDescriptor> Type) const
{
    if (!HasAuthority())
        return false;
    FScopeLock Guard(&Lock);
    const FHyperstorageOutput *Rule = RuleOf(Port);
    const int32 At = Rule ? Next(*Rule, Type) : INDEX_NONE;
    if (At == INDEX_NONE)
        return false;
    FInventoryStack Stack;
    if (Rule->Give == EHyperstorageGive::Leftovers)
        Stack = Waiting[At];
    else
        const_cast<AHyperstorageContainer *>(this)->GetStorageInventory()->GetStackFromIndex(At, Stack);
    Items.Add(Stack.Item);
    return true;
}

bool AHyperstorageContainer::Factory_GrabOutput_Implementation(UFGFactoryConnectionComponent *Port, FInventoryItem &Item, float &Offset, TSubclassOf<UFGItemDescriptor> Type)
{
    if (!HasAuthority())
        return false;
    FScopeLock Guard(&Lock);
    const FHyperstorageOutput *Rule = RuleOf(Port);
    const int32 At = Rule ? Next(*Rule, Type) : INDEX_NONE;
    if (At == INDEX_NONE)
        return false;
    Offset = 0;
    if (Rule->Give == EHyperstorageGive::Leftovers)
    {
        Item = Waiting[At].Item;
        --WaitingItems;
        if (--Waiting[At].NumItems <= 0)
            Waiting.RemoveAt(At);
        return true;
    }
    FInventoryStack Stack;
    GetStorageInventory()->GetStackFromIndex(At, Stack);
    Item = Stack.Item;
    GetStorageInventory()->RemoveFromIndex(At, 1);
    return true;
}

void AHyperstorageContainer::ShowFill()
{
    Gauge->SetVisibility(Fill > 0);
    Gauge->SetRelativeScale3D(FVector(1, 1, FMath::Max(1, int32(Fill)) / float(FillSteps)));
}
