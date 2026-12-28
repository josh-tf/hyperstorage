#include "TankTest.h"
#include "Buildables/FGBuildablePipeline.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FGBuildableSubsystem.h"
#include "FGPipeSubsystem.h"
#include "Modules/ModuleManager.h"
#include "Resources/FGItemDescriptor.h"

DEFINE_LOG_CATEGORY_STATIC(LogTankTest, Display, All);

namespace
{
constexpr float F = 10.f; // m³/s: 600 a minute, a vanilla pipe's limit

struct FPortCase
{
    bool bIn;
    ETankOpen Rule;
    float At = 0, Stop = 0; // of the tank
    float Rate = 0;         // what its source offers or its drain takes, m³/s; 0 for no limit
    float Expect = -1;      // m³/s, or -1 for only a look
    float Rise = 0;         // m, the far end above the tank
    int32 Room = 0;
    int32 Fluid = 0;
};
struct FCase
{
    const TCHAR *Name;
    float Limit, Holds, Start; // m³/s, m³, share of it
    TArray<FPortCase> Ports;
    float Low = -1, High = -1; // where its level should stay
    int32 Fluid = 0;           // what it starts with
    bool bLocked = false;
    int32 Pieces = 1;
    float Head = 10, BoxScale = 1;
};
using enum ETankOpen;
const TCHAR *const Fluids[] = {TEXT("Water/Desc_Water.Desc_Water_C"), TEXT("CrudeOil/Desc_LiquidOil.Desc_LiquidOil_C"), TEXT("NitrogenGas/Desc_NitrogenGas.Desc_NitrogenGas_C")};

const TArray<FCase> &Cases()
{
    static const TArray<FCase> All = {
        {TEXT("plain"), F, 100, .5, {{true, Always, 0, 0, 5, 5}, {false, Always, 0, 0, 0, 5}}},
        {TEXT("plain, full speed"), F, 100, .5, {{true, Always, 0, 0, 0, F}, {false, Always, 0, 0, 0, F}}},
        {TEXT("overflow at 95%"), F, 100, .5, {{true, Always, 0, 0, 0, F}, {false, Always, 0, 0, 5, 5}, {false, Above, .95, 0, 0, 5}}, .94, .96},
        {TEXT("overflow at 95%, main takes all"), F, 100, .5, {{true, Always, 0, 0, 5, 5}, {false, Always, 0, 0, 0, 5}, {false, Above, .95, 0, 0, 0}}},
        {TEXT("reserve: second output above 50%"), F, 100, .8, {{true, Always, 0, 0, 7, 7}, {false, Always, 0, 0, 5, 5}, {false, Above, .5, 0, 0, 2}}, .45, .55},
        {TEXT("byproduct first, fresh below 30%"), F, 100, .6, {{true, Always, 0, 0, 3, 3}, {true, Below, .3, 0, 0, 4}, {false, Always, 0, 0, 7, 7}}, .25, .35},
        {TEXT("byproduct is enough, no fresh"), F, 100, .6, {{true, Always, 0, 0, 0, 5}, {true, Below, .3, 0, 0, 0}, {false, Always, 0, 0, 5, 5}}, .95, 1.01},
        {TEXT("batches: from 80% to 20%"), F, 100, .5, {{true, Always, 0, 0, 5, 5}, {false, Batch, .8, .2, 0, -1}}, .15, .85},
        {TEXT("input off"), F, 100, .5, {{true, Off, 0, 0, 0, 0}, {false, Off, 0, 0, 0, 0}}, .49, .51},
        {TEXT("two fluids in one tank"), F, 100, .5, {{true, Always, 0, 0, 5, 5}, {false, Always, 0, 0, 0, 5}, {true, Always, 0, 0, 3, 3, 0, 1, 1}, {false, Always, 0, 0, 0, 3, 0, 1, 1}}},
        {TEXT("wrong fluid refused"), F, 100, .5, {{true, Always, 0, 0, 0, 0, 0, 0, 1}, {false, Off, 0, 0, 0, 0}}, .49, .51},
        {TEXT("wrong fluid refused, empty and locked"), F, 100, 0, {{true, Always, 0, 0, 0, 0, 0, 0, 1}, {false, Always, 0, 0, 0, 0}}, 0, .01, 0, true},
        {TEXT("gas: overflow at 95%"), F, 100, .5, {{true, Always, 0, 0, 0, F, 0, 0, 2}, {false, Always, 0, 0, 5, 5, 0, 0, 2}, {false, Above, .95, 0, 0, 5, 0, 0, 2}}, .94, .96, 2},
        {TEXT("60,000 a minute"), 1000, 5000, .5, {{true, Always, 0, 0, 0, 1000}, {false, Always, 0, 0, 0, 1000}}},
        {TEXT("60,000 a minute, overflow"), 1000, 5000, .5, {{true, Always, 0, 0, 0, 1000}, {false, Always, 0, 0, 300, 300}, {false, Above, .95, 0, 0, 700}}, .94, .97},
        {TEXT("60,000, main backs up, no overflow"), 1000, 5000, .5, {{true, Always, 0, 0, 0, 300}, {false, Always, 0, 0, 300, 300}}, .9, 1.01},
        {TEXT("60,000, overflow, 4 pieces"), 1000, 5000, .5, {{true, Always, 0, 0, 0, 1000}, {false, Always, 0, 0, 300, 300}, {false, Above, .95, 0, 0, 700}}, .94, .97, 0, false, 4},
        {TEXT("60,000, overflow, holds 50,000"), 1000, 50000, .94, {{true, Always, 0, 0, 0, 1000}, {false, Always, 0, 0, 300, 300}, {false, Above, .95, 0, 0, 700}}, .94, .97},
        {TEXT("60,000, overflow, 4x port boxes"), 1000, 5000, .5, {{true, Always, 0, 0, 0, 1000}, {false, Always, 0, 0, 300, 300}, {false, Above, .95, 0, 0, 700}}, .94, .97, 0, false, 1, 10, 4},
        {TEXT("60,000, overflow, no head"), 1000, 5000, .5, {{true, Always, 0, 0, 0, 1000}, {false, Always, 0, 0, 300, 300}, {false, Above, .95, 0, 0, 700}}, .94, .97, 0, false, 1, 0},
        {TEXT("60,000, two outputs, no rules"), 1000, 5000, .5, {{true, Always, 0, 0, 0, 1000}, {false, Always, 0, 0, 300, 300}, {false, Always, 0, 0, 0, 700}}},
        {TEXT("60,000, overflow, source 54,000"), 1000, 5000, .5, {{true, Always, 0, 0, 900, 900}, {false, Always, 0, 0, 300, 300}, {false, Above, .95, 0, 0, 600}}, .94, .97},
        {TEXT("6,000, overflow"), 100, 1000, .5, {{true, Always, 0, 0, 0, 100}, {false, Always, 0, 0, 30, 30}, {false, Above, .95, 0, 0, 70}}, .94, .97},
        {TEXT("15,000, overflow"), 250, 2500, .5, {{true, Always, 0, 0, 0, 250}, {false, Always, 0, 0, 75, 75}, {false, Above, .95, 0, 0, 175}}, .94, .97},
        {TEXT("30,000, overflow"), 500, 5000, .5, {{true, Always, 0, 0, 0, 500}, {false, Always, 0, 0, 150, 150}, {false, Above, .95, 0, 0, 350}}, .94, .97},
        {TEXT("5 m up"), F, 100, .5, {{true, Always, 0, 0, 0, F}, {false, Always, 0, 0, 0, F, 5}}, -1, -1, 0, false, 4},
        {TEXT("8 m up"), F, 100, .5, {{true, Always, 0, 0, 0, F}, {false, Always, 0, 0, 0, F, 8}}, -1, -1, 0, false, 4},
        {TEXT("15 m up"), F, 100, .5, {{true, Always, 0, 0, 0, -1}, {false, Always, 0, 0, 0, -1, 15}}, -1, -1, 0, false, 4},
        {TEXT("25 m up"), F, 100, .5, {{true, Always, 0, 0, 0, -1}, {false, Always, 0, 0, 0, -1, 25}}, -1, -1, 0, false, 4},
        {TEXT("60,000, 8 m up"), 1000, 5000, .5, {{true, Always, 0, 0, 0, 1000}, {false, Always, 0, 0, 0, 1000, 8}}, -1, -1, 0, false, 4},
    };
    return All;
}
TSubclassOf<UFGItemDescriptor> Fluid(int32 Index) { return LoadClass<UFGItemDescriptor>(nullptr, *(FString(TEXT("/Game/FactoryGame/Resource/RawResources/")) + Fluids[Index])); }

/** Volume for a flow: a box passes about 1,000 m³ a minute for each m³ it holds (Hyperpipes' research). */
void Size(FFluidBox &Box, float Limit, float Z)
{
    Box.MaxContent = FMath::Max(5.f, Limit / 10);
    Box.FlowLimit = 100000;
    Box.Z = Box.LowZ = Box.HighZ = Z / 100;
    Box.Height = Box.LaminarHeight = 1.3f;
}
float Brim(const FFluidBox &Box) { return Box.MaxContent * (1 + Box.MaxOverfillPct); }

class FTankTestModule : public FDefaultGameModuleImpl
{
    TSet<TWeakObjectPtr<UWorld>> Done;

