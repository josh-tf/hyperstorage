// The fluid tanks: ports with a rule each, what is stored, and the gauges.
#include "HyperstorageTank.h"
#include "FGColoredInstanceMeshProxy.h"
#include "FGPipeSubsystem.h"
#include "FGPlayerController.h"
#include "Hyperstorage.h"
#include "HyperstorageParts.h"
#include "HyperstorageRules.h"
#include "HyperstorageTankWindow.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ScopeLock.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace HyperstorageTanks
{
constexpr float PipeHeight = 175.f; // cm; PIPE in tanks.py
constexpr double Nothing = .01;     // m³: a room with less may take another fluid
#define HYPERSTORAGE_FLUID(Path, Name) TEXT("/Game/FactoryGame/Resource/" Path "/" Name "." Name "_C")
const TArray<const TCHAR *> Oils = {HYPERSTORAGE_FLUID("RawResources/CrudeOil", "Desc_LiquidOil"), HYPERSTORAGE_FLUID("Parts/HeavyOilResidue", "Desc_HeavyOilResidue")};
const TArray<const TCHAR *> Fuels = {HYPERSTORAGE_FLUID("Parts/Fuel", "Desc_LiquidFuel"), HYPERSTORAGE_FLUID("Parts/Turbofuel", "Desc_LiquidTurboFuel"), HYPERSTORAGE_FLUID("Parts/BioFuel", "Desc_LiquidBiofuel"),
                                     HYPERSTORAGE_FLUID("Parts/RocketFuel", "Desc_RocketFuel"), HYPERSTORAGE_FLUID("Parts/IonizedFuel", "Desc_IonizedFuel")};
const TArray<const TCHAR *> Waters = {HYPERSTORAGE_FLUID("RawResources/Water", "Desc_Water")};
const TArray<const TCHAR *> Nitrogen = {HYPERSTORAGE_FLUID("RawResources/NitrogenGas", "Desc_NitrogenGas")};
#undef HYPERSTORAGE_FLUID

float Brim(const FFluidBox &Box) { return Box.MaxContent * (1 + Box.MaxOverfillPct); }

/** A fluid's own colour in the game, as bright as it is, within what shows on dark glass: crude oil's is nearly black. */
FLinearColor ColourOf(TSubclassOf<UFGItemDescriptor> Fluid)
{
    const auto Most = [](const FLinearColor &Each) { return FMath::Max3(Each.R, Each.G, Each.B); };
    FLinearColor Its = !Fluid ? FLinearColor::Black : UFGItemDescriptor::GetForm(Fluid) == EResourceForm::RF_GAS ? UFGItemDescriptor::GetGasColorLinear(Fluid) : UFGItemDescriptor::GetFluidColorLinear(Fluid);
    if (Fluid && Most(Its) < .001f) // nitrogen has no gas colour, only a fluid's
        Its = UFGItemDescriptor::GetFluidColorLinear(Fluid);
    Its = Most(Its) >= .001f ? Its * (FMath::Clamp(Most(Its), .15f, .6f) / Most(Its)) : FLinearColor(.05f, .05f, .05f);
    Its.A = 1;
    return Its;
}
} // namespace HyperstorageTanks

// --- Rules ------------------------------------------------------------------------------------------------------------

FHyperstorageFlow FHyperstorageFlow::Of(EHyperstorageFlow When)
{
    return {When, When == EHyperstorageFlow::Below ? 30 : When == EHyperstorageFlow::Batch ? 80 : 95, 20};
}

void FHyperstorageTankRules::Fit(int32 InCount, int32 OutCount, int32 Rooms)
{
    Ins.SetNum(InCount);
    Outs.SetNum(OutCount);
    Only.SetNum(Rooms);
    const auto Clean = [](FHyperstorageFlow &Each, bool bIn) {
        const bool bKnown = Each.When == EHyperstorageFlow::Always || Each.When == EHyperstorageFlow::Off || (bIn ? Each.When == EHyperstorageFlow::Below : Each.When == EHyperstorageFlow::Above || Each.When == EHyperstorageFlow::Batch);
        if (!bKnown)
            Each.When = EHyperstorageFlow::Off;
        Each.At = FMath::Clamp(Each.At, 1, 100);
        Each.Stop = FMath::Clamp(Each.Stop, 0, Each.At - 1);
    };
    for (FHyperstorageFlow &Each : Ins)
        Clean(Each, true);
    for (FHyperstorageFlow &Each : Outs)
        Clean(Each, false);
    for (TSubclassOf<UFGItemDescriptor> &Each : Only)
        if (Each && UFGItemDescriptor::GetForm(Each) != EResourceForm::RF_LIQUID && UFGItemDescriptor::GetForm(Each) != EResourceForm::RF_GAS)
            Each = nullptr;
}

