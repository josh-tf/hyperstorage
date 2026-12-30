// The module, and what makes the containers buildable: build menu entries, recipes and the unlock.
#include "Hyperstorage.h"
#include "Brushes/SlateImageBrush.h"
#include "Configuration/ConfigManager.h"
#include "Configuration/Properties/ConfigPropertyBool.h"
#include "Configuration/Properties/ConfigPropertySection.h"
#include "Configuration/Properties/WidgetExtension/CP_Section.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "FGRecipeManager.h"
#include "FGSchematicManager.h"
#include "HyperstorageContainer.h"
#include "HyperstorageTank.h"
#include "ItemAmount.h"
#include "Modules/ModuleManager.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

namespace HyperstorageSetup
{
UClass *HyperTab();
UConfigPropertyBool *TabSetting(const UGameInstance *Instance);
void PlaceAll(bool bInTab);
} // namespace HyperstorageSetup

#if HYPERSTORAGE_SELFTEST
#include "SelfTest.inl"
#endif

DEFINE_LOG_CATEGORY(LogHyperstorage);

class FHyperstorageModule : public FDefaultGameModuleImpl
{
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        AHyperstorageContainer::GuardBigSlots();
    }
};
IMPLEMENT_MODULE(FHyperstorageModule, Hyperstorage)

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
        bool bTank = false;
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
        {AHyperstorageTankSmall::StaticClass(), UHyperstorageTankSmallDescriptor::StaticClass(), UHyperstorageTankSmallRecipe::StaticClass(), TEXT("TankSmall"),
         Items({{TEXT("SteelPlate"), 10}, {TEXT("SteelPipe"), 10}, {TEXT("CopperSheet"), 5}}), true},
        {AHyperstorageTankLarge::StaticClass(), UHyperstorageTankLargeDescriptor::StaticClass(), UHyperstorageTankLargeRecipe::StaticClass(), TEXT("TankLarge"),
         Items({{TEXT("SteelPlate"), 40}, {TEXT("SteelPipe"), 40}, {TEXT("CopperSheet"), 30}}), true},
        {AHyperstorageTankSilo::StaticClass(), UHyperstorageTankSiloDescriptor::StaticClass(), UHyperstorageTankSiloRecipe::StaticClass(), TEXT("TankSilo"),
         Items({{TEXT("SteelPlate"), 200}, {TEXT("SteelPipe"), 150}, {TEXT("CopperSheet"), 150}}), true},
        {AHyperstorageTankMulti::StaticClass(), UHyperstorageTankMultiDescriptor::StaticClass(), UHyperstorageTankMultiRecipe::StaticClass(), TEXT("TankMulti"),
         Items({{TEXT("SteelPlate"), 60}, {TEXT("SteelPipe"), 60}, {TEXT("CopperSheet"), 40}}), true},
        {AHyperstorageTankOil::StaticClass(), UHyperstorageTankOilDescriptor::StaticClass(), UHyperstorageTankOilRecipe::StaticClass(), TEXT("TankOil"),
         Items({{TEXT("SteelPlate"), 120}, {TEXT("SteelPipe"), 80}, {TEXT("CopperSheet"), 80}}), true},
        {AHyperstorageTankFuel::StaticClass(), UHyperstorageTankFuelDescriptor::StaticClass(), UHyperstorageTankFuelRecipe::StaticClass(), TEXT("TankFuel"),
         Items({{TEXT("SteelPlate"), 80}, {TEXT("SteelPipe"), 60}, {TEXT("CopperSheet"), 50}}), true},
        {AHyperstorageTankWater::StaticClass(), UHyperstorageTankWaterDescriptor::StaticClass(), UHyperstorageTankWaterRecipe::StaticClass(), TEXT("TankWater"),
         Items({{TEXT("SteelPlate"), 80}, {TEXT("SteelPipe"), 80}, {TEXT("CopperSheet"), 40}}), true},
        {AHyperstorageTankGas::StaticClass(), UHyperstorageTankGasDescriptor::StaticClass(), UHyperstorageTankGasRecipe::StaticClass(), TEXT("TankGas"),
         Items({{TEXT("SteelPlate"), 80}, {TEXT("SteelPipe"), 60}, {TEXT("CopperSheet"), 50}}), true},
    };
    const auto Entry = [](const TCHAR *Path) {
        UClass *Found = Keep(LoadClass<UFGItemDescriptor>(nullptr, Path));
        if (!Found)
            UE_LOG(LogHyperstorage, Error, TEXT("No %s: ours have no place in the build menu"), Path);
        return Found;
    };
    UClass *Vanilla = Entry(TEXT("/Game/FactoryGame/Buildable/Factory/StorageContainerMk2/Desc_StorageContainerMk2.Desc_StorageContainerMk2_C"));
    UClass *VanillaTank = Entry(TEXT("/Game/FactoryGame/Buildable/Factory/IndustrialFluidContainer/Desc_IndustrialTank.Desc_IndustrialTank_C"));
    float Order = 0.f;
    for (const FPart &Part : Parts)
    {
        Part.Descriptor->GetDefaultObject<UHyperstorageDescriptor>()->Setup(Part.Buildable, Part.bTank ? VanillaTank : Vanilla, Icon(Part.Icon, 256), Icon(Part.Icon, 512), Order += 0.01f);
        Part.Recipe->GetDefaultObject<UHyperstorageRecipe>()->Setup(Part.Descriptor, Part.Cost);
    }
}