  public:
    virtual void StartupModule() override
    {
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float) {
                                                 for (const FWorldContext &Context : GEngine ? GEngine->GetWorldContexts() : TIndirectArray<FWorldContext>())
                                                     if (UWorld *World = Context.World(); World && World->IsGameWorld() && World->GetNetMode() == NM_DedicatedServer && World->HasBegunPlay() &&
                                                                                          AFGPipeSubsystem::Get(World) && !Done.Contains(World))
                                                     {
                                                         Done.Add(World);
                                                         World->SpawnActor<ATankTestManager>(FVector(0, 0, 150000), FRotator::ZeroRotator);
                                                     }
                                                 return true;
                                             }),
                                             2.f);
    }
};
} // namespace
IMPLEMENT_MODULE(FTankTestModule, TankTest)

void UTankPort::BeginPlay()
{
    Super::BeginPlay();
    SetFluidIntegrant(this); // not the building
    auto *Tank = CastChecked<ATestTank>(GetOwner());
    Size(Box, Tank->Limit * Tank->BoxScale, GetComponentLocation().Z);
    Box.AddedPressure = bIn ? 0 : Head;
    if (IsConnected())
        AFGPipeSubsystem::Get(GetWorld())->RegisterFluidIntegrant(this);
}
void UTankPort::EndPlay(const EEndPlayReason::Type Reason)
{
    if (AFGPipeSubsystem *Pipes = AFGPipeSubsystem::Get(GetWorld()))
        Pipes->UnregisterFluidIntegrant(this);
    Super::EndPlay(Reason);
}