FHyperstorageTankRules FHyperstorageTankRules::Preset(EHyperstorageTankPreset Which) const
{
    FHyperstorageTankRules New;
    New.Ins.SetNum(Ins.Num());
    New.Outs.SetNum(Outs.Num());
    New.Only = Only;
    const bool bAll = Only.Num() > 1 || Outs.Num() == 1; // each room has one output
    if (Which == EHyperstorageTankPreset::Overflow)
        for (int32 Index = bAll ? 0 : FMath::Max(0, Outs.Num() - 1); Index < Outs.Num(); ++Index)
            New.Outs[Index] = FHyperstorageFlow::Of(EHyperstorageFlow::Above);
    if (Which == EHyperstorageTankPreset::Reserve)
        for (int32 Index = bAll ? 0 : 1; Index < Outs.Num(); ++Index)
            New.Outs[Index] = {EHyperstorageFlow::Above, 50};
    if (Which == EHyperstorageTankPreset::Byproduct && Ins.Num())
        New.Ins.Last() = FHyperstorageFlow::Of(EHyperstorageFlow::Below);
    if (Which == EHyperstorageTankPreset::Batches)
        for (FHyperstorageFlow &Each : New.Outs)
            Each = FHyperstorageFlow::Of(EHyperstorageFlow::Batch);
    return New;
}

// --- Ports ------------------------------------------------------------------------------------------------------------

void UHyperstoragePipePort::BeginPlay()
{
    Super::BeginPlay();
    SetFluidIntegrant(this); // not the building
    Box.FlowLimit = 100000;
    Box.Z = Box.LowZ = Box.HighZ = GetComponentLocation().Z / 100;
    Box.Height = Box.LaminarHeight = 1.3f;
    Box.AddedPressure = bIn ? 0 : Head;
    FitToPipe();
    AFGPipeSubsystem *Pipes = AFGPipeSubsystem::Get(GetWorld());
    if (Pipes && GetOwner()->HasAuthority() && IsConnected()) // loaded; a pipe built later is seen to by the tank's Measure
        Pipes->RegisterFluidIntegrant(this);
}

void UHyperstoragePipePort::EndPlay(const EEndPlayReason::Type Reason)
{
    AFGPipeSubsystem *Pipes = AFGPipeSubsystem::Get(GetWorld());
    if (Pipes && GetOwner()->HasAuthority() && GetPipeNetworkID() != INDEX_NONE)
        Pipes->UnregisterFluidIntegrant(this);
    Super::EndPlay(Reason);
}

float UHyperstoragePipePort::FitToPipe()
{
    UFGPipeConnectionComponent *Other = GetPipeConnection();
    const FFluidBox *Next = Other && Other->HasFluidIntegrant() ? Other->GetFluidIntegrant()->GetFluidBox() : nullptr;
    // 0 is no limit there. Ours: 60,000 a minute, the most Hyperpipes has.
    const float Limit = !Next ? FFluidBox::DEFAULT_FLOW_LIMIT : Next->FlowLimit > 0 ? FMath::Min(Next->FlowLimit, 1000.f) : 1000.f;
    Box.MaxContent = FMath::Max(FFluidBox::MINIMUM_VOLUME, Limit / 10); // a box passes about 1,000 m³ a minute for each m³ it holds
    return Limit;
}

// --- The building -----------------------------------------------------------------------------------------------------

AHyperstorageTank::AHyperstorageTank()
{
    bReplicates = true;
    mFactoryTickFunction.bCanEverTick = true;
    // By name, as the container's.
    CastFieldChecked<FBoolProperty>(AFGBuildable::StaticClass()->FindPropertyByName(TEXT("mIsUseable")))->SetPropertyValue_InContainer(this, true);
    CastFieldChecked<FSoftClassProperty>(AFGBuildable::StaticClass()->FindPropertyByName(TEXT("mInteractWidgetSoftClass")))
        ->SetPropertyValue_InContainer(this, FSoftObjectPtr(FSoftObjectPath(UHyperstorageTankWindow::StaticClass())));
    mHologramClass = AHyperstorageTankHologram::StaticClass();
    mAllowColoring = true;
    mAllowPatterning = true;
    mShouldApplyCustomizationData = true;
    if (!RootComponent)
        SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("HyperstorageRoot")));
    Body = CreateDefaultSubobject<UFGColoredInstanceMeshProxy>(TEXT("Body"));
    Body->SetupAttachment(RootComponent);
    Body->SetCollisionProfileName(TEXT("BlockAll"));
    Body->SetMobility(EComponentMobility::Static);
    Body->SetOptimizationCategory(EDistanceCullCategory::FGDCC_BuildingBig);
    for (const TCHAR *Name : {TEXT("Any"), TEXT("Chosen"), TEXT("Leftovers"), TEXT("Off"), TEXT("Fluid")})
        HyperstorageParts::Colour(Name); // loaded now, for ShowRules and ShowLevels
}