// --- The Hyper tab ----------------------------------------------------------------------------------------------------

const TCHAR *const TabKey = TEXT("HyperTab");
/** The first of these that is loaded, so every installed Hyper mod lands in the same tab. The others don't know ours, so it is last. */
UClass *HyperTab()
{
    for (const TCHAR *Mod : {TEXT("Hyperbelt"), TEXT("Hyperpipes"), TEXT("Hyperspawner"), TEXT("Hyperdepot"), TEXT("Hypermonitors"), TEXT("Hyperdrones"), TEXT("Hypermachines")})
        if (UClass *Tab = FindObject<UClass>(nullptr, *FString::Printf(TEXT("/Script/%s.%sHyperCategory"), Mod, Mod)))
            return Tab;
    return UHyperstorageHyperCategory::StaticClass();
}
UConfigPropertyBool *TabSetting(const UGameInstance *Instance)
{
    auto *Manager = Instance ? Instance->GetSubsystem<UConfigManager>() : nullptr;
    auto *Root = Manager ? Manager->GetConfigurationRootSection(FConfigId{TEXT("Hyperstorage"), FString()}) : nullptr;
    auto *Found = Root ? Root->SectionProperties.Find(TabKey) : nullptr;
    return Found ? Cast<UConfigPropertyBool>(*Found) : nullptr;
}
void PlaceAll(bool bInTab)
{
    for (const TSubclassOf<UFGRecipe> &Recipe : GetDefault<UHyperstorageUnlock>()->GetRecipesToUnlock())
        for (const FItemAmount &Product : UFGRecipe::GetProducts(Recipe))
            if (auto *Descriptor = Cast<UHyperstorageDescriptor>(Product.ItemClass.GetDefaultObject()))
                Descriptor->Place(bInTab);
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
    Beside = VanillaDescriptor;
    if (!Beside)
        return;
    if (const FProperty *Priority = UFGItemDescriptor::StaticClass()->FindPropertyByName(TEXT("mMenuPriority")))
        Priority->CopyCompleteValue_InContainer(this, Beside->GetDefaultObject());
    mMenuPriority += Order;
    Place(false);
}

void UHyperstorageDescriptor::Place(bool bInTab)
{
    const auto *Category = FindFProperty<FClassProperty>(UFGItemDescriptor::StaticClass(), TEXT("mCategory"));
    const auto *Sections = FindFProperty<FArrayProperty>(UFGItemDescriptor::StaticClass(), TEXT("mSubCategories"));
    if (!Category || !Sections)
    {
        UE_LOG(LogHyperstorage, Error, TEXT("Item descriptors have no category: the game has changed"));
        return;
    }
    if (!Beside)
        return;
    Category->CopyCompleteValue_InContainer(this, Beside->GetDefaultObject());
    Sections->CopyCompleteValue_InContainer(this, Beside->GetDefaultObject());
    auto &In = *Sections->ContainerPtrToValuePtr<TArray<TSubclassOf<UFGCategory>>>(this);
    if (!In.IsEmpty() && In[0])
        UHyperstorageSubCategory::Place(bInTab, In[0]);
    In = {mBuildableClass->IsChildOf<AHyperstorageTank>() ? UHyperstorageTankSubCategory::StaticClass() : UHyperstorageSubCategory::StaticClass()};
    if (bInTab)
        Category->SetObjectPropertyValue_InContainer(this, HyperstorageSetup::HyperTab());
}