ATestTank::ATestTank()
{
    bReplicates = true;
    mFactoryTickFunction.bCanEverTick = true;
    if (!RootComponent)
        SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    for (int32 Index = 0; Index < Most; ++Index)
    {
        auto *Port = CreateDefaultSubobject<UTankPort>(*FString::Printf(TEXT("Port%d"), Index));
        Port->SetupAttachment(RootComponent);
        Port->SetPipeConnectionType(EPipeConnectionType::PCT_ANY);
        Port->SetRelativeLocationAndRotation(FRotator(0, Index * 90, 0).RotateVector(FVector(500, 0, 0)), FRotator(0, Index * 90, 0));
        Ports.Add(Port);
    }
}

void ATestTank::Factory_Tick(float Dt)
{
    Super::Factory_Tick(Dt);
    if (!HasAuthority() || Rig == INDEX_NONE)
        return;
    for (const bool bInputs : {true, false})
        for (UTankPort *Port : Ports)
        {
            if (!Port->IsConnected() || Port->bIn != bInputs || Port->Rule == ETankOpen::Off)
                continue;
            float &In = Stored[Port->Room];
            float Move = 0;
            if (bInputs)
            {
                TSubclassOf<UFGItemDescriptor> &Own = Fluid[Port->Room];
                const TSubclassOf<UFGItemDescriptor> Offered = Port->GetFluidDescriptor();
                if (!Offered || (Own && Own != Offered && (bLocked || In > 0)))
                    continue;
                Own = Offered;
                Move = FMath::Clamp((Port->Rule == ETankOpen::Below ? Port->At * Holds : Holds) - In, 0.f, FMath::Min(Limit * Dt, Port->Box.Content));
                In += Move;
                Port->Box.Content -= Move;
            }
            else
            {
                if (Port->Rule == ETankOpen::Batch)
                {
                    const bool bNow = In >= Holds * (Port->bRunning ? Port->Stop : Port->At);
                    Port->Starts += bNow && !Port->bRunning;
                    Port->bRunning = bNow;
                    if (!bNow)
                        continue;
                }
                Move = FMath::Clamp(In - (Port->Rule == ETankOpen::Above ? Port->At * Holds : 0), 0.f, FMath::Min(Limit * Dt, FMath::Max(0.f, Brim(Port->Box) - Port->Box.Content)));
                In -= Move;
                Port->Box.Content += Move;
            }
            Port->Moved += Move;
        }
    Low = FMath::Min(Low, Stored[0] / Holds), High = FMath::Max(High, Stored[0] / Holds);
}