void AHyperstorageTank::Shape(const TCHAR *Kind, const FVector &Size, float Holds, float GaugeBase, float Lift, const TArray<FHyperstoragePipeAt> &Inputs, const TArray<FHyperstoragePipeAt> &Outputs, int32 RoomCount,
                              bool bBand)
{
    Capacity = Holds;
    Rooms = RoomCount;
    FFGClearanceData Clearance;
    Clearance.ClearanceBox = FBox(FVector(-Size.X / 2, -Size.Y / 2, 0), FVector(Size.X / 2, Size.Y / 2, Size.Z));
    mClearanceData = {Clearance};
    const FString Name = Model = FString(TEXT("Tank")) + Kind;
    if (StackHeight > 0)
        HyperstorageParts::Mesh(Name + TEXT("Frame")); // loaded now, for ShowFrame
#if !WITH_EDITOR // as the container's
    CastFieldChecked<FObjectPropertyBase>(UStaticMeshComponent::StaticClass()->FindPropertyByName(TEXT("StaticMesh")))->SetObjectPropertyValue_InContainer(Body, HyperstorageParts::Mesh(Name));
#endif
    // The Multi Tank's four are its first, turned about its middle.
    for (int32 Room = 0; Room < Rooms; ++Room)
    {
        auto *Gauge = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Gauge%d"), Room));
        HyperstorageParts::Light(Gauge, RootComponent, Name + TEXT("Gauge"), TEXT("Fluid"));
        Gauge->SetMobility(EComponentMobility::Movable);
        Gauge->SetRelativeLocationAndRotation(FVector(0, 0, GaugeBase), FRotator(0, Room * 90, 0));
        Gauge->SetVisibility(false);
        Gauges.Add(Gauge);
        if (!bBand)
            continue;
        auto *Band = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Band%d"), Room));
        HyperstorageParts::Light(Band, RootComponent, Name + TEXT("Band"), TEXT("Fluid"));
        Band->SetMobility(EComponentMobility::Static);
        Band->SetRelativeRotation(FRotator(0, Room * 90, 0));
        Bands.Add(Band);
    }
    // The names are in saves, as what pipes are connected to: never renumber them.
    const auto Port = [&](const FString &PortName, bool bIn, const FHyperstoragePipeAt &At) {
        const FRotator Way(0, At.Turn, 0);
        const FVector Place = Way.RotateVector(FVector(At.Reach, At.Side, 0));
        auto *Connection = CreateDefaultSubobject<UHyperstoragePipePort>(*PortName);
        Connection->SetupAttachment(RootComponent);
        Connection->SetMobility(EComponentMobility::Static);
        Connection->SetPipeConnectionType(EPipeConnectionType::PCT_ANY);
        Connection->SetRelativeLocationAndRotation(Place + FVector(0, 0, HyperstorageTanks::PipeHeight), Way);
        Connection->bIn = bIn, Connection->Room = At.Room, Connection->Head = Lift;
        auto *Light = CreateDefaultSubobject<UStaticMeshComponent>(*(PortName + TEXT("Light")));
        HyperstorageParts::Light(Light, RootComponent, bIn ? TEXT("PortPipeIn") : TEXT("PortPipeOut"));
        Light->SetMobility(EComponentMobility::Static);
        Light->SetRelativeLocationAndRotation(Place, Way);
    };
    for (int32 Index = 0; Index < Inputs.Num(); ++Index)
        Port(FString::Printf(TEXT("PipeIn%d"), Index), true, Inputs[Index]);
    for (int32 Index = 0; Index < Outputs.Num(); ++Index)
        Port(FString::Printf(TEXT("PipeOut%d"), Index), false, Outputs[Index]);
}

