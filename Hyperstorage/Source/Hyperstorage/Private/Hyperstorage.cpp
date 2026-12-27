// The module, and what makes the containers buildable: build menu entries, recipes and the unlock.
#include "Hyperstorage.h"
#include "Engine/Texture2D.h"
#include "FGSchematicManager.h"
#include "HyperstorageContainer.h"
#include "ItemAmount.h"
#include "Modules/ModuleManager.h"
#include "TimerManager.h"

#if HYPERSTORAGE_SELFTEST
#include "SelfTest.inl"
#endif

DEFINE_LOG_CATEGORY(LogHyperstorage);
IMPLEMENT_MODULE(FDefaultGameModuleImpl, Hyperstorage)

namespace HyperstorageSetup
{
/** Keeps what only our class defaults point at loaded: those may be in the engine's permanent pool, whose references the
 *  garbage collector does not follow. */
template <typename T> T *Keep(T *Object)
{
    if (Object)
        Object->AddToRoot();
    return Object;
}

UTexture2D *Icon(const TCHAR *Name, int32 Size)
{
    const FString Asset = FString::Printf(TEXT("T_Hyperstorage%s_%d"), Name, Size);
    return Keep(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Hyperstorage/Icons/%s.%s"), *Asset, *Asset), nullptr, LOAD_NoWarn));
}

TArray<FItemAmount> Items(std::initializer_list<TPair<const TCHAR *, int32>> List)
{
    TArray<FItemAmount> Result;
    for (const auto &[Name, Amount] : List)
        if (UClass *Item = Keep(LoadClass<UFGItemDescriptor>(nullptr, *FString::Printf(TEXT("/Game/FactoryGame/Resource/Parts/%s/Desc_%s.Desc_%s_C"), Name, Name, Name))))
            Result.Add(FItemAmount(Item, Amount));
        else
            UE_LOG(LogHyperstorage, Error, TEXT("No such item: %s; left out of a cost"), Name);
    return Result;
}

void SetUp()
{
    struct FPart
    {
        TSubclassOf<AFGBuildable> Buildable;
        TSubclassOf<UHyperstorageDescriptor> Descriptor;
        TSubclassOf<UHyperstorageRecipe> Recipe;
        const TCHAR *Icon;
        TArray<FItemAmount> Cost;
    };
    // First numbers, for trying it out: the design's step 4 settles them.
    const FPart Parts[] = {
        {AHyperstorageHalf::StaticClass(), UHyperstorageHalfDescriptor::StaticClass(), UHyperstorageHalfRecipe::StaticClass(), TEXT("Half"),
         Items({{TEXT("SteelPlate"), 8}, {TEXT("SteelPipe"), 8}})},
        {AHyperstorageStandard::StaticClass(), UHyperstorageStandardDescriptor::StaticClass(), UHyperstorageStandardRecipe::StaticClass(), TEXT("Standard"),
         Items({{TEXT("SteelPlate"), 15}, {TEXT("SteelPipe"), 15}})},
        {AHyperstorageTall::StaticClass(), UHyperstorageTallDescriptor::StaticClass(), UHyperstorageTallRecipe::StaticClass(), TEXT("Tall"),
         Items({{TEXT("SteelPlate"), 30}, {TEXT("SteelPipe"), 30}})},
        {AHyperstorageDouble::StaticClass(), UHyperstorageDoubleDescriptor::StaticClass(), UHyperstorageDoubleRecipe::StaticClass(), TEXT("Double"),
         Items({{TEXT("SteelPlate"), 30}, {TEXT("SteelPipe"), 30}})},
        {AHyperstorageVault::StaticClass(), UHyperstorageVaultDescriptor::StaticClass(), UHyperstorageVaultRecipe::StaticClass(), TEXT("Vault"),
         Items({{TEXT("SteelPlate"), 60}, {TEXT("SteelPipe"), 60}, {TEXT("Cement"), 40}})},
        {AHyperstorageSplitter::StaticClass(), UHyperstorageSplitterDescriptor::StaticClass(), UHyperstorageSplitterRecipe::StaticClass(), TEXT("Splitter"),
         Items({{TEXT("SteelPlate"), 60}, {TEXT("SteelPipe"), 60}, {TEXT("Cement"), 40}})},
        {AHyperstorageCollector::StaticClass(), UHyperstorageCollectorDescriptor::StaticClass(), UHyperstorageCollectorRecipe::StaticClass(), TEXT("Collector"),
         Items({{TEXT("SteelPlate"), 60}, {TEXT("SteelPipe"), 60}, {TEXT("Cement"), 40}})},
        {AHyperstorageSilo::StaticClass(), UHyperstorageSiloDescriptor::StaticClass(), UHyperstorageSiloRecipe::StaticClass(), TEXT("Silo"),
         Items({{TEXT("SteelPlate"), 150}, {TEXT("SteelPipe"), 100}, {TEXT("Cement"), 100}})},
    };
    UClass *Vanilla = Keep(LoadClass<UFGItemDescriptor>(
        nullptr, TEXT("/Game/FactoryGame/Buildable/Factory/StorageContainerMk2/Desc_StorageContainerMk2.Desc_StorageContainerMk2_C")));
    if (!Vanilla)
        UE_LOG(LogHyperstorage, Error, TEXT("No Industrial Storage Container: ours have no place in the build menu"));
    float Order = 0.f;
    for (const FPart &Part : Parts)
    {
        Part.Descriptor->GetDefaultObject<UHyperstorageDescriptor>()->Setup(Part.Buildable, Vanilla, Icon(Part.Icon, 256), Icon(Part.Icon, 512), Order += 0.01f);
        Part.Recipe->GetDefaultObject<UHyperstorageRecipe>()->Setup(Part.Descriptor, Part.Cost);
    }
}
} // namespace HyperstorageSetup

void UHyperstorageDescriptor::Setup(TSubclassOf<AFGBuildable> Buildable, UClass *VanillaDescriptor, UTexture2D *Small, UTexture2D *Big, float Order)
{
    mBuildableClass = Buildable;
    mUseDisplayNameAndDescription = true;
    mDisplayName = Buildable.GetDefaultObject()->mDisplayName;
    mDescription = Buildable.GetDefaultObject()->mDescription;
    mSmallIcon = Small;
    mPersistentBigIcon = Big;
    if (!VanillaDescriptor)
        return;
    for (const TCHAR *Name : {TEXT("mCategory"), TEXT("mSubCategories"), TEXT("mMenuPriority")})
        if (const FProperty *Property = UFGItemDescriptor::StaticClass()->FindPropertyByName(Name))
            Property->CopyCompleteValue_InContainer(this, VanillaDescriptor->GetDefaultObject());
    mMenuPriority += Order;
}

UHyperstorageRecipe::UHyperstorageRecipe()
{
    mManufactoringDuration = 1;
    mProducedIn.Add(TSoftClassPtr<UObject>(FSoftObjectPath(TEXT("/Game/FactoryGame/Equipment/BuildGun/BP_BuildGun.BP_BuildGun_C"))));
}

UHyperstorageSchematic::UHyperstorageSchematic()
{
    mType = ESchematicType::EST_Custom;
    mDisplayName = NSLOCTEXT("Hyperstorage", "Schematic", "Hyperstorage");
    mTechTier = 0;
    mUnlocks.Add(CreateDefaultSubobject<UHyperstorageUnlock>(TEXT("Recipes")));
}

AHyperstorageSubsystem::AHyperstorageSubsystem() { ReplicationPolicy = ESubsystemReplicationPolicy::SpawnOnServer; }

void AHyperstorageSubsystem::BeginPlay()
{
    Super::BeginPlay();
    Unlock();
#if HYPERSTORAGE_SELFTEST
    FTimerHandle Timer;
    GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this] { FHyperstorageSelfTest::Run(this); }), 10.f, false);