UHyperstorageHyperCategory::UHyperstorageHyperCategory()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "HyperTab", "Hyper");
    mMenuPriority = 3.5f; // between Logistics (3) and Organization (4), as the other mods'
    if (auto *Texture = LoadObject<UTexture2D>(nullptr, TEXT("/Hyperstorage/Icons/T_HyperCategory_128.T_HyperCategory_128"), nullptr, LOAD_NoWarn))
        mCategoryIcon = FSlateImageBrush(HyperstorageSetup::Keep(Texture), FVector2D(128, 128));
}

UHyperstorageSubCategory::UHyperstorageSubCategory()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "SectionContainers", "Hyperstorage Containers");
}
UHyperstorageTankSubCategory::UHyperstorageTankSubCategory()
{
    mDisplayName = NSLOCTEXT("Hyperstorage", "SectionTanks", "Hyperstorage Tanks");
}
void UHyperstorageSubCategory::Place(bool bInTab, TSubclassOf<UFGCategory> Vanilla)
{
    // In the Hyper tab after Hyperpipes' (3, 3.5) and before Hyperdepot's (12); inline a hair after the game's section.
    const float After = Vanilla.GetDefaultObject()->GetMenuPriorityFromInstance();
    GetMutableDefault<UHyperstorageSubCategory>()->mMenuPriority = bInTab ? 10.f : After + .01f;
    GetMutableDefault<UHyperstorageTankSubCategory>()->mMenuPriority = bInTab ? 11.f : After + .02f;
}

UHyperstorageConfig::UHyperstorageConfig()
{
    ConfigId = FConfigId{TEXT("Hyperstorage"), FString()};
    DisplayName = NSLOCTEXT("Hyperstorage", "ConfigName", "Hyperstorage");
    Description = NSLOCTEXT("Hyperstorage", "ConfigDescription", "Your own game's preferences; they change nothing for other players.");
    // As the other Hyper mods: SML only draws its Blueprint property classes, and only saves what the section owns.
    static ConstructorHelpers::FClassFinder<UConfigPropertySection> SectionClass(TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertySection"));
    static ConstructorHelpers::FClassFinder<UConfigPropertyBool> BoolClass(TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyBool"));
    auto *Section = Cast<UConfigPropertySection>(CreateDefaultSubobject(TEXT("RootSection"), UConfigPropertySection::StaticClass(),
                                                                         SectionClass.Succeeded() ? SectionClass.Class.Get() : UConfigPropertySection::StaticClass(), true, false));
    if (auto *Layout = Cast<UCP_Section>(Section))
        Layout->WidgetType = ECP_SectionWidgetType::CPS_Vertical;
    auto *Tab = NewObject<UConfigPropertyBool>(Section, BoolClass.Succeeded() ? BoolClass.Class.Get() : UConfigPropertyBool::StaticClass(), TEXT("HyperTab"),
                                               Section->GetMaskedFlags(RF_PropagateToSubObjects));
    Tab->DisplayName = NSLOCTEXT("Hyperstorage", "HyperTabName", "Show in the Hyper build menu tab");
    Tab->Tooltip = NSLOCTEXT("Hyperstorage", "HyperTabTip",
                             "Off: containers and tanks sit beside the game's own.\n\nOn: they move to their own Hyper tab, which the other Hyper mods share when installed.");
    Tab->DefaultValue = Tab->Value = false;
    Section->SectionProperties.Add(HyperstorageSetup::TabKey, Tab);
    RootSection = Section;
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
UHyperstorageContainerSchematic::UHyperstorageContainerSchematic()
{
    mType = ESchematicType::EST_Custom;
    mDisplayName = NSLOCTEXT("Hyperstorage", "SectionContainers", "Hyperstorage Containers");
    mTechTier = 0;
    mUnlocks.Add(CreateDefaultSubobject<UHyperstorageContainerUnlock>(TEXT("Recipes")));
}
UHyperstorageTankSchematic::UHyperstorageTankSchematic()
{
    mType = ESchematicType::EST_Custom;
    mDisplayName = NSLOCTEXT("Hyperstorage", "SectionTanks", "Hyperstorage Tanks");
    mTechTier = 0;
    mUnlocks.Add(CreateDefaultSubobject<UHyperstorageTankUnlock>(TEXT("Recipes")));
}

AHyperstorageSubsystem::AHyperstorageSubsystem() { ReplicationPolicy = ESubsystemReplicationPolicy::SpawnOnServer; }

void AHyperstorageSubsystem::BeginPlay()
{
    Super::BeginPlay();
    GetWorldTimerManager().SetTimer(Checking, this, &AHyperstorageSubsystem::Unlock, 1.f, true, 0.f);
#if HYPERSTORAGE_SELFTEST
    FTimerHandle Timer;
    GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this] { FHyperstorageSelfTest::Run(this); }), 10.f, false);
#endif
}