AHyperstorageTankSmall::AHyperstorageTankSmall()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "TankSmall", "Hyper Small Tank");
    mDescription = NSLOCTEXT("Hyperstorage", "TankSmallInfo", "Holds 400 m³ of any fluid, as much as the game's Fluid Buffer. One pipe in, one out, each with a rule of its own.");
    StackHeight = 700;
    Shape(TEXT("Small"), FVector(500, 500, 650), 400, 318, 10, {{270, 245, 0}}, {{90, 245, 0}});
}
AHyperstorageTankLarge::AHyperstorageTankLarge()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "TankLarge", "Hyper Large Tank");
    mDescription = NSLOCTEXT("Hyperstorage", "TankLargeInfo", "Holds 5,000 m³ of any fluid. Two pipes in, two out, each with a rule of its own.");
    StackHeight = 1300;
    Shape(TEXT("Large"), FVector(1000, 1000, 1250), 5000, 330, 12, {{270, 495, 0}, {180, 495, 0}}, {{90, 495, 0}, {0, 495, 0}});
}
AHyperstorageTankSilo::AHyperstorageTankSilo()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "TankSilo", "Hyper Fluid Silo");
    mDescription = NSLOCTEXT("Hyperstorage", "TankSiloInfo", "Holds 50,000 m³ of any fluid. Two pipes in, three out, each with a rule of its own.");
    StackHeight = 2500;
    Shape(TEXT("Silo"), FVector(1600, 1600, 2430), 50000, 345, 20, {{270, 795, -200}, {270, 795, 200}}, {{90, 795, -200}, {90, 795, 200}, {0, 795, 0}});
}
AHyperstorageTankMulti::AHyperstorageTankMulti()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "TankMulti", "Hyper Multi Tank");
    mDescription = NSLOCTEXT("Hyperstorage", "TankMultiInfo", "Four numbered tanks on one base. Each holds 1,250 m³ of a fluid of its own, with one pipe in and one out.");
    StackHeight = 1300;
    Shape(TEXT("Multi"), FVector(1200, 1200, 1220), 1250, 330, 12, {{270, 595, -300, 0}, {270, 595, 300, 1}, {90, 595, -300, 2}, {90, 595, 300, 3}},
          {{180, 595, 300, 0}, {0, 595, -300, 1}, {0, 595, 300, 2}, {180, 595, -300, 3}}, 4);
}
AHyperstorageTankOil::AHyperstorageTankOil()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "TankOil", "Hyper Oil Silo");
    mDescription = NSLOCTEXT("Hyperstorage", "TankOilInfo", "Holds 25,000 m³ of Crude Oil or Heavy Oil Residue, and refuses anything else. Two pipes in, three out.");
    KindNames = HyperstorageTanks::Oils;
    Shape(TEXT("Oil"), FVector(1600, 1600, 1000), 25000, 345, 10, {{270, 795, -200}, {270, 795, 200}}, {{90, 795, -200}, {90, 795, 200}, {0, 795, 0}});
}
AHyperstorageTankFuel::AHyperstorageTankFuel()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "TankFuel", "Hyper Fuel Silo");
    mDescription = NSLOCTEXT("Hyperstorage", "TankFuelInfo", "Holds 12,000 m³ of one fuel, from Fuel to Ionized Fuel, and refuses anything else. Two pipes in, two out.");
    KindNames = HyperstorageTanks::Fuels;
    Shape(TEXT("Fuel"), FVector(950, 1600, 950), 12000, 313, 10, {{270, 795, -200}, {270, 795, 200}}, {{90, 795, -200}, {90, 795, 200}}, 1, false);
}
AHyperstorageTankWater::AHyperstorageTankWater()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "TankWater", "Hyper Water Tower");
    mDescription = NSLOCTEXT("Hyperstorage", "TankWaterInfo", "Holds 10,000 m³ of Water and lifts it 40 m without a pump. One pipe in, three out.");
    KindNames = HyperstorageTanks::Waters;
    Shape(TEXT("Water"), FVector(1200, 1200, 2430), 10000, 1600, 40, {{270, 595, 0}}, {{90, 595, 0}, {0, 595, 0}, {180, 595, 0}});
}
AHyperstorageTankGas::AHyperstorageTankGas()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "TankGas", "Hyper Gas Tank");
    mDescription = NSLOCTEXT("Hyperstorage", "TankGasInfo", "Holds 10,000 m³ of Nitrogen Gas, and refuses anything else. One pipe in, three out.");
    KindNames = HyperstorageTanks::Nitrogen;
    Shape(TEXT("Gas"), FVector(1200, 1200, 1400), 10000, 578, 10, {{270, 595, 0}}, {{90, 595, 0}, {0, 595, 0}, {180, 595, 0}});
}

