// In-game checks, compiled only into scripts/self-test.sh builds (HYPERSTORAGE_SELFTEST=1). On a fresh dedicated server, 10 s after the
// world starts: ports against the game's own containers, stacking with the real hologram, gauges, items through every port on
// Mk.6 belts, rules, and the tanks with fluid through every port on Mk.2 pipes. Ends with "SELFTEST done: N passed, M failed". Save then and load it: the next run checks what the save kept and ends
// the same way. The game must not pause (FG.DSAutoPause False). Never ship it.
#include "Buildables/FGBuildableConveyorBelt.h"
#include "Buildables/FGBuildablePipeline.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "FGBuildableSubsystem.h"
#include "FGCategory.h"
#include "FGCharacterPlayer.h"
#include "FGConstructDisqualifier.h"
#include "FGFactoryColoringTypes.h"
#include "FGFactoryConnectionComponent.h"
#include "FGInventoryComponent.h"
#include "FGInventoryLibrary.h"
#include "FGRecipeManager.h"
#include "FGUseableInterface.h"
#include "Hologram/FGHologram.h"
#include "HyperstorageParts.h"
#include "Materials/MaterialInstanceDynamic.h"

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
        FVector At(int32 Index, int32 Of) const { return Of == 1 ? FVector::ZeroVector : Width < 600 ? FVector(0, 0, Index * 400) : FVector(Index % 2 ? 200 : -200, 0, Index / 2 * 400); }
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
    /** What the Customizer's Reset does to a building that has skins, as another mod can give ours. */
    static void TakeSkinOff(AFGBuildable *From)
    {
        FindFProperty<FClassProperty>(AFGBuildable::StaticClass(), TEXT("mFactorySkinClass"))->SetObjectPropertyValue_InContainer(From, UFGFactorySkinActorData::StaticClass());
        struct
        {
            UClass *Skin = nullptr;
        } None;
        From->ProcessEvent(From->FindFunctionChecked(TEXT("ApplySkinData")), &None);
    }
    /** Buildings snap to whole metres, so a port must be a whole number of them to the side or no belt meets it straight. */
    static bool OnGrid(const FVector &Side) { return Side.GridSnap(100.).Equals(Side, .1); }
    void Later(float Seconds, TFunction<void()> Then)
    {
        FTimerHandle Timer;
        Mod->GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Mod, MoveTemp(Then)), Seconds, false);
    }
    void Finish() { UE_LOG(LogHyperstorage, Display, TEXT("SELFTEST done: %d passed, %d failed"), Passes, Failures); }

    template <typename T> T *Build(UClass *Class, const FVector &At, TFunctionRef<void(T *)> Before = [](T *) {}) { return BuildAt<T>(Class, FTransform(At), Before); }
    template <typename T> T *BuildAt(UClass *Class, const FTransform &Where, TFunctionRef<void(T *)> Before = [](T *) {})
    {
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
                Check(OnGrid(FVector(Off.X, 0, 0)), FString::Printf(TEXT("%s of %s is on the grid"), *Port, *Size.Class->GetName()));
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
            for (const TCHAR *Mouth : {TEXT("Input0"), TEXT("Output0"), TEXT("Reject0")})
            {
                const UStaticMeshComponent *Fade = Part(Each, *(FString(Mouth) + TEXT("Fade")));
                const auto *Belt = Port(Each, Mouth);
                const FVector Off = Fade && Belt ? Belt->GetComponentTransform().InverseTransformPositionNoScale(Fade->GetComponentLocation()) : FVector::ZeroVector;
                Check(Fade && Fade->GetStaticMesh() && Fade->GetMaterial(0) && Fade->GetCollisionEnabled() == ECollisionEnabled::NoCollision && Off.Equals(FVector(30, 0, 82), 1)
                          && FVector::DotProduct(Fade->GetRightVector(), Belt->GetForwardVector()) > .99,
                      FString::Printf(TEXT("%s: the black fade of %s, 30 cm out and facing out (%s)"), *Name, Mouth, *Off.ToCompactString()));
            }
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
        for (int32 Lane = 0; By && Lane < Tanks.Num(); ++Lane)
            if (auto *Under = Build<AHyperstorageTank>(Tanks[Lane].Class, At + FVector(5000 * Lane, 10000, 0)))
            {
                // On its own kind only, and only those that stack: the rest have no height to ask for.
                const double Up = Under->GetStackHeight();
                Check((Up > 0) == (Lane < 4) && (Up <= 0 || Up >= Tanks[Lane].Height), FString::Printf(TEXT("%s stacks at %.0f"), *Tanks[Lane].Class->GetName(), Up));
                Stack(By, Tanks[Lane].Recipe, Under, Up > 0 ? Up : Tanks[Lane].Height, Up > 0);
                Stack(By, Tanks[Lane ? 0 : 1].Recipe, Under, Up > 0 ? Up : Tanks[Lane].Height, false);
                Under->Destroy();
            }
        Check(By != nullptr, TEXT("a player to build with"));
        if (By)
            By->Destroy();
    }
    static UStaticMeshComponent *PartOf(const AActor *Of, const FString &Model)
    {
        TInlineComponentArray<UStaticMeshComponent *> All(Of);
        for (UStaticMeshComponent *Each : All)
            if (Each->GetStaticMesh() && Each->GetStaticMesh()->GetName() == Model)
                return Each;
        return nullptr;
    }
    /** The material of the painted slot, and another put there, as a skin does. */
    static UMaterialInterface *Look(const UStaticMeshComponent *Part) { return Part ? Part->GetMaterial(Part->GetMaterialIndex(TEXT("factory"))) : nullptr; }
    static UStaticMeshComponent *BodyOf(const AActor *Of) { return FindObjectFast<UStaticMeshComponent>(const_cast<AActor *>(Of), TEXT("Body")); }
    /** Runs Then after checking that the frame Model of Of follows its building's finish, on and off, and is left alone between. */
    void FollowsFinish(AActor *Of, const FString &Model, TFunction<void()> Then)
    {
        UStaticMeshComponent *Body = BodyOf(Of);
        UMaterialInterface *Plain = Look(Body), *Finish = HyperstorageParts::Colour(TEXT("Any"));
        const UStaticMeshComponent *Before = PartOf(Of, Model);
        Check(Plain && Finish && Look(Before) == Plain, Model + TEXT(" has its building's look"));
        Later(1.2f, [=, this] {
            Check(PartOf(Of, Model) == Before, Model + TEXT(" is not made again while nothing changes"));
            Body->SetMaterial(Body->GetMaterialIndex(TEXT("factory")), Finish);
            Later(1.2f, [=, this] {
                const UStaticMeshComponent *Dressed = PartOf(Of, Model);
                Check(Look(Dressed) == Finish && Dressed->IsRegistered(), Model + TEXT(" takes its building's finish"));
                Body->SetMaterial(Body->GetMaterialIndex(TEXT("factory")), Plain);
                Later(1.2f, [=, this] {
                    Check(Look(PartOf(Of, Model)) == Plain, Model + TEXT(" loses the finish with its building"));
                    Then();
                });
            });
        });
    }
    /** A tank wears its frame under another of its kind, and only then. */
    void Frames()
    {
        for (int32 Lane = 0; Lane < 4; ++Lane)
        {
            const FTankKind &Kind = Tanks[Lane];
            const FString Model = Kind.Class->GetName().Replace(TEXT("HyperstorageTank"), TEXT("SM_HyperstorageTank")) + TEXT("Frame");
            const FVector At = Base + FVector(5000 * Lane, 20000, 60000), Up(0, 0, GetDefault<AHyperstorageTank>(Kind.Class)->GetStackHeight());
            auto *Low = Build<AHyperstorageTank>(Kind.Class, At), *High = Build<AHyperstorageTank>(Kind.Class, At + Up);
            if (!Low || !High)
                return Check(false, Model + TEXT(": two tanks"));
            Later(2, [=, this] {
                FHitResult Hit;
                const FVector From = At + Up + FVector(Kind.Width, 0, -30);
                const bool bHit = Low->ActorLineTraceSingle(Hit, From, From - FVector(Kind.Width, 0, 0), ECC_Visibility, FCollisionQueryParams());
                const UStaticMeshComponent *Part = PartOf(Low, Model);
                Check(Part && Part->GetMaterial(0) && bHit && FMath::Abs(Hit.ImpactPoint.X - At.X - Kind.Width / 2) < 10, FString::Printf(TEXT("%s is there under another, and solid (%d, %.0f out)"), *Model, Part != nullptr, Hit.ImpactPoint.X - At.X));
                Check(!PartOf(High, Model), Model + TEXT(" is not on the one on top"));
                FollowsFinish(Low, Model, [=, this] {
                    High->Destroy();
                    Later(2, [=, this] {
                        Check(!PartOf(Low, Model), Model + TEXT(" goes with what stood on it"));
                        Low->Destroy();
                    });
                });
            });
        }
    }
    /** A Silo wears its ring under a container, ours or the game's, and only then. */
    void Rings()
    {
        const FVector At = Base + FVector(0, 20000, 30000), Up(0, 0, 1600);
        const auto Silo = [this](const FVector &Where) { return Build<AFGBuildableStorage>(AHyperstorageSilo::StaticClass(), Where); };
        const auto Ring = [](const AActor *Of) { return PartOf(Of, TEXT("SM_HyperstorageSiloRing")); };
        AFGBuildableStorage *Low = Silo(At), *High = Silo(At + Up), *Under = Silo(At + FVector(3000, 0, 0)), *Game = Build<AFGBuildableStorage>(Mk2, At + FVector(3000, 0, 0) + Up);
        if (!Low || !High || !Under || !Game)
            return;
        Later(2, [=, this] {
            FHitResult Hit;
            const bool bHit = Low->ActorLineTraceSingle(Hit, At + FVector(1000, 200, 1560), At + FVector(0, 200, 1560), ECC_Visibility, FCollisionQueryParams());
            Check(Ring(Low) && Ring(Low)->GetMaterial(0) && bHit && FMath::Abs(Hit.ImpactPoint.X - At.X - 474) < 3, TEXT("a Silo under another wears its ring, and it is solid"));
            Check(!Ring(High), TEXT("a Silo with nothing on it has no ring"));
            Check(Ring(Under) != nullptr, TEXT("a Silo under the game's container wears its ring"));
            FollowsFinish(Low, TEXT("SM_HyperstorageSiloRing"), [=, this] {
                High->Destroy(), Game->Destroy();
                Later(2, [=, this] {
                    Check(!Ring(Low) && !Ring(Under), TEXT("the ring goes with what stood on it"));
                    Low->Destroy(), Under->Destroy();
                });
            });
        });
    }
    /** The Hyper tab setting: every container and tank moves there, and back to the game's, in our two sections. */
    void Tab()
    {
        Check(HyperstorageSetup::TabSetting(World->GetGameInstance()) != nullptr, TEXT("the Hyper tab is in the mod's settings"));
        const auto SectionsOf = [](TSubclassOf<UFGItemDescriptor> Of) {
            TArray<TSubclassOf<UFGCategory>> Out;
            UFGItemDescriptor::GetSubCategories(Of, Out);
            return Out;
        };
        const TArray<TSubclassOf<UFGRecipe>> Recipes = GetDefault<UHyperstorageUnlock>()->GetRecipesToUnlock();
        for (const bool bInTab : {true, false})
        {
            HyperstorageSetup::PlaceAll(bInTab);
            int32 Right = 0;
            for (const TSubclassOf<UFGRecipe> &Recipe : Recipes)
            {
                const TSubclassOf<UFGItemDescriptor> Ours = UFGRecipe::GetProducts(Recipe)[0].ItemClass;
                const TSubclassOf<UFGItemDescriptor> Game = const_cast<UClass *>(CastChecked<UHyperstorageDescriptor>(Ours.GetDefaultObject())->GetBeside());
                const TArray<TSubclassOf<UFGCategory>> Sections = SectionsOf(Ours);
                const bool bTank = UFGBuildingDescriptor::GetBuildableClass(TSubclassOf<UFGBuildingDescriptor>(Ours.Get()))->IsChildOf<AHyperstorageTank>();
                UClass *Own = bTank ? UHyperstorageTankSubCategory::StaticClass() : UHyperstorageSubCategory::StaticClass();
                if (!Game || Sections.Num() != 1 || Sections[0] != Own)
                    continue;
                const float Priority = UFGCategory::GetMenuPriority(Own), After = Priority - UFGCategory::GetMenuPriority(SectionsOf(Game)[0]);
                Right += bInTab ? UFGItemDescriptor::GetCategory(Ours) == HyperstorageSetup::HyperTab() && Priority == (bTank ? 11.f : 10.f)
                                : UFGItemDescriptor::GetCategory(Ours) == UFGItemDescriptor::GetCategory(Game) && After > 0.f && After < .1f;
            }
            Check(Recipes.Num() == 16 && Right == Recipes.Num(), FString::Printf(TEXT("%d of %d are %s"), Right, Recipes.Num(), bInTab ? TEXT("in the Hyper tab") : TEXT("after the game's own")));
        }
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
            New.To.Add(Build<AFGBuildableStorage>(Mk1, At + (Outputs == 4 ? FVector(Index % 2 ? 200 : -200, 0, Index / 2 * 400) : FVector::ZeroVector) + FVector(0, 2000, 0)));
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
        const auto Shows = [&] { return Colour(TEXT("Output0Light")).EndsWith(TEXT("Chosen")) && Colour(TEXT("Output1Light")).EndsWith(TEXT("Off")) && Colour(TEXT("Output3Light")).EndsWith(TEXT("Leftovers")) && Colour(TEXT("Reject0Light")).EndsWith(TEXT("Chosen")); };
        Check(Shows(), TEXT("rules, each port's light shows its rule"));
        TakeSkinOff(Big);
        Check(Shows(), TEXT("rules, and still does once a skin is taken off"));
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
    /** Every way a Silo's one big stack comes out by hand. Whatever fits moves, the rest stays: nothing may go missing. */
    void OutByHand()
    {
        const FVector At = Base + FVector(0, 74000, 0);
        using FBag = UFGInventoryComponent;
        const TPair<const TCHAR *, TFunction<void(FBag *, FBag *)>> Ways[] = {
            {TEXT("dragged to an empty slot"), [](FBag *From, FBag *To) { UFGInventoryLibrary::MoveInventoryItem(From, 0, To, 3); }},
            {TEXT("dragged onto the same item"), [this](FBag *From, FBag *To) { To->AddStackToIndex(3, FInventoryStack(50, Plate)); UFGInventoryLibrary::MoveInventoryItem(From, 0, To, 3); }},
            {TEXT("dragged onto a full stack"), [this](FBag *From, FBag *To) { To->AddStackToIndex(3, FInventoryStack(200, Plate)); UFGInventoryLibrary::MoveInventoryItem(From, 0, To, 3); }},
            {TEXT("dragged onto another item"), [this](FBag *From, FBag *To) { To->AddStackToIndex(3, FInventoryStack(50, Wire)); UFGInventoryLibrary::MoveInventoryItem(From, 0, To, 3); }},
            {TEXT("all of it"), [](FBag *From, FBag *To) { UFGInventoryLibrary::GrabAllItemsFromInventory(From, To); }},
            {TEXT("all of the item"), [this](FBag *From, FBag *To) { UFGInventoryLibrary::GrabAllItemsFromInventory(From, To, Plate); }},
            {TEXT("clicked"), [](FBag *From, FBag *To) { FInventoryStack Stack; From->GetStackFromIndex(0, Stack); From->RemoveFromIndex(0, To->AddStack(Stack, true), To); }},
            {TEXT("split"), [this](FBag *From, FBag *) { if (From->CanSplitStackAtIdx(0)) From->SplitStackAtIdx(0, From->GetNumItems(Plate) / 2); }},
            {TEXT("sorted"), [](FBag *From, FBag *) { From->SortInventory(); }}};
        // Without the guard first: only written down, to see what the game does by itself.
        for (const bool bGuard : {false, true})
        for (const int32 Items : {1000000, 1000, 200})
            for (const auto &Way : Ways)
            {
                AHyperstorageContainer::bGuardBigSlots = bGuard;
                auto *Box = Build<AHyperstorageContainer>(AHyperstorageSilo::StaticClass(), At);
                auto *Bag = Build<AFGBuildableStorage>(Mk1, At + FVector(3000, 0, 0));
                FBag *From = Box->GetStorageInventory(), *To = Bag->GetStorageInventory();
                // The first stack by hand, as a player's remembers its size.
                Fill(Bag, 1);
                UFGInventoryLibrary::MoveInventoryItem(To, 0, From, 0);
                From->AddStack(FInventoryStack(Items - Count(Box), Plate), true);
                const int32 Before = Count(Box);
                To->Empty();
                Way.Value(From, To);
                const int32 Had = Way.Key == Ways[1].Key ? 50 : Way.Key == Ways[2].Key ? 200 : 0, Wires = From->GetNumItems(Wire) + To->GetNumItems(Wire);
                const bool bAll = Before == Items && Count(Box) + Count(Bag) == Items + Had && Wires == (Way.Key == Ways[3].Key ? 50 : 0);
                const FString What = FString::Printf(TEXT("Silo of %d, %s: %d left, %d taken"), Before, Way.Key, Count(Box), Count(Bag) - Had);
                if (bGuard)
                    Check(bAll && (Way.Key != Ways[0].Key || Count(Bag) == FMath::Min(Items, 200)), What);
                else
                    UE_LOG(LogHyperstorage, Display, TEXT("SELFTEST unguarded %s: %s"), bAll ? TEXT("kept all") : TEXT("LOST SOME"), *What);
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

    // --- Tanks --------------------------------------------------------------------------------------------------------
    using EFlow = EHyperstorageFlow;
    using FPorts = TArray<UHyperstoragePipePort *>;
    UClass *Water = Load<UFGItemDescriptor>(TEXT("Resource/RawResources/Water/Desc_Water")), *Oil = Load<UFGItemDescriptor>(TEXT("Resource/RawResources/CrudeOil/Desc_LiquidOil"));
    UClass *Gas = Load<UFGItemDescriptor>(TEXT("Resource/RawResources/NitrogenGas/Desc_NitrogenGas")), *Fuel = Load<UFGItemDescriptor>(TEXT("Resource/Parts/Fuel/Desc_LiquidFuel"));
    UClass *Slow = Load<AFGBuildable>(TEXT("Buildable/Factory/Pipeline/Build_Pipeline")), *Fast = Load<AFGBuildable>(TEXT("Buildable/Factory/PipelineMk2/Build_PipelineMK2"));
    struct FTankKind
    {
        UClass *Class, *Recipe;
        double Width, Length, Height, Holds;
        int32 In, Out, Rooms;
        UClass *Fluid;
        double Lift; // m, at least, at full speed
    };
#define HYPERSTORAGE_TANK(Name) AHyperstorageTank##Name::StaticClass(), UHyperstorageTank##Name##Recipe::StaticClass()
    const TArray<FTankKind> Tanks = {{HYPERSTORAGE_TANK(Small), 500, 500, 660, 400, 1, 1, 1, Water, 5},      {HYPERSTORAGE_TANK(Large), 1000, 1000, 1264, 5000, 2, 2, 1, Fuel, 5},
                                     {HYPERSTORAGE_TANK(Silo), 1600, 1600, 2444, 50000, 2, 3, 1, Gas, 0},    {HYPERSTORAGE_TANK(Multi), 1200, 1200, 1224, 1250, 4, 4, 4, Water, 0},
                                     {HYPERSTORAGE_TANK(Oil), 1600, 1600, 1022, 25000, 2, 3, 1, Oil, 5},     {HYPERSTORAGE_TANK(Fuel), 950, 1600, 1038, 12000, 2, 2, 1, Fuel, 0},
                                     {HYPERSTORAGE_TANK(Water), 1200, 1200, 2444, 10000, 1, 3, 1, Water, 30}, {HYPERSTORAGE_TANK(Gas), 1200, 1200, 1402, 10000, 1, 3, 1, Gas, 0}};
#undef HYPERSTORAGE_TANK

    /** One port's pipe, and a Large Tank at its far end: full for an input, empty for an output. */
    struct FLine
    {
        UClass *Pipe = nullptr; // null for no line
        double Want = 0;        // m³ a minute
        double Up = 0;          // m, the far end above the port
        UClass *Fluid = nullptr; // or the tank's
    };
    struct FTankCase
    {
        FString Name;
        UClass *Class = nullptr;
        TArray<UClass *> Fluids; // each room's
        double Share = 0;        // full, at the start
        FHyperstorageTankRules Rules;
        TArray<FLine> In, Out;
        double Low = 0, High = 1; // where it stays
        EHyperstorageTankTrouble Trouble = EHyperstorageTankTrouble::None;
    };
    TArray<FTankCase> TankCases;
    TArray<AHyperstorageTank *> TankOf;
    const FVector TankBase = Base + FVector(0, 100000, 0);
    void NameTankCases()
    {
        const FHyperstorageFlow Always, Off = {EFlow::Off};
        const FLine None, Full = {Fast, 600}, Half = {Slow, 300}, FullOfNothing = {Fast, 0}, WrongOil = {Fast, 0, 0, Oil}, WrongWater = {Fast, 0, 0, Water};
        for (const FTankKind &Kind : Tanks)
        {
            FTankCase &New = TankCases.AddDefaulted_GetRef();
            New.Name = Kind.Class->GetName() + TEXT(", every port");
            New.Class = Kind.Class, New.Share = .5;
            New.Fluids = Kind.Rooms == 4 ? TArray<UClass *>{Water, Oil, Gas, Fuel} : TArray<UClass *>{Kind.Fluid};
            New.In.Init(Full, Kind.In), New.Out.Init({Fast, 600, Kind.Lift}, Kind.Out);
        }
        UClass *Large = AHyperstorageTankLarge::StaticClass(), *Small = AHyperstorageTankSmall::StaticClass();
        TankCases.Add({TEXT("a Mk.1 pipe"), Small, {Water}, .5, {}, {Half}, {Half}});
        TankCases.Add({TEXT("overflow above 95%"), Large, {Water}, .949, {{}, {Always, {EFlow::Above, 95}}}, {Full, None}, {Half, {Fast, 300}}, .94, .96});
        TankCases.Add({TEXT("reserve of 50%"), Large, {Water}, .505, {{}, {Always, {EFlow::Above, 50}}}, {None, None}, {Half, FullOfNothing}, .2, .5});
        TankCases.Add({TEXT("byproduct first, fresh up to 30%"), Large, {Water}, .3, {{Always, {EFlow::Below, 30}}, {}}, {Half, {Fast, 300}}, {Full, None}, .28, .31});
        TankCases.Add({TEXT("byproduct is enough"), Large, {Water}, .4, {{Always, {EFlow::Below, 30}}, {}}, {Half, FullOfNothing}, {Half, None}, .35, .45});
        TankCases.Add({TEXT("a batch that ends"), Small, {Water}, .61, {{}, {{EFlow::Batch, 60, 50}}}, {None}, {FullOfNothing}, .499, .501});
        TankCases.Add({TEXT("a batch that has yet to start"), Small, {Water}, .59, {{}, {{EFlow::Batch, 60, 50}}}, {None}, {FullOfNothing}, .589, .591});
        TankCases.Add({TEXT("ports off"), Small, {Water}, .5, {{Off}, {Off}}, {FullOfNothing}, {FullOfNothing}, .499, .501});
        TankCases.Add({TEXT("another fluid on top"), Small, {Water}, .5, {}, {WrongOil}, {None}, .499, .501, EHyperstorageTankTrouble::FluidIn});
        TankCases.Add({TEXT("empty, but kept to water"), Small, {nullptr}, 0, {{}, {}, {Water}}, {WrongOil}, {None}, 0, 0, EHyperstorageTankTrouble::FluidIn});
        TankCases.Add({TEXT("water into the Oil Silo"), AHyperstorageTankOil::StaticClass(), {nullptr}, 0, {}, {WrongWater, None}, {None, None, None}, 0, 0, EHyperstorageTankTrouble::FluidIn});
        TankCases.Add({TEXT("full, nothing leaves"), Small, {Water}, .99, {}, {FullOfNothing}, {None}, .999, 1});
    }
    FVector TankPlace(int32 Index) const { return TankBase + FVector(Index % 10 * 9000, Index / 10 * 12000, 0); }
    void Pipe(UHyperstoragePipePort *Port, const FLine &Line, UClass *Fluid)
    {
        if (!Line.Pipe || !Port)
            return;
        const FVector From = Port->GetComponentLocation(), Way = Port->GetForwardVector(), To = From + Way * 2000 + FVector(0, 0, Line.Up * 100);
        // The Large Tank's first input is on its side at 270 degrees and its first output on the one at 90, both 495 cm out.
        const FTransform Far(FRotator(0, Port->GetComponentRotation().Yaw + 180 - (Port->bIn ? 90 : 270), 0), To + Way * 495 - FVector(0, 0, 175));
        auto *End = BuildAt<AHyperstorageTank>(AHyperstorageTankLarge::StaticClass(), Far);
        if (!End)
            return;
        if (Port->bIn)
            End->SetStored(0, Fluid, End->GetCapacity());
        UHyperstoragePipePort *Other = Port->bIn ? End->GetOuts()[0] : End->GetIns()[0];
        if (!Other->GetComponentLocation().Equals(To, 1))
            Check(false, TEXT("tanks, the far tank's port is not at the pipe's end"));
        // Climbs in pieces of 10 m, as a player's would.
        const int32 Pieces = FMath::Max(2, FMath::CeilToInt32(Line.Up / 10));
        UFGPipeConnectionComponent *Before = Port;
        for (int32 Piece = 0; Piece < Pieces; ++Piece)
        {
            const FVector Start = FMath::Lerp(From, To, double(Piece) / Pieces), Along = FMath::Lerp(From, To, double(Piece + 1) / Pieces) - Start;
            auto *New = Build<AFGBuildablePipeline>(Line.Pipe, Start, [&](AFGBuildablePipeline *Each) {
                *Each->GetMutableSplinePointData() = {FSplinePointData(FVector::ZeroVector, Along), FSplinePointData(Along, Along)};
                Each->GetConnection0()->SetConnection(Before);
                if (Piece == Pieces - 1)
                    Each->GetConnection1()->SetConnection(Other);
            });
            Before = New ? New->GetPipeConnection1() : nullptr;
        }
    }
    void SetTankCases()
    {
        for (int32 Index = 0; Index < TankCases.Num(); ++Index)
        {
            const FTankCase &Case = TankCases[Index];
            auto *Tank = Build<AHyperstorageTank>(Case.Class, TankPlace(Index));
            TankOf.Add(Tank);
            if (!Tank)
                continue;
            Tank->SetRules(Case.Rules);
            for (int32 Room = 0; Room < Case.Fluids.Num(); ++Room)
                Tank->SetStored(Room, Case.Fluids[Room], Case.Share * Tank->GetCapacity());
            for (int32 Port = 0; Port < Case.In.Num(); ++Port)
                Pipe(Tank->GetIns()[Port], Case.In[Port], Case.In[Port].Fluid ? Case.In[Port].Fluid : Case.Fluids[Tank->GetIns()[Port]->Room]);
            for (int32 Port = 0; Port < Case.Out.Num(); ++Port)
                Pipe(Tank->GetOuts()[Port], Case.Out[Port], nullptr);
        }
    }
    /** The port at the other end of a port's pipes. */
    static UHyperstoragePipePort *FarEnd(UFGPipeConnectionComponentBase *At)
    {
        for (int32 Most = 0; At && Most < 20; ++Most)
        {
            UFGPipeConnectionComponentBase *Next = At->GetConnection();
            auto *Its = Next ? Cast<AFGBuildablePipeline>(Next->GetOwner()) : nullptr;
            if (!Its)
                return Cast<UHyperstoragePipePort>(Next);
            At = Next == Its->GetPipeConnection0() ? Its->GetPipeConnection1() : Its->GetPipeConnection0();
        }
        return nullptr;
    }
    /** What went through each port and the one at its far end in 40 seconds, once the pipes are full. */
    void ReadTankCases(const TCHAR *When, TFunction<void()> Then)
    {
        const double Start = World->GetTimeSeconds();
        for (TActorIterator<AHyperstorageTank> It(World); It; ++It)
            for (const FPorts *Side : {&It->GetIns(), &It->GetOuts()})
                for (UHyperstoragePipePort *Port : *Side)
                    Port->Moved = 0;
        Later(40, [this, Start, When, Then = MoveTemp(Then)] {
            const double Minutes = (World->GetTimeSeconds() - Start) / 60;
            for (int32 Index = 0; Index < TankCases.Num(); ++Index)
            {
                const FTankCase &Case = TankCases[Index];
                AHyperstorageTank *Tank = TankOf[Index];
                if (!Tank)
                {
                    Check(false, FString::Printf(TEXT("%s, %s: no tank"), When, *Case.Name));
                    continue;
                }
                const auto Side = [&](const TArray<FLine> &Lines, const FPorts &Ports) {
                    for (int32 Port = 0; Port < Lines.Num(); ++Port)
                    {
                        if (!Lines[Port].Pipe)
                            continue;
                        const UHyperstoragePipePort *Near = Ports[Port], *Far = FarEnd(Ports[Port]);
                        const double Rate = Near->Moved / Minutes, Beyond = Far ? Far->Moved / Minutes : -1, Want = Lines[Port].Want, Slack = FMath::Max(3., Want * .03);
                        Check(FMath::Abs(Rate - Want) <= Slack && FMath::Abs(Beyond - Want) <= Slack, FString::Printf(TEXT("%s, %s: %s %.0f a minute, %.0f at the far end, of %.0f"), When, *Case.Name, *Near->GetName(), Rate, Beyond, Want));
                    }
                };
                Side(Case.In, Tank->GetIns());
                Side(Case.Out, Tank->GetOuts());
                const double Share = Tank->GetStored(0) / Tank->GetCapacity();
                Check(Share >= Case.Low - 1e-6 && Share <= Case.High + 1e-6 && Tank->GetTrouble() == Case.Trouble && (!Case.Fluids[0] || Tank->GetFluid(0) == Case.Fluids[0]) && FMath::Abs(Tank->GetLevel(0) / 200. - Share) < .02,
                      FString::Printf(TEXT("%s, %s: %.1f%% full of %s, trouble %d"), When, *Case.Name, Share * 100, *GetNameSafe(Tank->GetFluid(0)), int32(Tank->GetTrouble())));
            }
            Then();
        });
    }

    /** Places, models and collision, and the menu. */
    void TankPlaces()
    {
        const FVector At = TankBase + FVector(0, -15000, 0);
        for (int32 Lane = 0; Lane < Tanks.Num(); ++Lane)
        {
            const FTankKind &Kind = Tanks[Lane];
            const FString Name = Kind.Class->GetName();
            const TArray<FItemAmount> Product = UFGRecipe::GetProducts(Kind.Recipe);
            UClass *Entry = Product.Num() ? *Product[0].ItemClass : nullptr;
            Check(Entry && AFGRecipeManager::Get(World)->IsRecipeAvailable(Kind.Recipe) && UFGItemDescriptor::GetCategory(Entry) && Kind.Recipe->GetDefaultObject<UFGRecipe>()->GetIngredients().Num() == 3 && UFGItemDescriptor::GetSmallIcon(Entry) &&
                      UFGBuildingDescriptor::GetBuildableClass(Entry) == Kind.Class,
                  Name + TEXT(" is unlocked and has its place, icon and cost"));
            auto *Tank = Build<AHyperstorageTank>(Kind.Class, At + FVector(5000 * Lane, 0, 0));
            if (!Tank)
                continue;
            Check(Tank->GetIns().Num() == Kind.In && Tank->GetOuts().Num() == Kind.Out && Tank->GetRooms() == Kind.Rooms && Tank->GetCapacity() == Kind.Holds && Tank->GetRules().Ins.Num() == Kind.In && Tank->GetRules().Outs.Num() == Kind.Out && Tank->GetRules().Only.Num() == Kind.Rooms &&
                      Tank->Takes(0, Kind.Fluid) && Tank->Takes(0, Oil) == (Tank->GetKinds().IsEmpty() || Kind.Fluid == Oil),
                  Name + TEXT(": its ports, rooms, size and fluids"));
            const UStaticMeshComponent *Body = Part(Tank, TEXT("Body")), *Gauge = Part(Tank, TEXT("Gauge0"));
            const FBox Box = Body ? Body->Bounds.GetBox().ShiftBy(-Tank->GetActorLocation()) : FBox(ForceInit);
            Check(Body && Body->GetStaticMesh() && Gauge && Gauge->GetStaticMesh() && Box.Min.Z > -1 && FMath::Abs(Box.Max.Z - Kind.Height) < 5 && FMath::Abs(Box.GetSize().X - Kind.Width) < 60 && FMath::Abs(Box.GetSize().Y - Kind.Length) < 20, FString::Printf(TEXT("%s: body %s"), *Name, *Box.ToString()));
            FPorts All = Tank->GetIns();
            All.Append(Tank->GetOuts());
            for (const UHyperstoragePipePort *Port : All)
            {
                const FVector Place = Port->GetComponentLocation() - Tank->GetActorLocation(), Way = Port->GetForwardVector();
                Check(OnGrid((Place - Way * FVector::DotProduct(Place, Way)) * FVector(1, 1, 0)), FString::Printf(TEXT("%s: %s is on the grid"), *Name, *Port->GetName()));
                const double Out = FVector::DotProduct(Place, Way), Edge = FMath::Abs(Way.X) > .5 ? Kind.Width / 2 : Kind.Length / 2;
                const UStaticMeshComponent *Light = Part(Tank, *(Port->GetName() + TEXT("Light")));
                const FVector Off = Light ? Light->Bounds.Origin - Port->GetComponentLocation() : FVector::ZeroVector;
                FHitResult Hit;
                // The housing's front, straight on: a pipe's end is there, and nothing in its way.
                const bool bHit = Tank->ActorLineTraceSingle(Hit, Port->GetComponentLocation() + Way * 500, Port->GetComponentLocation() - Way * 200, ECC_Visibility, FCollisionQueryParams());
                Check(FMath::Abs(Place.Z - 175) < .5 && FMath::Abs(Out - (Edge - 5)) < 1 && Light && Light->GetStaticMesh() && FVector::DotProduct(Off, Way) < -15 && Off.Size() < 60 && bHit && FVector::DotProduct(Hit.ImpactPoint - Port->GetComponentLocation(), Way) < 1 &&
                          FVector::DotProduct(Hit.ImpactPoint - Port->GetComponentLocation(), Way) > -80,
                      FString::Printf(TEXT("%s: %s at %s, its housing %.0f from the end"), *Name, *Port->GetName(), *Place.ToCompactString(), bHit ? FVector::DotProduct(Hit.ImpactPoint - Port->GetComponentLocation(), Way) : 999.));
            }
            // The gauges.
            for (const double Share : {0., .0001, .5, 1.})
            {
                Tank->SetStored(0, Kind.Fluid, Share * Kind.Holds);
                Tank->GetWorldTimerManager().ClearAllTimersForObject(Tank);
                Tank->Measure();
                Check(Tank->GetLevel(0) == (Share == .0001 ? 1 : int32(Share * 200)) && Gauge->GetVisibleFlag() == (Share > 0) && (Share == 0 || FMath::IsNearlyEqual(Gauge->GetRelativeScale3D().Z, FMath::Max(Share, .005), .001)), FString::Printf(TEXT("%s, %.2f%% full: gauge %d of 200"), *Name, Share * 100, Tank->GetLevel(0)));
            }
            Tank->Destroy();
        }
    }
    void TankRules()
    {
        const FVector At = TankBase + FVector(0, -30000, 0);
        auto *Silo = Build<AHyperstorageTank>(AHyperstorageTankSilo::StaticClass(), At), *Small = Build<AHyperstorageTank>(AHyperstorageTankSmall::StaticClass(), At + FVector(5000, 0, 0)), *Of = Build<AHyperstorageTank>(AHyperstorageTankOil::StaticClass(), At + FVector(10000, 0, 0));
        FHyperstorageTankRules Bad;
        Bad.Ins = {{EFlow::Batch, 500, 900}, {EFlow(99)}, {}, {}};
        Bad.Outs = {{EFlow::Below}, {EFlow::Batch, 40, 90}};
        Bad.Only = {Plate, Water};
        Silo->SetRules(Bad);
        FHyperstorageTankRules Good;
        Good.Ins = {{EFlow::Off, 100, 99}, {EFlow::Off}}, Good.Outs = {{EFlow::Off}, {EFlow::Batch, 40, 39}, {}}, Good.Only = {nullptr};
        Check(Silo->GetRules() == Good, TEXT("tank rules, nonsense is put right"));
        Good.Outs[0] = {EFlow::Above, 70}, Good.Only = {Water};
        Silo->SetRules(Good);
        auto *Copy = IFGFactoryClipboardInterface::Execute_CopySettings(Silo);
        IFGFactoryClipboardInterface::Execute_PasteSettings(Small, Copy, nullptr);
        IFGFactoryClipboardInterface::Execute_PasteSettings(Of, Copy, nullptr);
        Check(Small->GetRules().Ins == TArray<FHyperstorageFlow>{Good.Ins[0]} && Small->GetRules().Outs == TArray<FHyperstorageFlow>{Good.Outs[0]} && Small->GetRules().Only[0] == Water && Of->GetRules().Outs == Good.Outs && !Of->GetRules().Only[0], TEXT("tank rules, copied to other tanks"));
        FHyperstorageTankRules Fresh;
        Fresh.Fit(2, 3, 1);
        Fresh.Only = {Water};
        const auto Whens = [&](EHyperstorageTankPreset Which) {
            FString Text;
            for (const auto &Side : {Good.Preset(Which).Ins, Good.Preset(Which).Outs})
                for (const FHyperstorageFlow &Each : Side)
                    Text += FString::Printf(TEXT("%d "), int32(Each.When));
            return Text;
        };
        using EPreset = EHyperstorageTankPreset;
        Check(Good.Preset(EPreset::Normal) == Fresh && Whens(EPreset::Overflow) == TEXT("0 0 0 0 1 ") && Whens(EPreset::Reserve) == TEXT("0 0 0 1 1 ") && Whens(EPreset::Byproduct) == TEXT("0 2 0 0 0 ") && Whens(EPreset::Batches) == TEXT("0 0 3 3 3 "), TEXT("tank rules, the presets"));
        const auto Colour = [&](const TCHAR *Name) { return GetNameSafe(this->Part(Silo, Name)->GetMaterial(0)); };
        const auto Shows = [&] { return Colour(TEXT("PipeIn0Light")).EndsWith(TEXT("Off")) && Colour(TEXT("PipeOut0Light")).EndsWith(TEXT("Leftovers")) && Colour(TEXT("PipeOut1Light")).EndsWith(TEXT("Chosen")) && Colour(TEXT("PipeOut2Light")).EndsWith(TEXT("Any")); };
        Check(Shows(), TEXT("tank rules, each port's light shows its rule"));
        Silo->SetStored(0, Water, 1000);
        Silo->ShowLevels();
        const auto Tinted = [&](const TCHAR *Name) { return Cast<UMaterialInstanceDynamic>(this->Part(Silo, Name)->GetMaterial(0)); };
        UMaterialInstanceDynamic *Before = Tinted(TEXT("Gauge0"));
        const FLinearColor Was = Before ? Before->K2_GetVectorParameterValue(TEXT("Emissive Color")) : FLinearColor::Black;
        TakeSkinOff(Silo);
        // Another one, as the Reset did put the default back.
        UMaterialInstanceDynamic *After = Tinted(TEXT("Gauge0"));
        Check(Shows() && Before && After && Was != FLinearColor::Black && After != Before && After->K2_GetVectorParameterValue(TEXT("Emissive Color")) == Was,
              TEXT("tank rules, the lights and the fluid's colour are still there once a skin is taken off"));
        Silo->Empty(0);
        Check(Silo->GetStored(0) == 0 && !Silo->GetFluid(0) && Silo->GetRules() == Good, TEXT("a tank is emptied and keeps its rules"));
        Silo->Destroy(), Small->Destroy(), Of->Destroy();
    }
    /** The real build gun's holograms: each tank on the ground, and a Mk.2 pipe from one tank to the next. */
    AHyperstorageTank *ByHandFrom = nullptr, *ByHandTo = nullptr;
    void TanksByHologram()
    {
        FActorSpawnParameters Always;
        Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FVector At = TankBase + FVector(0, -45000, 0);
        auto *By = World->SpawnActor<AFGCharacterPlayer>(LoadClass<AFGCharacterPlayer>(nullptr, TEXT("/Game/FactoryGame/Character/Player/Char_Player.Char_Player_C")), At + FVector(0, 0, 5000), FRotator::ZeroRotator, Always);
        if (!By)
            return Check(false, TEXT("a player to build tanks with"));
        const auto Against = [By](AFGHologram *H) {
            H->ValidatePlacementAndCost(By->GetInventory());
            TArray<TSubclassOf<UFGConstructDisqualifier>> All;
            H->GetConstructDisqualifiers(All);
            FString Why;
            for (const TSubclassOf<UFGConstructDisqualifier> &Each : All)
                if (!Each->GetName().Contains(TEXT("Unaffordable")) && !Each->GetName().Contains(TEXT("Initializing")))
                    Why += TEXT(" ") + Each->GetName();
            return Why;
        };
        UClass *Foundation = Load<AFGBuildable>(TEXT("Buildable/Building/Foundation/Build_Foundation_8x4_01"));
        for (int32 Lane = 0; Lane < Tanks.Num(); ++Lane)
        {
            auto *Floor = Build<AFGBuildable>(Foundation, At + FVector(5000 * Lane, 0, 0));
            const FVector Top = At + FVector(5000 * Lane, 0, 200);
            AFGHologram *H = Floor ? AFGHologram::SpawnHologramFromRecipe(Tanks[Lane].Recipe, By, Top, By) : nullptr;
            if (!H)
            {
                Check(false, GetNameSafe(Tanks[Lane].Recipe) + TEXT(": no hologram"));
                continue;
            }
            FHitResult Hit(Floor, Floor->FindComponentByClass<UPrimitiveComponent>(), Top, FVector::UpVector);
            Hit.bBlockingHit = true;
            const bool bValid = H->IsValidHitResult(Hit);
            H->UpdateHologramPlacement(Hit);
            const FString Why = Against(H);
            TArray<AActor *> Children;
            auto *New = bValid && Why.IsEmpty() ? Cast<AHyperstorageTank>(H->Construct(Children, FNetConstructionID())) : nullptr;
            Check(New && New->GetIns().Num() == Tanks[Lane].In, FString::Printf(TEXT("%s on a foundation: valid %d, at %s, against it:%s"), *Tanks[Lane].Recipe->GetName(), bValid, *(H->GetActorLocation() - Top).ToCompactString(), *Why));
            H->Destroy();
            if (New)
                New->Destroy();
            Floor->Destroy();
        }
        // The pipe.
        ByHandFrom = Build<AHyperstorageTank>(AHyperstorageTankLarge::StaticClass(), At + FVector(0, 10000, 0));
        ByHandTo = Build<AHyperstorageTank>(AHyperstorageTankLarge::StaticClass(), At + FVector(0, 13000, 0));
        ByHandFrom->SetStored(0, Water, 5000);
        UClass *Recipe = LoadClass<UFGRecipe>(nullptr, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PipelineMK2.Recipe_PipelineMK2_C"));
        AFGHologram *H = Recipe ? AFGHologram::SpawnHologramFromRecipe(Recipe, By, At, By) : nullptr;
        if (!H)
            return Check(false, TEXT("no Mk.2 pipe hologram"));
        UHyperstoragePipePort *Ends[] = {ByHandFrom->GetOuts()[0], ByHandTo->GetIns()[0]};
        FString Steps;
        bool bDone = false;
        for (UHyperstoragePipePort *End : Ends)
        {
            FHitResult Hit(End->GetOwner(), Part(End->GetOwner(), TEXT("Body")), End->GetComponentLocation() - End->GetForwardVector() * 20, End->GetForwardVector());
            Hit.bBlockingHit = true;
            H->UpdateHologramPlacement(Hit);
            H->UpdateHologramPlacement(Hit);
            Steps += FString::Printf(TEXT(" [snapped, against it:%s]"), *Against(H));
            bDone = H->DoMultiStepPlacement(false);
        }
        TArray<AActor *> Children;
        auto *New = bDone ? Cast<AFGBuildablePipeline>(H->Construct(Children, FNetConstructionID())) : nullptr;
        H->Destroy();
        Check(New && FarEnd(Ends[0]) == Ends[1], FString::Printf(TEXT("a pipe built by hand joins two tanks: %d,%s"), bDone, *Steps));
        By->Destroy();
    }
    /** Another fluid upstream: what is left in the pipe holds an emptied tank to the old one, until the pipe is emptied too. */
    void ChangeFluid()
    {
        auto *Near = Build<AHyperstorageTank>(AHyperstorageTankSmall::StaticClass(), TankBase + FVector(0, -75000, 0));
        Pipe(Near->GetIns()[0], {Fast, 600}, Water);
        Later(20, [this, Near] {
            auto *Far = Cast<AHyperstorageTank>(FarEnd(Near->GetIns()[0]) ? FarEnd(Near->GetIns()[0])->GetOwner() : nullptr);
            if (!Far)
                return Check(false, TEXT("change of fluid: no far tank"));
            float Content = 0, Most = 0;
            TSubclassOf<UFGItemDescriptor> Fluid;
            Near->GetTankReading(Content, Most, Fluid);
            Check(Content > 10 && FMath::Abs(Content - Near->GetStored(0)) < .1 && Most == 400 && Fluid == Water && Near->FindFunction(TEXT("GetTankReading")), FString::Printf(TEXT("a tank's reading for other mods: %.0f of %.0f m³"), Content, Most));
            Far->SetStored(0, Oil, 5000);
            Near->Empty(0);
            Later(8, [this, Near, Far] {
                Check(Near->GetFluid(0) == Water && Near->GetStored(0) > 0, FString::Printf(TEXT("emptied without its pipe, the rest of the old fluid runs in: %.1f m³ of %s"), Near->GetStored(0), *GetNameSafe(Near->GetFluid(0))));
                Near->Empty(0, true);
                Later(15, [this, Near, Far] {
                    Check(Near->GetFluid(0) == Oil && Near->GetStored(0) > 50 && Near->GetTrouble() == EHyperstorageTankTrouble::None && Far->GetTrouble() == EHyperstorageTankTrouble::None,
                          FString::Printf(TEXT("emptied with its pipe, it takes the new fluid: %.1f m³ of %s"), Near->GetStored(0), *GetNameSafe(Near->GetFluid(0))));
                    Near->Destroy(), Far->Destroy();
                });
            });
        });
    }
    void ReadByHand()
    {
        if (ByHandFrom && ByHandTo)
        {
            Check(ByHandTo->GetStored(0) > 300 && ByHandTo->GetFluid(0) == Water, FString::Printf(TEXT("water runs through the pipe built by hand: %.0f m³ of %s"), ByHandTo->GetStored(0), *GetNameSafe(ByHandTo->GetFluid(0))));
            // Taking the tank down leaves the pipe and the other tank working.
            ByHandTo->Destroy();
            Later(3, [this] { Check(!ByHandFrom->GetOuts()[0]->GetPipeConnection() || !FarEnd(ByHandFrom->GetOuts()[0]), TEXT("a tank taken down lets go of its pipe")); });
        }
    }
    /** A port that lost its pipe gives back what it had left, but not to a tank that was emptied or has another fluid. */
    void Leftovers()
    {
        auto *Tank = Build<AHyperstorageTank>(AHyperstorageTankSmall::StaticClass(), TankBase + FVector(0, -90000, 0));
        const auto After = [Tank](TSubclassOf<UFGItemDescriptor> Inside, TSubclassOf<UFGItemDescriptor> InPort) {
            UHyperstoragePipePort *Port = Tank->GetOuts()[0];
            Tank->SetStored(0, Inside, 100);
            Port->SetFluidDescriptor(InPort);
            Port->Box.Content = 1;
            Tank->Factory_Tick(.1f);
            return Port->Box.Content == 0 ? Tank->GetStored(0) : -1;
        };
        const double Same = After(Water, Water), Emptied = After(nullptr, Water), Other = After(Oil, Water);
        Check(Same == 101 && Emptied == 0 && Other == 100, FString::Printf(TEXT("what a port had left without its pipe: %.0f, emptied %.0f, another fluid %.0f"), Same, Emptied, Other));
        Tank->Destroy();
    }
    /** From a blueprint: the rules come along, what was in it doesn't. */
    void TankBlueprint()
    {
        auto *Tank = Build<AHyperstorageTank>(AHyperstorageTankSmall::StaticClass(), TankBase + FVector(0, -60000, 0), [this](AHyperstorageTank *New) {
            FStructProperty *Rules = CastFieldChecked<FStructProperty>(AHyperstorageTank::StaticClass()->FindPropertyByName(TEXT("Rules")));
            Rules->ContainerPtrToValuePtr<FHyperstorageTankRules>(New)->Outs = {{EFlow::Above, 60}};
            CastFieldChecked<FArrayProperty>(AHyperstorageTank::StaticClass()->FindPropertyByName(TEXT("Stored")))->ContainerPtrToValuePtr<TArray<double>>(New)->Add(200);
            CastFieldChecked<FArrayProperty>(AHyperstorageTank::StaticClass()->FindPropertyByName(TEXT("Fluids")))->ContainerPtrToValuePtr<TArray<TSubclassOf<UFGItemDescriptor>>>(New)->Add(Water);
            New->PostSerializedFromBlueprint(false);
        });
        Check(Tank && Tank->GetStored(0) == 0 && !Tank->GetFluid(0) && Tank->GetRules().Outs[0].At == 60, TEXT("a tank from a blueprint has its rules and no fluid"));
        if (Tank)
            Tank->Destroy();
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
        // The tanks are found by where they stand, their far tanks by their pipes.
        for (int32 Index = 0; Index < TankCases.Num(); ++Index)
        {
            TActorIterator<AHyperstorageTank> It(World);
            while (It && !It->GetActorLocation().Equals(TankPlace(Index), 10))
                ++It;
            TankOf.Add(It ? *It : nullptr);
            FHyperstorageTankRules Want = TankCases[Index].Rules;
            if (It)
                Want.Fit(It->GetIns().Num(), It->GetOuts().Num(), It->GetRooms());
            Check(It && It->GetClass() == TankCases[Index].Class && It->GetRules() == Want && FMath::Abs(It->GetStored(0) / It->GetCapacity() - TankCases[Index].Share) < .5,
                  FString::Printf(TEXT("the save kept the tank with %s: %.0f m³ of %s"), *TankCases[Index].Name, It ? It->GetStored(0) : -1, It ? *GetNameSafe(It->GetFluid(0)) : TEXT("")));
        }
        Later(20, [this] { ReadTankCases(TEXT("loaded"), [this] { Finish(); }); });
    }

    /** How many of these can be built. */
    int32 Unlocked(const UFGUnlockRecipe *Of) const
    {
        int32 Count = 0;
        for (const TSubclassOf<UFGRecipe> &Recipe : Of->GetRecipesToUnlock())
            Count += AFGRecipeManager::Get(World)->IsRecipeAvailable(Recipe);
        return Count;
    }
    void CheckUnlocked(int32 Containers, int32 TankCount, const TCHAR *When)
    {
        const int32 Boxes = Unlocked(GetDefault<UHyperstorageContainerUnlock>()), Fluid = Unlocked(GetDefault<UHyperstorageTankUnlock>());
        Check(Boxes == Containers && Fluid == TankCount, FString::Printf(TEXT("%s: %d of 8 containers and %d of 8 tanks are unlocked"), When, Boxes, Fluid));
    }
    /** Ours unlock with the game's milestones: Tier 4 Industrial Storage Container, Tier 5 Industrial Fluid Buffer. */
    void Milestones(TFunction<void()> Then)
    {
        const auto Reach = [this](const TCHAR *Name) {
            AFGSchematicManager::Get(World)->GiveAccessToSchematic(Load<UFGSchematic>(FString(TEXT("Schematics/Progression/")) + Name), nullptr, ESchematicUnlockFlags::Force);
        };
        CheckUnlocked(0, 0, TEXT("a new game"));
        Reach(TEXT("Schematic_5-3"));
        Later(3, [=, this] {
            CheckUnlocked(8, 0, TEXT("after the container milestone"));
            Reach(TEXT("Schematic_5-5"));
            Later(3, [=, this] {
                CheckUnlocked(8, 8, TEXT("after the tank milestone"));
                Then();
            });
        });
    }

    static void Run(AHyperstorageSubsystem *On)
    {
        auto *Test = new FHyperstorageSelfTest{On}; // for as long as the server runs
        TArray<AHyperstorageContainer *> Found;
        for (TActorIterator<AHyperstorageContainer> It(Test->World); It; ++It)
            Found.Add(*It);
        UE_LOG(LogHyperstorage, Display, TEXT("SELFTEST start, %d containers"), Found.Num());
        Test->NameTankCases();
        if (Found.Num())
        {
            Test->CheckUnlocked(8, 8, TEXT("a loaded save"));
            return Test->Kept(Found);
        }
        Test->Milestones([Test] { Test->Fresh(); });
    }
    void Fresh()
    {
        auto *Test = this;
        Test->TankPlaces();
        Test->TankRules();
        Test->TankBlueprint();
        Test->Leftovers();
        Test->TanksByHologram();
        Test->SetTankCases();
        Test->ChangeFluid();
        Test->Later(50.f, [Test] { Test->ReadByHand(); });
        Test->Later(60.f, [Test] { Test->ReadTankCases(TEXT("tanks"), [Test] { Test->Finish(); }); });
        Test->Menu();
        Test->Tab();
        Test->Ports();
        Test->Stacking();
        Test->Rings();
        Test->Frames();
        Test->RulesAtOnce();
        Test->ByHand();
        Test->OutByHand();
        Test->Speed();
        Test->SetCases();
        Test->SetGauges();
        Test->SetBelts();
        Test->Later(3.f, [Test] { Test->ReadGauges(); });
        Test->Later(16.f, [Test] { Test->ReadCases(); });
        Test->Later(27.f, [Test] { Test->ReadFreed(); });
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