#endif
}

void AHyperstorageSubsystem::Unlock()
{
    AFGSchematicManager *Manager = AFGSchematicManager::Get(GetWorld());
    if (!Manager) // it can come after the mods' subsystems
        GetWorldTimerManager().SetTimer(Retry, this, &AHyperstorageSubsystem::Unlock, 1.f, false);
    else if (!Manager->IsSchematicPurchased(UHyperstorageSchematic::StaticClass()))
        Manager->GiveAccessToSchematic(UHyperstorageSchematic::StaticClass(), nullptr,
                                       ESchematicUnlockFlags::Force | ESchematicUnlockFlags::SuppressNarrativeMessages | ESchematicUnlockFlags::BlockTelemetry);
}

UHyperstorageGameInstanceModule::UHyperstorageGameInstanceModule()
{
    bRootModule = true;
    RemoteCallObjects.Add(UHyperstorageRemoteCallObject::StaticClass());
}

void UHyperstorageGameInstanceModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    if (Phase == ELifecyclePhase::CONSTRUCTION)
    {
        // Costs go on in this first phase, before ContentLib's recipe and schematic patches (its Blueprint module applies them in
        // this same phase, and SML runs C++ modules first). Any later and ours would overwrite them.
        HyperstorageSetup::SetUp();
    }
    Super::DispatchLifecycleEvent(Phase);
}

UHyperstorageWorldModule::UHyperstorageWorldModule()
{
    bRootModule = true;
    ModSubsystems.Add(AHyperstorageSubsystem::StaticClass());
    mSchematics.Add(UHyperstorageSchematic::StaticClass());
}