void AHyperstorageTank::BeginPlay()
{
    // Before Super, which starts the factory tick.
    TInlineComponentArray<UHyperstoragePipePort *> Ports(this);
    const auto Find = [&Ports](const TCHAR *Kind, TArray<UHyperstoragePipePort *> &Into) {
        while (UHyperstoragePipePort **Found = Ports.FindByPredicate([Name = FString::Printf(TEXT("%s%d"), Kind, Into.Num())](const UHyperstoragePipePort *Each) { return Each->GetName() == Name; }))
            Into.Add(*Found);
    };
    Find(TEXT("PipeIn"), Ins);
    Find(TEXT("PipeOut"), Outs);
    for (const TCHAR *Name : KindNames)
        if (UClass *Kind = LoadClass<UFGItemDescriptor>(nullptr, Name))
            Kinds.Add(Kind);
        else
            UE_LOG(LogHyperstorage, Error, TEXT("No such fluid: %s"), Name);
    if (HasAuthority())
    {
        Rules.Fit(Ins.Num(), Outs.Num(), Rooms);
        Stored.SetNumZeroed(Rooms);
        Fluids.SetNum(Rooms);
        Levels.SetNumZeroed(Rooms);
        for (int32 Room = 0; Room < Rooms; ++Room) // a fluid of a mod that is gone loads without a class
            Stored[Room] = Fluids[Room] && FMath::IsFinite(Stored[Room]) ? FMath::Clamp(Stored[Room], 0., double(Capacity)) : 0;
        // ponytail: a timer each, as the containers.
        GetWorldTimerManager().SetTimer(MeasureTimer, this, &AHyperstorageTank::Measure, 1.f, true, FMath::FRandRange(.05f, 1.f));
    }
    Super::BeginPlay();
    ShowLevels();
    ShowRules();
    if (StackHeight > 0) // as the item Silo
        GetWorldTimerManager().SetTimer(FrameTimer, this, &AHyperstorageTank::ShowFrame, .5f, true, FMath::FRandRange(.05f, .5f));
}

void AHyperstorageTank::ShowFrame()
{
    HyperstorageParts::ShowFrame(*this, *Body, Frame, StackHeight, GetClass(), Model + TEXT("Frame"));
}

const AHyperstorageTank *AHyperstorageTankHologram::Below(const FHitResult &Hit) const
{
    const auto *Tank = Cast<AHyperstorageTank>(Hit.GetActor());
    return Tank && Tank->GetClass() == mBuildClass && Tank->GetStackHeight() > 0 ? Tank : nullptr;
}

bool AHyperstorageTankHologram::IsValidHitResult(const FHitResult &Hit) const
{
    return Below(Hit) || Super::IsValidHitResult(Hit);
}

bool AHyperstorageTankHologram::TrySnapToActor(const FHitResult &Hit)
{
    const AHyperstorageTank *Tank = Below(Hit);
    bOnTank = Tank != nullptr;
    if (!Tank)
        return Super::TrySnapToActor(Hit);
    // In quarter turns, whatever it was turned to on the ground.
    const double Turn = FMath::GridSnap(ApplyScrollRotationTo(0), 90.f);
    SetActorLocationAndRotation(Tank->GetActorLocation() + FVector(0, 0, Tank->GetStackHeight()), FRotator(0, Tank->GetActorRotation().Yaw + Turn, 0));
    return true;
}

void AHyperstorageTankHologram::CheckValidFloor()
{
    // From where it stands, not from bOnTank: a server that checks it was sent the place only.
    FHitResult Hit;
    const FVector At = GetActorLocation();
    GetWorld()->LineTraceSingleByChannel(Hit, At, At - FVector(0, 0, GetDefault<AHyperstorageTank>(mBuildClass)->GetStackHeight()), ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(HyperstorageFloor), false, this));
    const AHyperstorageTank *Tank = Below(Hit);
    if (!Tank || !(Tank->GetActorLocation() + FVector(0, 0, Tank->GetStackHeight())).Equals(At, 5))
        Super::CheckValidFloor();
}

void AHyperstorageTank::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AHyperstorageTank, Rules);
    DOREPLIFETIME(AHyperstorageTank, Fluids);
    DOREPLIFETIME(AHyperstorageTank, Levels);
    DOREPLIFETIME(AHyperstorageTank, Trouble);
}

void AHyperstorageTank::PostSerializedFromBlueprint(bool bInDesigner)
{
    Super::PostSerializedFromBlueprint(bInDesigner);
    Stored.Init(0, Rooms);
    Fluids.Init(nullptr, Rooms);
    TInlineComponentArray<UHyperstoragePipePort *> Ports(this);
    for (UHyperstoragePipePort *Port : Ports)
    {
        Port->UFGPipeConnectionComponent::PostSerializedFromBlueprint(); // another blueprint's network
        Port->Box.Reset();
        Port->bRunning = false;
    }
}