ATankEnd::ATankEnd()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    Pipe = CreateDefaultSubobject<UFGPipeConnectionComponent>(TEXT("Pipe"));
    Pipe->SetupAttachment(RootComponent);
    Pipe->SetPipeConnectionType(EPipeConnectionType::PCT_ANY);
}
void ATankEnd::BeginPlay()
{
    Super::BeginPlay();
    Pipe->SetFluidIntegrant(this);
}
void ATankEnd::EndPlay(const EEndPlayReason::Type Reason)
{
    if (AFGPipeSubsystem *Pipes = AFGPipeSubsystem::Get(GetWorld()))
        Pipes->UnregisterFluidIntegrant(this);
    Super::EndPlay(Reason);
}
void ATankEnd::Step(float Dt)
{
    const float Could = bSource ? Brim(Box) - Box.Content : Box.Content;
    const float Move = FMath::Max(0.f, Rate > 0 ? FMath::Min(Could, Rate * Dt) : Could);
    Box.Content += bSource ? Move : -Move;
    Moved += Move;
}

ATankTestManager::ATankTestManager()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ATankTestManager::Build()
{
    for (TActorIterator<ATestTank> It(GetWorld()); It; ++It)
    {
        bLoaded = true;
        FString Text;
        for (UTankPort *Port : It->Ports)
            if (Port->Rule != ETankOpen::Off || Port->IsConnected())
                Text += FString::Printf(TEXT(" [%s network %d %s box %.2f]"), *Port->GetName(), Port->GetPipeNetworkID(), *GetNameSafe(Port->GetFluidDescriptor()), Port->Box.Content);
        UE_LOG(LogTankTest, Display, TEXT("loaded rig %d: stored %.1f / %.1f%s"), It->Rig, It->Stored[0], It->Stored[1], *Text);
        Attach(*It);
    }
    if (bLoaded)
        return;
    UClass *PipeClass = LoadClass<AFGBuildable>(nullptr, TEXT("/Game/FactoryGame/Buildable/Factory/PipelineMk2/Build_PipelineMK2.Build_PipelineMK2_C"));
    auto *Buildables = AFGBuildableSubsystem::Get(GetWorld());
    for (int32 Rig = 0; Rig < Cases().Num(); ++Rig)
    {
        const FCase &Case = Cases()[Rig];
        const FTransform Where(FRotator::ZeroRotator, GetActorLocation() + FVector(0, Rig * 8000., 0));
        auto *Tank = Cast<ATestTank>(Buildables->BeginSpawnBuildable(ATestTank::StaticClass(), Where));
        if (!Tank || !PipeClass)
        {
            UE_LOG(LogTankTest, Error, TEXT("TANKTEST FAIL %s: no tank or pipe"), Case.Name);
            continue;
        }
        Tank->Rig = Rig, Tank->Limit = Case.Limit, Tank->Holds = Case.Holds, Tank->bLocked = Case.bLocked, Tank->BoxScale = Case.BoxScale;
        Tank->Stored = {Case.Holds * Case.Start, Case.Holds * Case.Start};
        Tank->Fluid = {Fluid(Case.Fluid), Fluid(1)};
        for (int32 Index = 0; Index < Case.Ports.Num(); ++Index)
        {
            const FPortCase &Is = Case.Ports[Index];
            UTankPort *Port = Tank->Ports[Index];
            Port->bIn = Is.bIn, Port->Rule = Is.Rule, Port->At = Is.At, Port->Stop = Is.Stop, Port->Room = Is.Room, Port->Head = Case.Head;
        }
        Tank->FinishSpawning(Where);
        for (int32 Index = 0; Index < Case.Ports.Num(); ++Index)
        {
            UTankPort *Port = Tank->Ports[Index];
            const FVector From = Port->GetComponentLocation(), To = From + Port->GetForwardVector() * 2000 + FVector(0, 0, Case.Ports[Index].Rise * 100);
            UFGPipeConnectionComponentBase *Before = Port;
            for (int32 Piece = 0; Piece < Case.Pieces; ++Piece)
            {
                const FTransform T(FRotationMatrix::MakeFromX(To - From).Rotator(), FMath::Lerp(From, To, double(Piece) / Case.Pieces));
                const FVector Local = T.InverseTransformPosition(FMath::Lerp(From, To, double(Piece + 1) / Case.Pieces));
                auto *Pipe = Cast<AFGBuildablePipeline>(Buildables->BeginSpawnBuildable(PipeClass, T));
                if (TArray<FSplinePointData> *Spline = Pipe->GetMutableSplinePointData())
                    *Spline = {FSplinePointData(FVector::ZeroVector, Local), FSplinePointData(Local, Local)};
                Pipe->FinishSpawning(T);
                Before->SetConnection(Pipe->GetPipeConnection0());
                Before = Pipe->GetPipeConnection1();
            }
        }
        Attach(Tank);
    }
}

