// In-game checks, compiled only into scripts/self-test.sh builds (HYPERSTORAGE_SELFTEST=1). On a fresh dedicated server, 10 s after the
// world starts: ports against the game's own containers, stacking with the real hologram, gauges, items through every port on
// Mk.6 belts, and rules. Ends with "SELFTEST done: N passed, M failed". Save then and load it: the next run checks what the save kept and ends
// the same way. The game must not pause (FG.DSAutoPause False). Never ship it.
#include "Buildables/FGBuildableConveyorBelt.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "FGBuildableSubsystem.h"
#include "FGCategory.h"
#include "FGCharacterPlayer.h"
#include "FGConstructDisqualifier.h"
#include "FGFactoryConnectionComponent.h"
#include "FGInventoryComponent.h"
#include "FGInventoryLibrary.h"
#include "FGRecipeManager.h"
#include "FGUseableInterface.h"
#include "Hologram/FGHologram.h"

struct FHyperstorageSelfTest
{
    AHyperstorageSubsystem *Mod;
    UWorld *World = Mod->GetWorld();
    const FVector Base = FVector(0, 0, 60000);
    UClass *Plate = Load<UFGItemDescriptor>(TEXT("Resource/Parts/IronPlate/Desc_IronPlate"));
    UClass *Mk1 = Load<AFGBuildable>(TEXT("Buildable/Factory/StorageContainerMk1/Build_StorageContainerMk1"));
    UClass *Mk2 = Load<AFGBuildable>(TEXT("Buildable/Factory/StorageContainerMk2/Build_StorageContainerMk2"));
    UClass *Mk6 = Load<AFGBuildable>(TEXT("Buildable/Factory/ConveyorBeltMk6/Build_ConveyorBeltMk6"));
    int32 Passes = 0, Failures = 0;

    struct FSize
    {
        UClass *Class, *Recipe;
        double Width, Length, Height;
        int32 Slots, In, Out;
        /** Plates it holds. */
        int32 Room() const { return Slots == 1 ? 1000000 : Slots * 200; }
        /** Where a port is: x, and the height of its floor. One alone is in the middle; a narrow container's two are one above the other. */
        FVector At(int32 Index, int32 Of) const { return Of == 1 ? FVector::ZeroVector : Width < 600 ? FVector(0, 0, Index * 400) : FVector(Index % 2 ? 250 : -250, 0, Index / 2 * 400); }
    };
#define HYPERSTORAGE_SIZE(Name) AHyperstorage##Name::StaticClass(), UHyperstorage##Name##Recipe::StaticClass()
    const TArray<FSize> Sizes = {{HYPERSTORAGE_SIZE(Half), 500, 500, 400, 24, 1, 1},        {HYPERSTORAGE_SIZE(Standard), 500, 1000, 400, 48, 1, 1},
                                 {HYPERSTORAGE_SIZE(Tall), 500, 1000, 800, 96, 2, 2},       {HYPERSTORAGE_SIZE(Double), 1000, 1000, 400, 96, 2, 2},
                                 {HYPERSTORAGE_SIZE(Vault), 1000, 1000, 800, 200, 4, 4},    {HYPERSTORAGE_SIZE(Splitter), 1000, 1000, 800, 200, 1, 4},
                                 {HYPERSTORAGE_SIZE(Collector), 1000, 1000, 800, 200, 4, 1}, {HYPERSTORAGE_SIZE(Silo), 1000, 1000, 1600, 1, 2, 2}};
#undef HYPERSTORAGE_SIZE