bool AHyperstorageTank::Takes(int32 Room, TSubclassOf<UFGItemDescriptor> Fluid) const
{
    return Fluid && (KindNames.IsEmpty() || Kinds.Contains(Fluid)) && (!Rules.Only.IsValidIndex(Room) || !Rules.Only[Room] || Rules.Only[Room] == Fluid);
}

void AHyperstorageTank::Factory_Tick(float Dt)
{
    Super::Factory_Tick(Dt);
    if (!HasAuthority() || Stored.Num() != Rooms)
        return;
    using namespace HyperstorageTanks;
    FScopeLock Guard(&Lock);
    // The first goes last the next time, so ports that are alike share alike.
    const int32 First = int32(GFrameCounter % 60);
    for (int32 Index = 0; Index < Ins.Num(); ++Index)
    {
        const int32 Which = (Index + First) % Ins.Num();
        UHyperstoragePipePort *Port = Ins[Which];
        const FHyperstorageFlow &Rule = Rules.Ins[Which];
        const TSubclassOf<UFGItemDescriptor> Offered = Port->GetFluidDescriptor();
        double &Now = Stored[Port->Room];
        if (!Port->IsConnected() || Rule.When == EHyperstorageFlow::Off || !Takes(Port->Room, Offered) || (Fluids[Port->Room] != Offered && Now > Nothing) || Port->Box.Content <= 0)
            continue;
        if (Fluids[Port->Room] != Offered)
            Fluids[Port->Room] = Offered, Now = 0;
        const double Top = Rule.When == EHyperstorageFlow::Below ? Capacity * Rule.At / 100. : Capacity;
        const double Move = FMath::Clamp(Top - Now, 0., double(FMath::Min(Port->FitToPipe() * Dt, Port->Box.Content)));
        Now += Move;
        Port->Box.Content -= Move;
        Port->Moved += Move;
    }
    for (int32 Index = 0; Index < Outs.Num(); ++Index)
    {
        const int32 Which = (Index + First) % Outs.Num();
        UHyperstoragePipePort *Port = Outs[Which];
        const FHyperstorageFlow &Rule = Rules.Outs[Which];
        double &Now = Stored[Port->Room];
        if (!Port->IsConnected())
        {
            // Its pipe was taken away: what was on its way out goes back in, unless the tank has been emptied or has another fluid now.
            const TSubclassOf<UFGItemDescriptor> Left = Port->GetFluidDescriptor(), Holds = Fluids[Port->Room];
            if (Port->Box.Content > 0 && Holds && (!Left || Left == Holds))
                Now = FMath::Min(Now + Port->Box.Content, double(Capacity));
            Port->Box.Content = 0;
            continue;
        }
        if (Rule.When == EHyperstorageFlow::Batch)
            Port->bRunning = Now >= Capacity * (Port->bRunning ? Rule.Stop : Rule.At) / 100. && Now > 0;
        if (Rule.When == EHyperstorageFlow::Off || (Rule.When == EHyperstorageFlow::Batch && !Port->bRunning) || !Fluids[Port->Room] || Port->GetFluidDescriptor() != Fluids[Port->Room])
            continue;
        const float Limit = Port->FitToPipe();
        const double Low = Rule.When == EHyperstorageFlow::Above ? Capacity * Rule.At / 100. : Rule.When == EHyperstorageFlow::Batch ? Capacity * Rule.Stop / 100. : 0;
        const double Move = FMath::Clamp(Now - Low, 0., double(FMath::Min(Limit * Dt, FMath::Max(0.f, Brim(Port->Box) - Port->Box.Content))));
        if (Rule.When == EHyperstorageFlow::Batch && Now - Move <= Low)
            Port->bRunning = false;
        Now -= Move;
        Port->Box.Content += Move;
        Port->Moved += Move;
    }
}