/** A source or drain on the far end of each port's pipe. Those aren't saved, so this runs after a load too. */
void ATankTestManager::Attach(ATestTank *Tank)
{
    auto *Pipes = AFGPipeSubsystem::Get(GetWorld());
    const FCase &Case = Cases()[Tank->Rig];
    for (int32 Index = 0; Index < Case.Ports.Num(); ++Index)
    {
        const FPortCase &Is = Case.Ports[Index];
        UTankPort *Port = Tank->Ports[Index];
        TArray<AFGBuildablePipeline *> Run;
        for (UFGPipeConnectionComponentBase *At = Port; At && At->GetConnection();)
        {
            auto *Pipe = Cast<AFGBuildablePipeline>(At->GetConnection()->GetOwner());
            if (!Pipe)
                break;
            Run.Add(Pipe);
            At = Pipe->GetPipeConnection1();
        }
        if (Run.Num() != Case.Pieces)
        {
            UE_LOG(LogTankTest, Error, TEXT("TANKTEST FAIL %s: port %d has %d pipes"), Case.Name, Index, Run.Num());
            ++Bad;
            continue;
        }
        UFGPipeConnectionComponentBase *Free = Run.Last()->GetPipeConnection1();
        auto *End = GetWorld()->SpawnActor<ATankEnd>(Free->GetComponentLocation(), FRotator(0, Index * 90 + 180, 0));
        End->bSource = Is.bIn, End->Rate = Is.Rate;
        Size(End->Box, Case.Limit, Free->GetComponentLocation().Z);
        End->Pipe->SetConnection(Free);
        Lines.Add({Tank, Port, End, Run});
        TArray<IFGFluidIntegrantInterface *> Parts = {End};
        for (AFGBuildablePipeline *Pipe : Run)
            Parts.Add(Pipe);
        if (!bLoaded)
            Parts.Add(Port);
        for (IFGFluidIntegrantInterface *Part : Parts)
            Pipes->UnregisterFluidIntegrant(Part);
        for (IFGFluidIntegrantInterface *Part : Parts)
            Pipes->RegisterFluidIntegrant(Part);
        if (!bLoaded)
            Pipes->TrySetNetworkFluidDescriptor(Port->GetPipeNetworkID(), Fluid(Is.Room == 1 ? 1 : Is.bIn ? Is.Fluid : Case.Fluid));
    }
}