// Looks at the recipes rather than the milestones, so it follows whatever unlocks the game's buildings: another mod, a ContentLib patch or
// the "unlock everything" game setting.
void AHyperstorageSubsystem::Unlock()
{
    AFGSchematicManager *Schematics = AFGSchematicManager::Get(GetWorld());
    const AFGRecipeManager *Recipes = AFGRecipeManager::Get(GetWorld());
    if (!Schematics || !Recipes) // they can come after the mods' subsystems
        return;
    bool bDone = true;
    if (!Schematics->IsSchematicPurchased(UHyperstorageSchematic::StaticClass()))
        for (const auto &[Ours, Path] : {TPair<UClass *, const TCHAR *>{UHyperstorageContainerSchematic::StaticClass(), TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_StorageContainerMk2.Recipe_StorageContainerMk2_C")},
                                         TPair<UClass *, const TCHAR *>{UHyperstorageTankSchematic::StaticClass(), TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_IndustrialTank.Recipe_IndustrialTank_C")}})
        {
            if (Schematics->IsSchematicPurchased(Ours))
                continue;
            UClass *Game = LoadClass<UFGRecipe>(nullptr, Path);
            if (!Game)
                UE_LOG(LogHyperstorage, Error, TEXT("No %s: %s is unlocked at once"), Path, *Ours->GetName());
            if (Game && !Recipes->IsRecipeAvailable(Game))
                bDone = false;
            else
                Schematics->GiveAccessToSchematic(Ours, nullptr, ESchematicUnlockFlags::Force | ESchematicUnlockFlags::SuppressNarrativeMessages | ESchematicUnlockFlags::BlockTelemetry);
        }
    if (bDone)
        GetWorldTimerManager().ClearTimer(Checking);
}

UHyperstorageGameInstanceModule::UHyperstorageGameInstanceModule()
{
    bRootModule = true;
    ModConfigurations.Add(UHyperstorageConfig::StaticClass());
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
    if (Phase != ELifecyclePhase::POST_INITIALIZATION)
        return;
    // Every mod's tab class exists by now, so HyperTab() picks the same one in all of them.
    if (auto *Tab = HyperstorageSetup::TabSetting(GetGameInstance()))
        Tab->OnPropertyValueChanged.AddUniqueDynamic(this, &UHyperstorageGameInstanceModule::PlaceInMenu);
    PlaceInMenu();
}

void UHyperstorageGameInstanceModule::PlaceInMenu()
{
    const UConfigPropertyBool *Setting = HyperstorageSetup::TabSetting(GetGameInstance());
    const bool bInTab = Setting && Setting->Value;
    HyperstorageSetup::PlaceAll(bInTab);
    UE_LOG(LogHyperstorage, Display, TEXT("Build menu: %s (tab %s)"), bInTab ? TEXT("Hyper tab") : TEXT("inline"), *GetNameSafe(HyperstorageSetup::HyperTab()));
}

UHyperstorageWorldModule::UHyperstorageWorldModule()
{
    bRootModule = true;
    ModSubsystems.Add(AHyperstorageSubsystem::StaticClass());
    mSchematics = {UHyperstorageSchematic::StaticClass(), UHyperstorageContainerSchematic::StaticClass(), UHyperstorageTankSchematic::StaticClass()};
}