/** Once a second on the server: joins ports to the pipes built on them, and shows clients what has changed. */
void AHyperstorageTank::Measure()
{
    using namespace HyperstorageTanks;
    AFGPipeSubsystem *Pipes = AFGPipeSubsystem::Get(GetWorld());
    if (!Pipes)
        return;
    FScopeLock Guard(&Lock);
    EHyperstorageTankTrouble Worst = EHyperstorageTankTrouble::None;
    TArray<UHyperstoragePipePort *, TInlineAllocator<8>> Ports(Ins);
    Ports.Append(Outs);
    for (int32 Index = 0; Index < Ports.Num(); ++Index)
    {
        UHyperstoragePipePort *Port = Ports[Index];
        const TSubclassOf<UFGItemDescriptor> Holds = Stored[Port->Room] > Nothing ? Fluids[Port->Room] : Rules.Only[Port->Room];
        const UFGPipeConnectionComponent *Other = Port->GetPipeConnection();
        const int32 Network = Port->GetPipeNetworkID();
        if (!Port->IsConnected() || !Other)
        {
            if (Network != INDEX_NONE)
                Pipes->UnregisterFluidIntegrant(Port);
            if (Port->bIn)
                Port->Box.Content = 0;
            // So the game says no to a pipe with something else in it.
            if (Port->GetFluidDescriptor() != Holds)
                Port->SetFluidDescriptor(Holds);
            continue;
        }
        if (Network == INDEX_NONE || (Other->GetPipeNetworkID() != INDEX_NONE && Other->GetPipeNetworkID() != Network))
        {
            if (Network != INDEX_NONE)
                Pipes->UnregisterFluidIntegrant(Port);
            Pipes->RegisterFluidIntegrant(Port);
        }
        const FHyperstorageFlow &Rule = Port->bIn ? Rules.Ins[Index] : Rules.Outs[Index - Ins.Num()];
        if (Rule.When == EHyperstorageFlow::Off)
            continue;
        // Asked of the pipe: the port's own may be from before it was joined.
        const TSubclassOf<UFGItemDescriptor> There = Other->GetFluidDescriptor();
        if (!There && !Port->bIn && Holds)
            Pipes->TrySetNetworkFluidDescriptor(Port->GetPipeNetworkID(), Holds);
        else if (There && Port->bIn && (!Takes(Port->Room, There) || (Holds && Holds != There)))
            Worst = EHyperstorageTankTrouble::FluidIn;
        else if (There && !Port->bIn && Holds && Holds != There && Worst == EHyperstorageTankTrouble::None)
            Worst = EHyperstorageTankTrouble::FluidOut;
    }
    TArray<uint8> Now;
    for (const double Each : Stored)
        Now.Add(Each <= Nothing ? 0 : uint8(FMath::Clamp(FMath::FloorToInt32(Each / Capacity * LevelSteps + 1e-6), 1, LevelSteps)));
    if (Now == Levels && Worst == Trouble && Shown == Fluids)
        return;
    Levels = MoveTemp(Now);
    Trouble = Worst;
    Shown = Fluids;
    FlushNetDormancy();
    ShowLevels();
}

void AHyperstorageTank::SetStored(int32 Room, TSubclassOf<UFGItemDescriptor> Fluid, double Amount)
{
    FScopeLock Guard(&Lock);
    if (!HasAuthority() || !Stored.IsValidIndex(Room))
        return;
    Fluids[Room] = Fluid;
    Stored[Room] = Fluid ? FMath::Clamp(Amount, 0., double(Capacity)) : 0;
}

void AHyperstorageTank::GetTankReading(float &Content, float &MaxContent, TSubclassOf<UFGItemDescriptor> &Fluid) const
{
    FScopeLock Guard(&Lock);
    double Sum = 0;
    TSet<UClass *> Found;
    for (int32 Room = 0; Room < Stored.Num(); ++Room)
        if (Stored[Room] > HyperstorageTanks::Nothing)
            Sum += Stored[Room], Found.Add(Fluids[Room]);
    Content = Sum;
    MaxContent = Capacity * Rooms;
    Fluid = Found.Num() == 1 ? *Found.begin() : nullptr;
}

void AHyperstorageTank::Empty(int32 Room, bool bPipes)
{
    if (!HasAuthority() || !Stored.IsValidIndex(Room))
        return;
    AFGPipeSubsystem *Pipes = bPipes ? AFGPipeSubsystem::Get(GetWorld()) : nullptr;
    for (const TArray<UHyperstoragePipePort *> *Side : {&Ins, &Outs})
        for (const UHyperstoragePipePort *Port : *Side)
            if (Pipes && Port->Room == Room && Port->IsConnected() && Port->GetPipeNetworkID() != INDEX_NONE)
                Pipes->FlushPipeNetwork(Port->GetPipeNetworkID());
    SetStored(Room, nullptr, 0);
    {
        FScopeLock Guard(&Lock);
        for (const TArray<UHyperstoragePipePort *> *Side : {&Ins, &Outs})
            for (UHyperstoragePipePort *Port : *Side)
                if (Port->Room == Room)
                    Port->Box.Content = 0, Port->bRunning = false;
    }
    Measure();
}