void ATankTestManager::Tick(float Dt)
{
    Super::Tick(Dt);
    Clock += Dt;
    if (Stage == 0 && Clock > 10)
        Build(), Stage = 1;
    for (FLine &Line : Lines)
    {
        const float Limit = Line.Tank->Limit;
        for (AFGBuildablePipeline *Pipe : Line.Pipes)
        {
            Pipe->mFlowLimit = Pipe->GetFluidBox()->FlowLimit = Limit;
            Pipe->GetFluidBox()->MaxContent = FMath::Max(Pipe->GetFluidBox()->MaxContent, Limit * .4f);
        }
        Line.End->Step(Dt);
    }
    if (Stage == 1 && Clock > 90)
    {
        Stage = 2, Window = 0;
        for (FLine &Line : Lines)
            Line.End->Moved = Line.Port->Moved = Line.Port->Starts = 0, Line.Tank->Low = 1e9, Line.Tank->High = 0;
    }
    else if (Stage == 2 && (Window += Dt) >= 48)
        Stage = 3, Report();
}

void ATankTestManager::Report()
{
    ATestTank *Last = nullptr;
    int32 Index = 0;
    const auto Check = [this](bool bGood, const FString &What) {
        ++(bGood ? Good : Bad);
        UE_LOG(LogTankTest, Display, TEXT("TANKTEST %s%s %s"), bLoaded ? TEXT("loaded ") : TEXT(""), bGood ? TEXT("pass") : TEXT("FAIL"), *What);
    };
    for (FLine &Line : Lines)
    {
        ATestTank *Tank = Line.Tank;
        const FCase &Case = Cases()[Tank->Rig];
        if (Tank != Last)
        {
            Last = Tank, Index = 0;
            const FString Text = FString::Printf(TEXT("%s: level %.1f%% to %.1f%%"), Case.Name, Tank->Low * 100, Tank->High * 100);
            Check(Case.High < 0 || (Tank->Low >= Case.Low && Tank->High <= Case.High), Text);
        }
        const FPortCase &Is = Case.Ports[Index];
        const double Tanked = Line.Port->Moved / Window, Ended = Line.End->Moved / Window;
        const FString Text = FString::Printf(TEXT("%s: port %d %s %.0f a minute, far end %.0f, expected %.0f; pipe %.0f%% full, box %.0f%%, starts %d, network %d %s"), Case.Name, Index,
                                             Is.bIn ? TEXT("in") : TEXT("out"), Tanked * 60, Ended * 60, Is.Expect * 60, Line.Pipes[0]->GetFluidBox()->Content / Line.Pipes[0]->GetFluidBox()->MaxContent * 100,
                                             Line.Port->Fill() * 100, Line.Port->Starts, Line.Port->GetPipeNetworkID(), *GetNameSafe(Line.Port->GetFluidDescriptor()));
        const float Slack = FMath::Max(.05f, .03f * Is.Expect);
        Check(Is.Expect < 0 || (FMath::Abs(Tanked - Is.Expect) <= Slack && FMath::Abs(Ended - Is.Expect) <= Slack), Text);
        ++Index;
    }
    UE_LOG(LogTankTest, Display, TEXT("TANKTEST%s done: %d passed, %d failed"), bLoaded ? TEXT(" loaded") : TEXT(""), Good, Bad);
}