    template <typename T> static UClass *Load(const FString &Path) { return LoadClass<T>(nullptr, *FString::Printf(TEXT("/Game/FactoryGame/%s.%s_C"), *Path, *FPaths::GetBaseFilename(Path))); }
    void Check(bool bPass, const FString &What)
    {
        ++(bPass ? Passes : Failures);
        UE_LOG(LogHyperstorage, Display, TEXT("SELFTEST %s: %s"), bPass ? TEXT("pass") : TEXT("FAIL"), *What);
    }
    void Later(float Seconds, TFunction<void()> Then)
    {
        FTimerHandle Timer;
        Mod->GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Mod, MoveTemp(Then)), Seconds, false);
    }
    void Finish() { UE_LOG(LogHyperstorage, Display, TEXT("SELFTEST done: %d passed, %d failed"), Passes, Failures); }

    template <typename T> T *Build(UClass *Class, const FVector &At, TFunctionRef<void(T *)> Before = [](T *) {})
    {
        const FTransform Where(At);
        auto *Out = Class ? Cast<T>(AFGBuildableSubsystem::Get(World)->BeginSpawnBuildable(Class, Where)) : nullptr;
        if (!Out)
        {
            Check(false, TEXT("could not build ") + GetNameSafe(Class));
            return nullptr;
        }
        Before(Out);
        Out->FinishSpawning(Where);
        return Out;
    }
    static UFGFactoryConnectionComponent *Port(const AActor *Of, const TCHAR *Name)
    {
        TInlineComponentArray<UFGFactoryConnectionComponent *> Ports(Of);
        for (UFGFactoryConnectionComponent *Each : Ports)
            if (Each->GetName() == Name)
                return Each;
        return nullptr;
    }
    static UStaticMeshComponent *Part(const AActor *Of, const TCHAR *Name)
    {
        TInlineComponentArray<UStaticMeshComponent *> All(Of);
        for (UStaticMeshComponent *Each : All)
            if (Each->GetName() == Name)
                return Each;
        return nullptr;
    }
    AFGBuildableConveyorBelt *Belt(UFGFactoryConnectionComponent *Out, UFGFactoryConnectionComponent *In)
    {
        if (!Out || !In)
        {
            Check(false, TEXT("a port is missing"));
            return nullptr;
        }
        const FVector Along = In->GetComponentLocation() - Out->GetComponentLocation();
        return Build<AFGBuildableConveyorBelt>(Mk6, Out->GetComponentLocation(), [&](AFGBuildableConveyorBelt *New) {
            *New->GetMutableSplinePointData() = {FSplinePointData(FVector::ZeroVector, Along), FSplinePointData(Along, Along)};
            New->GetConnection0()->SetDirection(EFactoryConnectionDirection::FCD_INPUT);
            New->GetConnection1()->SetDirection(EFactoryConnectionDirection::FCD_OUTPUT);
            New->GetConnection0()->SetConnection(Out);
            New->GetConnection1()->SetConnection(In);
        });
    }
    /** This many plates, whatever its slots hold. */
    void Put(AFGBuildableStorage *Box, int32 Items)
    {
        for (int32 Slot = 0; Items > 0 && Slot < Box->GetStorageInventory()->GetSizeLinear(); ++Slot)
        {
            const int32 Here = FMath::Min(Items, Box->GetStorageInventory()->GetSlotSize(Slot, Plate));
            Box->GetStorageInventory()->AddStackToIndex(Slot, FInventoryStack(Here, Plate), false);
            Items -= Here;
        }
    }
    void Fill(AFGBuildableStorage *Box, int32 Slots)
    {
        for (int32 Slot = 0; Slot < Slots; ++Slot)
            Box->GetStorageInventory()->AddStackToIndex(Slot, FInventoryStack(200, Plate), false);
    }
    int32 Count(AFGBuildableStorage *Box) const { return Box ? Box->GetStorageInventory()->GetNumItems(Plate) : -1; }

    // --- Where things are ---------------------------------------------------------------------------------------------
    void Ports()
    {
        auto *Game = Build<AFGBuildableStorage>(Mk2, Base);
        for (int32 Lane = 0; Game && Lane < Sizes.Num(); ++Lane)
        {
            const FSize &Size = Sizes[Lane];
            auto *Each = Build<AHyperstorageContainer>(Size.Class, Base + FVector(2000 * (Lane + 1), 0, 0));
            if (!Each)
                continue;
            // Ours must meet belts just as the game's do: at the heights of the Industrial container's ports, as far inside the end.
            const auto Same = [&](bool bIn, int32 Index, int32 Of) {
                const FString Port = FString::Printf(TEXT("%s%d"), bIn ? TEXT("Input") : TEXT("Output"), Index);
                const UFGFactoryConnectionComponent *Mine = this->Port(Each, *Port);
                const FVector At = Size.At(Index, Of), Off = FVector(At.X, (bIn ? 1 : -1) * (1000 - Size.Length) / 2, 0);
                TInlineComponentArray<UFGFactoryConnectionComponent *> All(Game);
                bool bMet = false;
                for (const UFGFactoryConnectionComponent *Theirs : All)
                {
                    const FVector Place = Theirs->GetComponentLocation() - Game->GetActorLocation();
                    bMet |= Mine && Theirs->GetDirection() == Mine->GetDirection() && Mine->GetConnectorNormal().Equals(Theirs->GetConnectorNormal(), .01) &&
                            FMath::IsNearlyEqual(Place.Z, At.Z + 100, 1.) && (Mine->GetComponentLocation() - Each->GetActorLocation() - Off).Equals(Place, .5);
                }
                Check(bMet, FString::Printf(TEXT("%s of %s is where the game has one"), *Port, *Size.Class->GetName()));
            };
            for (int32 Index = 0; Index < Size.In; ++Index)
                Same(true, Index, Size.In);
            for (int32 Index = 0; Index < Size.Out; ++Index)
                Same(false, Index, Size.Out);
            Check(!Port(Each, *FString::Printf(TEXT("Input%d"), Size.In)) && !Port(Each, *FString::Printf(TEXT("Output%d"), Size.Out)), Size.Class->GetName() + TEXT(" has no more ports than that"));
            const FString Name = Each->GetClass()->GetName();
            const double Half = Size.Width / 2, Tall = Size.Height, Shoulder = FMath::Min(Tall, Size.Slots == 1 ? 400. : Tall); // the Silo's is its base's
            const UFGFactoryConnectionComponent *Side = Port(Each, TEXT("Reject0"));
            Check(Side && Side->GetDirection() == EFactoryConnectionDirection::FCD_OUTPUT && Side->GetConnectorNormal().Equals(FVector(1, 0, 0), .01) &&
                      (Side->GetComponentLocation() - Each->GetActorLocation()).Equals(FVector(Half - 82, 0, 100), .5),
                  Name + TEXT(": the side port faces out of the side"));
            // The models, turned and placed: each port's lights are at its mouth, and the body is inside its space.
            for (const TCHAR *Light : {TEXT("Input0Light"), TEXT("Output0Light"), TEXT("Reject0Light")})
            {
                const UStaticMeshComponent *Lit = Part(Each, Light);
                const UFGFactoryConnectionComponent *At = Port(Each, *FString(Light).LeftChop(5));
                const FVector Off = Lit && At ? Lit->Bounds.Origin - At->GetComponentLocation() : FVector::ZeroVector;
                Check(Lit && Lit->GetStaticMesh() && Lit->GetMaterial(0) && At && FVector::DotProduct(Off, At->GetConnectorNormal()) > 15 && Off.Size() < 140,
                      FString::Printf(TEXT("%s: %s is at its port (%s)"), *Name, Light, *Off.ToCompactString()));
            }
            const UStaticMeshComponent *Body = Part(Each, TEXT("Body"));
            const FBox Box = Body ? Body->Bounds.GetBox().ShiftBy(-Each->GetActorLocation()) : FBox(ForceInit);
            Check(Body && Body->GetStaticMesh() && Box.Min.Z > -1 && Box.Max.Z < Tall + 10 && Box.Max.Z > Tall - 20 && Box.Max.X <= Half && Box.Min.X >= -Half && Box.Max.Y <= Size.Length / 2 + 50 && Box.Min.Y >= -Size.Length / 2 - 50,
                  FString::Printf(TEXT("%s: body %s"), *Name, *Box.ToString()));
            FHitResult Hit;
            const auto Hits = [&](const FVector &From, const FVector &To) { return Each->ActorLineTraceSingle(Hit, Each->GetActorLocation() + From, Each->GetActorLocation() + To, ECC_Visibility, FCollisionQueryParams()); };
            Check(Hits(FVector(0, 0, 2000), FVector(0, 0, -100)) && FMath::Abs(Hit.ImpactPoint.Z - Each->GetActorLocation().Z - Tall + 14) < 2, Name + TEXT(": you can stand on the roof"));
            // On the cut-off shoulder, the slab and not the corner of a box: 41 cm in and 41 cm down.
            Check(Hits(FVector(Half - 46, 150, 2000), FVector(Half - 46, 150, -100)) && FMath::Abs(Hit.ImpactPoint.Z - Each->GetActorLocation().Z - Shoulder + 14 + 41) < 3,
                  FString::Printf(TEXT("%s: the shoulder slopes (%.0f)"), *Name, Hit.ImpactPoint.Z - Each->GetActorLocation().Z));
            // What a monitor is put on: the collar round a port, and the Silo's tank all round.
            Check(Hits(FVector(Size.At(0, Size.Out).X, 900, 300), FVector(Size.At(0, Size.Out).X, 0, 300)) && FMath::Abs(Hit.ImpactPoint.Y - Each->GetActorLocation().Y - (Size.Length / 2 - 60 + 38)) < 3, FString::Printf(TEXT("%s: the collar round a port is solid (%.0f)"), *Name, Hit.ImpactPoint.Y - Each->GetActorLocation().Y));
            for (int32 Angle = 0; Size.Slots == 1 && Angle < 360; Angle += 15)
            {
                const FVector Way = FRotator(0, Angle, 0).Vector() * 1000, Up(0, 0, 900);
                const double Out = Hits(Way + Up, Up) ? FVector::Dist2D(Hit.ImpactPoint, Each->GetActorLocation()) : 0;
                const double Want = Angle % 180 == 90 ? 463 : Angle == 0 ? 474 : Angle == 180 ? 483 : 408;
                Check(FMath::Abs(Out - Want) < 6 && FVector::DotProduct(Hit.ImpactNormal, Way) > 970, FString::Printf(TEXT("%s: the tank at %d degrees is %.0f out"), *Name, Angle, Out));
            }
            Each->Destroy();
        }
        if (Game)
            Game->Destroy();
    }

    /** One of Recipe's containers put on Under by the real hologram, as the build gun does. */
    void Stack(AFGCharacterPlayer *By, UClass *Recipe, AFGBuildable *Under, double Up, bool bWanted)
    {
        const FString What = FString::Printf(TEXT("%s on %s"), *GetNameSafe(Recipe), *GetNameSafe(Under ? Under->GetClass() : nullptr));
        AFGHologram *H = Under ? AFGHologram::SpawnHologramFromRecipe(Recipe, By, Under->GetActorLocation(), By) : nullptr;
        if (!H)
            return Check(false, What + TEXT(": no hologram"));
        const FVector Top = Under->GetActorLocation() + FVector(0, 0, Up);
        const FHitResult Hit(Under, Under->FindComponentByClass<UPrimitiveComponent>(), Top, FVector::UpVector);
        const bool bValid = H->IsValidHitResult(Hit);
        H->UpdateHologramPlacement(Hit);
        H->ValidatePlacementAndCost(By->GetInventory());
        TArray<TSubclassOf<UFGConstructDisqualifier>> Against;
        H->GetConstructDisqualifiers(Against);
        FString Why;
        for (const TSubclassOf<UFGConstructDisqualifier> &Each : Against)
            if (!Each->GetName().Contains(TEXT("Unaffordable")) && !Each->GetName().Contains(TEXT("Initializing"))) // the test player carries nothing
                Why += TEXT(" ") + Each->GetName();
        const bool bOn = bValid && Why.IsEmpty() && H->GetActorLocation().Equals(Under->GetActorLocation() + FVector(0, 0, Up), 1);
        TArray<AActor *> Children;
        auto *New = bOn && bWanted ? Cast<AFGBuildable>(H->Construct(Children, FNetConstructionID())) : nullptr;
        Check(bOn == bWanted && (!bWanted || New), FString::Printf(TEXT("%s: valid %d, at %s, against it:%s"), *What, bValid, *(H->GetActorLocation() - Under->GetActorLocation()).ToCompactString(), *Why));
        H->Destroy();
        if (New)
            New->Destroy();
    }
    void Stacking()
    {
        FActorSpawnParameters Always;
        Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FVector At = Base + FVector(0, 20000, 0);
        auto *By = World->SpawnActor<AFGCharacterPlayer>(LoadClass<AFGCharacterPlayer>(nullptr, TEXT("/Game/FactoryGame/Character/Player/Char_Player.Char_Player_C")), At + FVector(0, 0, 5000), FRotator::ZeroRotator, Always);
        for (int32 Lane = 0; By && Lane < Sizes.Num(); ++Lane)
            if (auto *Under = Build<AFGBuildable>(Sizes[Lane].Class, At + FVector(5000 * Lane, 0, 0)))
            {
                Stack(By, Sizes[Lane].Recipe, Under, Sizes[Lane].Height, true);
                Under->Destroy();
            }
        Check(By != nullptr, TEXT("a player to build with"));
        if (By)
            By->Destroy();
    }
    void Menu()
    {
        const auto *Box = GetDefault<AHyperstorageVault>();
        Check(IFGUseableInterface::Execute_IsUseable(Box) && !Box->RunsOnPower(), TEXT("the Use key works on it, and it needs no power"));
        for (const FSize &Size : Sizes)
        {
            UClass *Recipe = Size.Recipe;
            Check(AFGRecipeManager::Get(World)->IsRecipeAvailable(Recipe), Recipe->GetName() + TEXT(" is unlocked"));
            const TArray<FItemAmount> Product = UFGRecipe::GetProducts(Recipe);
            const auto *Entry = Product.Num() ? Cast<UFGBuildingDescriptor>(Product[0].ItemClass->GetDefaultObject()) : nullptr;
            Check(Entry && UFGItemDescriptor::GetCategory(Entry->GetClass()) && Recipe->GetDefaultObject<UFGRecipe>()->GetIngredients().Num() >= 2 && UFGItemDescriptor::GetSmallIcon(Entry->GetClass()) && UFGBuildingDescriptor::GetBuildableClass(Entry->GetClass()) == Size.Class, Recipe->GetName() + TEXT(" has its place, icon and cost"));
        }
    }

    // --- Gauges -------------------------------------------------------------------------------------------------------
    struct FGauge
    {
        AHyperstorageContainer *Box;
        uint8 Want;
        const FSize *Size;
    };
    TArray<FGauge> Gauges;
    void SetGauges()
    {
        int32 Lane = 0;
        for (const FSize &Size : Sizes)
        {
            const int32 Room = Size.Room();
            for (const auto &[Items, Want] : {TPair<int32, uint8>(0, 0), TPair<int32, uint8>(1, 1), TPair<int32, uint8>(Room / 2, 10), TPair<int32, uint8>(Room - 1, 19), TPair<int32, uint8>(Room, 20)})
                if (auto *Box = Build<AHyperstorageContainer>(Size.Class, Base + FVector(2000 * Lane++, -20000, 0)))
                {
                    Put(Box, Items);
                    Check(Box->GetStorageInventory()->GetSizeLinear() == Size.Slots && Count(Box) == Items, FString::Printf(TEXT("%s has %d slots and took %d plates"), *Size.Class->GetName(), Size.Slots, Items));
                    Gauges.Add({Box, Want, &Size});
                }
        }
    }
    void ReadGauges()
    {
        for (const auto &[Box, Want, Size] : Gauges)
        {
            const UStaticMeshComponent *Bar = Part(Box, TEXT("Gauge"));
            const float Full = Bar && Bar->GetStaticMesh() ? Bar->GetStaticMesh()->GetBoundingBox().Max.Z : 0;
            const double Top = Bar ? Bar->Bounds.GetBox().Max.Z - Box->GetActorLocation().Z : 0;
            Check(Box->GetFill() == Want && Bar && Full > 0 && Bar->GetVisibleFlag() == (Want > 0) && (!Want || FMath::IsNearlyEqual(Top, (Size->Slots == 1 ? 460 : 103) + Full * Want / 20., 1.)),
                  FString::Printf(TEXT("%s with %d plates: gauge %d of 20 (want %d), bar up to %.0f"), *Box->GetClass()->GetName(), Count(Box), Box->GetFill(), Want, Top));
            // Taken down, everything in it comes back, in stacks a crate can hold.
            TArray<FInventoryStack> Refund;
            IFGDismantleInterface::Execute_GetDismantleRefund(Box, Refund, true);
            int32 Back = 0, Largest = 0;
            for (const FInventoryStack &Each : Refund)
                if (Each.Item.GetItemClass() == Plate)
                    Back += Each.NumItems, Largest = FMath::Max(Largest, Each.NumItems);
            Check(Back == Count(Box) && (Size->Slots > 1 || Largest <= 200), FString::Printf(TEXT("%s gives back %d of %d when dismantled, at most %d together"), *Box->GetClass()->GetName(), Back, Count(Box), Largest));
            // Off the last run's: the save keeps the half-full ones.
            if (Want != 10)
                Box->Destroy();
        }
    }

    // --- Belts --------------------------------------------------------------------------------------------------------
    struct FRun
    {
        FString Name;
        AFGBuildableStorage *Box = nullptr;
        TArray<AFGBuildableStorage *> From, To;
        TArray<int32> Before; // From's, then To's
        AFGBuildableStorage *Rejects = nullptr;
    };
    TArray<FRun> Runs;
    void SetBelts()
    {
        int32 Lane = 0;
        for (const FSize &Size : Sizes)
        {
            const FVector At = Base + FVector(20000 + 10000 * Lane++, 0, 0);
            FRun &Run = Runs.AddDefaulted_GetRef();
            Run.Name = Size.Class->GetName();
            Run.Box = Build<AFGBuildableStorage>(Size.Class, At);
            if (!Run.Box)
                continue;
            Put(Run.Box, Size.Room() / 2); // so every output has plenty, also where fewer belts come in than leave
            for (int32 Index = 0; Index < Size.In; ++Index)
            {
                Run.From.Add(Build<AFGBuildableStorage>(Mk1, At + Size.At(Index, Size.In) + FVector(0, -2000, 0)));
                Fill(Run.From.Last(), 24);
                Belt(Port(Run.From.Last(), TEXT("Output1")), Port(Run.Box, *FString::Printf(TEXT("Input%d"), Index)));
            }
            for (int32 Index = 0; Index < Size.Out; ++Index)
            {
                Run.To.Add(Build<AFGBuildableStorage>(Mk1, At + Size.At(Index, Size.Out) + FVector(0, 2000, 0)));
                Belt(Port(Run.Box, *FString::Printf(TEXT("Output%d"), Index)), Port(Run.To.Last(), TEXT("Input0")));
            }
            Run.Rejects = Build<AFGBuildableStorage>(Mk1, At + FVector(3000, 400, 0));
            Belt(Port(Run.Box, TEXT("Reject0")), Port(Run.Rejects, TEXT("Input0")));
        }
    }
    void ReadBelts(double Minutes)
    {
        for (const FRun &Run : Runs)
        {
            for (int32 Index = 0; Index < Run.Before.Num(); ++Index)
            {
                const bool bIn = Index < Run.From.Num();
                const int32 Which = bIn ? Index : Index - Run.From.Num();
                const double Rate = FMath::Abs(Count(bIn ? Run.From[Which] : Run.To[Which]) - Run.Before[Index]) / Minutes;
                Check(Rate > 1140 && Rate < 1260, FString::Printf(TEXT("%s %s %d on a Mk.6 belt: %.0f a minute"), *Run.Name, bIn ? TEXT("input") : TEXT("output"), Which, Rate));
            }
            Check(Count(Run.Rejects) == 0, Run.Name + TEXT(": nothing leaves by the side port while there are no rules"));
        }
    }

    // --- Rules --------------------------------------------------------------------------------------------------------
    UClass *Screw = Part(TEXT("IronScrew")), *Rod = Part(TEXT("IronRod")), *Wire = Part(TEXT("Wire")), *Cable = Part(TEXT("Cable"));
    static UClass *Part(const TCHAR *Name) { return Load<UFGItemDescriptor>(FString::Printf(TEXT("Resource/Parts/%s/Desc_%s"), Name, Name)); }
    static int32 Of(AFGBuildableStorage *Box, UClass *Item) { return Box ? Box->GetStorageInventory()->GetNumItems(Item) : 0; }
    using EKeep = EHyperstorageKeep;
    using EGive = EHyperstorageGive;
    static FHyperstorageRules Rule(EKeep Keep, const FHyperstorageItems &Items = {}, int32 Most = 0, const TArray<FHyperstorageOutput> &Outputs = {{}}, const FHyperstorageOutput &Reject = {EGive::Leftovers}) { return {Keep, Items, Most, Outputs, Reject, {}}; }

    struct FCase
    {
        FString Name;
        AHyperstorageContainer *Box = nullptr;
        AFGBuildableStorage *From = nullptr, *Side = nullptr;
        TArray<AFGBuildableStorage *> To;
        TFunction<bool(const FCase &)> Is;
        FString Counts() const
        {
            FString Text = FString::Printf(TEXT("trouble %d, waiting %d, box"), int32(Box->GetTrouble()), Box->GetWaiting());
            const auto Add = [&Text](AFGBuildableStorage *Each) {
                TArray<FInventoryStack> Stacks;
                TMap<FString, int32> Sums;
                if (Each)
                    Each->GetStorageInventory()->GetInventoryStacks(Stacks);
                for (const FInventoryStack &Stack : Stacks)
                    Sums.FindOrAdd(GetNameSafe(Stack.Item.GetItemClass())) += Stack.NumItems;
                for (const auto &[Item, Sum] : Sums)
                    Text += FString::Printf(TEXT(" %d %s"), Sum, *Item.Mid(5).LeftChop(2));
            };
            Add(Box);
            for (AFGBuildableStorage *Each : To)
                Text += TEXT(" | out"), Add(Each);
            Text += TEXT(" | side"), Add(Side);
            Text += TEXT(" | left behind"), Add(From);
            return Text;
        }
    };
    TArray<FCase> Cases;
    /** A container with rules, a source of Mix on its first input (24 stacks of Each, taking turns), and a container on every output. */
    FCase &Case(const TCHAR *Name, UClass *Class, const FHyperstorageRules &Rules, const TArray<UClass *> &Mix, int32 Each, TFunction<bool(const FCase &)> Is, bool bSide = true)
    {
        const FVector At = Base + FVector(20000 + 8000 * Cases.Num(), 40000, 0);
        FCase &New = Cases.AddDefaulted_GetRef();
        New.Name = Name;
        New.Is = MoveTemp(Is);
        New.Box = Build<AHyperstorageContainer>(Class, At);
        New.Box->SetRules(Rules);
        New.From = Build<AFGBuildableStorage>(Mk1, At + FVector(0, -2000, 0));
        for (int32 Slot = 0; Slot < 24 && Mix.Num(); ++Slot)
            New.From->GetStorageInventory()->AddStackToIndex(Slot, FInventoryStack(Each, Mix[Slot % Mix.Num()]), false);
        Belt(Port(New.From, TEXT("Output1")), Port(New.Box, TEXT("Input0")));
        const int32 Outputs = New.Box->GetOutputs().Num() - 1;
        for (int32 Index = 0; Index < Outputs; ++Index)
        {
            New.To.Add(Build<AFGBuildableStorage>(Mk1, At + (Outputs == 4 ? FVector(Index % 2 ? 250 : -250, 0, Index / 2 * 400) : FVector::ZeroVector) + FVector(0, 2000, 0)));
            Belt(New.Box->GetOutputs()[Index], Port(New.To.Last(), TEXT("Input0")));
        }
        if (bSide)
        {
            New.Side = Build<AFGBuildableStorage>(Mk1, At + FVector(3000, 400, 0));
            Belt(Port(New.Box, TEXT("Reject0")), Port(New.Side, TEXT("Input0")));
        }
        return New;
    }
    void SetCases()
    {
        UClass *One = AHyperstorageStandard::StaticClass();
        const FHyperstorageOutput Off = {EGive::Off}, Left = {EGive::Leftovers};
        const auto Gives = [](UClass *Item) { return FHyperstorageOutput{EGive::Only, {Item}}; };
        const auto Split = [this](const FCase &Now) { return Of(Now.To[0], Screw) == 60 && Of(Now.To[0], Plate) == 0 && Of(Now.Side, Plate) == 60 && Of(Now.Side, Screw) == 0 && Now.Box->GetTrouble() == EHyperstorageTrouble::None; };
        Case(TEXT("only screws"), One, Rule(EKeep::Only, {Screw}), {Plate, Screw}, 5, Split);
        Case(TEXT("all but plates"), One, Rule(EKeep::Except, {Plate}), {Plate, Screw}, 5, Split);
        // The game's containers give their last slot first.
        Case(TEXT("the first item that comes"), One, Rule(EKeep::Only), {Plate, Screw}, 5, [this, Split](const FCase &Now) { return Split(Now) && Now.Box->GetRules().Items == FHyperstorageItems{Screw}; });
        Case(TEXT("an item each way, none left over"), One, Rule(EKeep::Anything, {}, 0, {Gives(Screw)}, Gives(Plate)), {Plate, Screw}, 5, Split);
        Case(TEXT("at most 50 of each"), One, Rule(EKeep::Anything, {}, 50, {Off}), {Plate, Screw}, 5, [this](const FCase &Now) {
            return Of(Now.Box, Plate) == 50 && Of(Now.Box, Screw) == 50 && Of(Now.Side, Plate) == 10 && Of(Now.Side, Screw) == 10 && Now.To[0]->GetStorageInventory()->IsEmpty();
        });
        Case(TEXT("a sorter"), AHyperstorageSplitter::StaticClass(), Rule(EKeep::Asked, {}, 1000, {Gives(Plate), Gives(Screw), Gives(Rod), Gives(Wire)}), {Cable, Plate, Screw, Rod, Wire, Cable}, 5, [this](const FCase &Now) {
            UClass *Want[] = {Plate, Screw, Rod, Wire};
            bool bRight = Of(Now.Side, Cable) == 40;
            for (int32 Index = 0; Index < 4; ++Index)
                bRight &= Of(Now.To[Index], Want[Index]) == 20 && OnlyHas(Now.To[Index], Want[Index]);
            return bRight && OnlyHas(Now.Side, Cable);
        });
        // Some stay on the blocked output's belt.
        FCase &Spill = Case(TEXT("a full one passes on by the side while the other way out is blocked"), One, Rule(EKeep::Anything, {}, 0, {Left}), {Screw}, 5, [this](const FCase &Now) {
            return Of(Now.Box, Plate) == 9600 && Of(Now.To[0], Plate) == 4800 && Of(Now.Side, Screw) >= 90 && Of(Now.Side, Screw) < 120 && OnlyHas(Now.Side, Screw) && Now.Box->GetTrouble() == EHyperstorageTrouble::None;
        });
        Fill(Spill.Box, 48);
        Fill(Spill.To[0], 24);
        Fill(Case(TEXT("without rules, what doesn't fit goes to the side"), One, Rule(EKeep::Anything, {}, 0, {Off}), {Screw}, 5, [this](const FCase &Now) { return Of(Now.Box, Plate) == 9600 && Of(Now.Side, Screw) == 120; }).Box, 48);
        FHyperstorageOutput Some;
        Some.Leave = 450;
        Put(Case(TEXT("an output that leaves 450"), One, Rule(EKeep::Anything, {}, 0, {Some}), {}, 0, [this](const FCase &Now) { return Of(Now.Box, Plate) == 450 && Of(Now.To[0], Plate) == 50; }).Box, 500);
        FHyperstorageRules Shut;
        Shut.Closed = {true};
        Case(TEXT("a closed input"), One, Shut, {Plate}, 5, [this](const FCase &Now) { return Of(Now.Box, Plate) + Of(Now.To[0], Plate) + Of(Now.Side, Plate) == 0; });
        Case(TEXT("no way out for leftovers"), One, Rule(EKeep::Only, {Screw}), {Plate}, 5, [this](const FCase &Now) { return Of(Now.Box, Plate) + Of(Now.To[0], Plate) == 0 && Now.Box->GetTrouble() == EHyperstorageTrouble::NoWay; }, false);
        // Last: the save keeps this one.
        Fill(Case(TEXT("leftovers with nowhere to go"), One, Rule(EKeep::Only, {Screw}), {Plate}, 50, [this](const FCase &Now) {
            TArray<FInventoryStack> Refund;
            IFGDismantleInterface::Execute_GetDismantleRefund(Now.Box, Refund, true);
            int32 Back = 0;
            for (const FInventoryStack &Each : Refund)
                Back += Each.Item.GetItemClass() == Plate ? Each.NumItems : 0;
            return Of(Now.Box, Plate) + Of(Now.To[0], Plate) == 0 && Now.Box->GetTrouble() == EHyperstorageTrouble::Blocked && Now.Box->GetWaiting() == 200 && Back == 200;
        }).Side, 24);
    }
    static bool OnlyHas(AFGBuildableStorage *Box, UClass *Item)
    {
        TArray<FInventoryStack> Stacks;
        Box->GetStorageInventory()->GetInventoryStacks(Stacks);
        return !Stacks.ContainsByPredicate([Item](const FInventoryStack &Each) { return Each.Item.GetItemClass() != Item; });
    }
    void ReadCases()
    {
        for (int32 Index = 0; Index < Cases.Num(); ++Index)
        {
            const FCase &Now = Cases[Index];
            Check(Now.Is(Now), FString::Printf(TEXT("rules, %s: %s"), *Now.Name, *Now.Counts()));
            if (Index < Cases.Num() - 2)
                Now.Box->Destroy();
        }
        // The stopped one again without rules: everything comes through.
        Cases.Last(1).Box->SetRules({});
    }
    void ReadFreed()
    {
        const FCase &Now = Cases.Last(1);
        Check(Of(Now.To[0], Plate) == 120 && Now.Box->GetTrouble() == EHyperstorageTrouble::None, TEXT("rules, taken off again, the stopped belt runs empty: ") + Now.Counts());
        Now.Box->Destroy();
    }

    /** What needs no belts. */
    void RulesAtOnce()
    {
        const FVector At = Base + FVector(0, 60000, 0);
        auto *Big = Build<AHyperstorageContainer>(AHyperstorageSplitter::StaticClass(), At);
        auto *Small = Build<AHyperstorageContainer>(AHyperstorageStandard::StaticClass(), At + FVector(3000, 0, 0));
        Check(Big->GetRules().Outputs.Num() == 4 && Big->GetRules().Closed.Num() == 1 && Big->GetRules().Reject.Give == EGive::Leftovers && Big->GetOutputs().Num() == 5 && !Big->GetOutputs().Contains(nullptr), TEXT("rules, a new one has a rule for each port"));
        FHyperstorageRules Bad = Rule(EKeep(200), {Plate, nullptr, Plate, UHyperstorageVaultDescriptor::StaticClass(), Load<UFGItemDescriptor>(TEXT("Resource/RawResources/Water/Desc_Water"))}, -5, {{EGive(77), {}, -1}, {}, {}, {}, {}, {}});
        Big->SetRules(Bad);
        Check(Big->GetRules() == [&] { FHyperstorageRules Good = Rule(EKeep::Anything, {Plate}, 0, {{EGive::Off}, {}, {}, {}}); Good.Closed = {false}; return Good; }(), TEXT("rules, nonsense is put right"));
        const FHyperstorageRules Set = Rule(EKeep::Only, {Plate, Screw}, 700, {{EGive::Only, {Plate}, 10}, {EGive::Off}, {EGive::Off}, {EGive::Leftovers}}, {EGive::Only, {Screw}});
        Put(Big, 1000);
        Big->SetRules(Set);
        UFGInventoryComponent *Inside = Big->GetStorageInventory();
        Check(Inside->IsItemAllowed(Plate) && !Inside->IsItemAllowed(Wire), TEXT("rules, by hand only what it keeps goes in"));
        Big->SetRules(Rule(EKeep::Only, {Screw}));
        Inside->SortInventory();
        Check(Of(Big, Plate) == 1000, FString::Printf(TEXT("rules, sorting keeps what is already in (%d of 1000)"), Of(Big, Plate)));
        Big->SetRules(Set);
        auto *Copy = IFGFactoryClipboardInterface::Execute_CopySettings(Big);
        const bool bPasted = IFGFactoryClipboardInterface::Execute_CanUseFactoryClipboard(Small) && IFGFactoryClipboardInterface::Execute_GetClipboardMappingClass(Small) == IFGFactoryClipboardInterface::Execute_GetClipboardMappingClass(Big) && IFGFactoryClipboardInterface::Execute_PasteSettings(Small, Copy, nullptr);
        const FHyperstorageRules &Got = Small->GetRules();
        Check(bPasted && Got.Keep == Set.Keep && Got.Items == Set.Items && Got.Most == 700 && Got.Outputs.Num() == 1 && Got.Outputs[0] == Set.Outputs[0] && Got.Reject == Set.Reject, TEXT("rules, copied to a smaller size"));
        // As the window copies and pastes.
        const FHyperstorageRules Shown = Got.Preset(EHyperstoragePreset::Overflow, {});
        Small->CopyInstead = &Shown;
        const auto *Draft = Cast<UHyperstorageClipboard>(IFGFactoryClipboardInterface::Execute_CopySettings(Small));
        Small->CopyInstead = nullptr;
        FHyperstorageRules Into;
        Small->PasteInstead = [&Into](const FHyperstorageRules &Pasted) { Into = Pasted; };
        IFGFactoryClipboardInterface::Execute_PasteSettings(Small, Copy, nullptr);
        Small->PasteInstead = nullptr;
        Check(Draft && Draft->Rules == Shown && Into == Big->GetRules() && Small->GetRules().Keep == EKeep::Only, TEXT("rules, the window copies what it shows and pastes into it"));
        const FHyperstorageRules &Four = Big->GetRules();
        const FHyperstorageRules Sorter = Four.Preset(EHyperstoragePreset::Sorter, {Plate, Screw}), One = Four.Preset(EHyperstoragePreset::One, {Plate}), Normal = Four.Preset(EHyperstoragePreset::Normal, {});
        FHyperstorageRules Fresh;
        Fresh.Fit(1, 4);
        Check(Normal == Fresh && Sorter.Keeps(Plate) && Sorter.Keeps(Screw) && !Sorter.Keeps(Wire) && Sorter.Outputs[0].Items == FHyperstorageItems{Plate} && Sorter.Outputs[3].Items.IsEmpty() && One.Keep == EKeep::Only && One.Items.IsEmpty() && Shown.Outputs[0].Give == EGive::Leftovers,
              TEXT("rules, the presets"));
        // The lights follow. The colours are assets, which a server loads too.
        const auto Colour = [&](const TCHAR *Name) { return GetNameSafe(this->Part(Big, Name)->GetMaterial(0)); };
        Check(Colour(TEXT("Output0Light")).EndsWith(TEXT("Chosen")) && Colour(TEXT("Output1Light")).EndsWith(TEXT("Off")) && Colour(TEXT("Output3Light")).EndsWith(TEXT("Leftovers")) && Colour(TEXT("Reject0Light")).EndsWith(TEXT("Chosen")), TEXT("rules, each port's light shows its rule"));
        Big->Destroy();
        Small->Destroy();
    }
    /** Every way a player's stacks go in by hand, stack upon stack: what the container window calls. */
    void ByHand()
    {
        const FVector At = Base + FVector(0, 70000, 0);
        for (UClass *Class : {AHyperstorageSilo::StaticClass(), AHyperstorageStandard::StaticClass()})
        {
            auto *Box = Build<AHyperstorageContainer>(Class, At);
            auto *Bag = Build<AFGBuildableStorage>(Mk1, At + FVector(3000, 0, 0));
            UFGInventoryComponent *Into = Box->GetStorageInventory(), *From = Bag->GetStorageInventory();
            Fill(Bag, 24);
            const auto Told = [&](const TCHAR *Way, int32 Want) { Check(Count(Box) == Want && Count(Bag) == 4800 - Want, FString::Printf(TEXT("%s by hand, %s: %d of %d in, %d left"), *Class->GetName(), Way, Count(Box), Want, Count(Bag))); };
            // A click, or dropped on the window: asks for room first.
            for (int32 Slot = 0; Slot < 5; ++Slot)
            {
                FInventoryStack Stack;
                From->GetStackFromIndex(Slot, Stack);
                const bool bRoom = Into->HasEnoughSpaceForStack(Stack);
                Check(bRoom, FString::Printf(TEXT("%s by hand, room for stack %d"), *Class->GetName(), Slot + 1));
                if (bRoom)
                    From->RemoveFromIndex(Slot, Into->AddStack(Stack, true));
            }
            Told(TEXT("clicked"), 1000);
            FInventoryStack Out;
            Into->GetStackFromIndex(0, Out);
            Check(Out.Item.CachedStackSize < 1000, FString::Printf(TEXT("%s by hand, what leaves does not take the big slot along (%d)"), *Class->GetName(), Out.Item.CachedStackSize));
            // Dropped on a slot.
            for (int32 Slot = 5; Slot < 10; ++Slot)
                UFGInventoryLibrary::MoveInventoryItem(From, Slot, Into, Into->GetSizeLinear() == 1 ? 0 : Slot);
            Told(TEXT("dropped on a slot"), 2000);
            // Store All.
            UFGInventoryLibrary::GrabAllItemsFromInventory(From, Into);
            Told(TEXT("Store All"), 4800);
            Box->Destroy();
            Bag->Destroy();
        }
    }
    /** Two Vaults joined port to port, no belts: how fast the rules are. */
    void Speed()
    {
        const FVector At = Base + FVector(20000, 60000, 0);
        for (const bool bRules : {false, true})
        {
            auto *From = Build<AHyperstorageContainer>(AHyperstorageVault::StaticClass(), At), *To = Build<AHyperstorageContainer>(AHyperstorageVault::StaticClass(), At + FVector(3000, 0, 0));
            Fill(From, 200);
            if (bRules)
                To->SetRules(Rule(EKeep::Asked, {}, 30000, {{EGive::Only, {Wire, Screw}}, {EGive::Only, {Rod}}, {EGive::Only, {Cable, Plate}}, {EGive::Off}}));
            for (int32 Index = 0; Index < 4; ++Index)
                From->GetOutputs()[Index]->SetConnection(To->GetInputs()[Index]);
            UFunction *Collect = To->FindFunction(TEXT("Factory_CollectInput"));
            const double Start = FPlatformTime::Seconds();
            for (int32 Round = 0; Round < 25; ++Round)
                To->ProcessEvent(Collect, nullptr);
            const double Each = (FPlatformTime::Seconds() - Start) / 20000;
            // 240,000 a minute on one belt is 133 items a frame at 30 fps.
            Check(Of(To, Plate) == 20000 && Of(From, Plate) == 20000, FString::Printf(TEXT("speed, %s: %d moved, %.2f ms a frame for four belts at 240,000 a minute"), bRules ? TEXT("with rules") : TEXT("without"), Of(To, Plate), Each * 533 * 1000));
            From->Destroy();
            To->Destroy();
        }
    }

    void Kept(const TArray<AHyperstorageContainer *> &Found)
    {
        int32 Joined = 0, Ports = 0;
        for (const FSize &Size : Sizes)
        {
            Ports += Size.In + Size.Out + 1;
            const auto *Box = Found.FindByPredicate([&](AHyperstorageContainer *Each) {
                return Each->GetClass() == Size.Class && Each->GetFill() == 10 && Count(Each) == Size.Room() / 2 && Each->GetStorageInventory()->GetSizeLinear() == Size.Slots &&
                       Each->GetStorageInventory()->GetSlotSize(0, Plate) == (Size.Slots == 1 ? 1000000 : 200);
            });
            Check(Box != nullptr, Size.Class->GetName() + TEXT(": the save kept the half-full one, its slots and its gauge"));
        }
        Ports += 3;
        const auto *Stopped = Found.FindByPredicate([](AHyperstorageContainer *Each) { return Each->GetWaiting() > 0; });
        Check(Stopped && (*Stopped)->GetWaiting() == 200 && (*Stopped)->GetRules().Keep == EKeep::Only && (*Stopped)->GetRules().Items == FHyperstorageItems{Screw} && (*Stopped)->GetRules().Reject.Give == EGive::Leftovers,
              TEXT("the save kept the rules, and the leftovers on their way out"));
        for (const AHyperstorageContainer *Box : Found)
        {
            TInlineComponentArray<UFGFactoryConnectionComponent *> All(Box);
            for (const UFGFactoryConnectionComponent *Each : All)
                Joined += Each->IsConnected();
        }
        Check(Joined == Ports, FString::Printf(TEXT("the save kept the belts on the ports (%d of %d)"), Joined, Ports));
        Finish();
    }

    static void Run(AHyperstorageSubsystem *On)
    {
        auto *Test = new FHyperstorageSelfTest{On}; // for as long as the server runs
        TArray<AHyperstorageContainer *> Found;
        for (TActorIterator<AHyperstorageContainer> It(Test->World); It; ++It)
            Found.Add(*It);
        UE_LOG(LogHyperstorage, Display, TEXT("SELFTEST start, %d containers"), Found.Num());
        if (Found.Num())
            return Test->Kept(Found);
        Test->Menu();
        Test->Ports();
        Test->Stacking();
        Test->RulesAtOnce();
        Test->ByHand();
        Test->Speed();
        Test->SetCases();
        Test->SetGauges();
        Test->SetBelts();
        Test->Later(3.f, [Test] { Test->ReadGauges(); });
        Test->Later(16.f, [Test] { Test->ReadCases(); });
        Test->Later(27.f, [Test] {
            Test->ReadFreed();
            Test->Finish();
        });
        // The belts fill first, then twelve seconds of counting.
        Test->Later(8.f, [Test] {
            const double Start = Test->World->GetTimeSeconds();
            for (FRun &Each : Test->Runs)
                for (const auto *Side : {&Each.From, &Each.To})
                    for (AFGBuildableStorage *Box : *Side)
                        Each.Before.Add(Test->Count(Box));
            Test->Later(20.f - 8.f, [Test, Start] {
                Test->ReadBelts((Test->World->GetTimeSeconds() - Start) / 60);
            });
        });
    }
};