void AHyperstorageTank::SetRules(const FHyperstorageTankRules &New)
{
    if (!HasAuthority())
        return;
    FHyperstorageTankRules Fitted = New;
    Fitted.Fit(Ins.Num(), Outs.Num(), Rooms);
    for (TSubclassOf<UFGItemDescriptor> &Each : Fitted.Only) // pasted from another kind of tank
        if (Each && !KindNames.IsEmpty() && !Kinds.Contains(Each))
            Each = nullptr;
    {
        FScopeLock Guard(&Lock);
        Rules = MoveTemp(Fitted);
    }
    FlushNetDormancy();
    ShowRules();
}

void AHyperstorageTank::AskForRules(const FHyperstorageTankRules &New, AFGPlayerController *Player)
{
    if (HasAuthority())
        SetRules(New);
    else if (auto *Remote = Player ? Player->GetRemoteCallObjectOfClass<UHyperstorageRemoteCallObject>() : nullptr)
        Remote->Server_SetTankRules(this, New);
}

void AHyperstorageTank::AskToEmpty(int32 Room, bool bPipes, AFGPlayerController *Player)
{
    if (HasAuthority())
        Empty(Room, bPipes);
    else if (auto *Remote = Player ? Player->GetRemoteCallObjectOfClass<UHyperstorageRemoteCallObject>() : nullptr)
        Remote->Server_EmptyTank(this, Room, bPipes);
}

UFGFactoryClipboardSettings *AHyperstorageTank::CopySettings_Implementation()
{
    auto *Copy = NewObject<UHyperstorageTankClipboard>();
    Copy->Rules = CopyInstead ? *CopyInstead : Rules;
    return Copy;
}

bool AHyperstorageTank::PasteSettings_Implementation(UFGFactoryClipboardSettings *Settings, AFGPlayerController *Player)
{
    const auto *Copy = Cast<UHyperstorageTankClipboard>(Settings);
    if (Copy && PasteInstead)
        PasteInstead(Copy->Rules);
    else if (Copy)
        AskForRules(Copy->Rules, Player);
    return Copy != nullptr;
}

/** As the containers; the fluid's colour goes with the rest. */
void AHyperstorageTank::OnSkinCustomizationApplied_Implementation(TSubclassOf<UFGFactoryCustomizationDescriptor_Skin> Skin)
{
    Super::OnSkinCustomizationApplied_Implementation(Skin);
    if (!HasActorBegunPlay())
        return;
    ShowRules();
    ShowLevels();
}

/** Each port's light: white when always open, cyan for a level or batches, amber for an output above a level, dark when off. */
void AHyperstorageTank::ShowRules()
{
    TInlineComponentArray<UStaticMeshComponent *> Parts(this);
    const auto Light = [&Parts](const TArray<UHyperstoragePipePort *> &Side, const TArray<FHyperstorageFlow> &Its) {
        for (int32 Index = 0; Index < Side.Num() && Index < Its.Num(); ++Index)
        {
            const EHyperstorageFlow When = Its[Index].When;
            const TCHAR *Name = When == EHyperstorageFlow::Always ? TEXT("Any") : When == EHyperstorageFlow::Off ? TEXT("Off") : When == EHyperstorageFlow::Above ? TEXT("Leftovers") : TEXT("Chosen");
            for (UStaticMeshComponent *Each : Parts)
                if (Each->GetName() == Side[Index]->GetName() + TEXT("Light"))
                    if (UMaterialInterface *Material = HyperstorageParts::Colour(Name))
                        Each->SetMaterial(0, Material);
        }
    };
    Light(Ins, Rules.Ins);
    Light(Outs, Rules.Outs);
}

void AHyperstorageTank::ShowLevels()
{
    static const FName Glow(TEXT("Emissive Color"));
    const auto Tint = [](UStaticMeshComponent *Part, const FLinearColor &Colour) {
        auto *Material = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
        if (!Material)
            Material = Part->CreateDynamicMaterialInstance(0, HyperstorageParts::Colour(TEXT("Fluid")));
        if (Material)
            Material->SetVectorParameterValue(Glow, Colour);
    };
    for (int32 Room = 0; Room < Rooms; ++Room)
    {
        // Empty, a tank for one kind of fluid still shows its colour.
        const TSubclassOf<UFGItemDescriptor> Fluid = GetFluid(Room) ? GetFluid(Room) : Kinds.Num() ? Kinds[0] : nullptr;
        const FLinearColor Colour = HyperstorageTanks::ColourOf(Fluid);
        const uint8 Level = GetLevel(Room);
        Gauges[Room]->SetVisibility(Level > 0);
        Gauges[Room]->SetRelativeScale3D(FVector(1, 1, FMath::Max(1, int32(Level)) / float(LevelSteps)));
        Tint(Gauges[Room], Colour);
        if (Bands.IsValidIndex(Room))
            Tint(Bands[Room], Colour);
    }
}
