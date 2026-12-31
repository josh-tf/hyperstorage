// Pictures of the real windows for the wiki, drawn offscreen by Slate with made-up contents.
// Does nothing without -WikiCapture=<folder>; -WikiIcons=<folder> holds the game's IconDesc_*_256.png, which the editor project only has stand-ins for.
#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "FGFactoryConnectionComponent.h"
#include "FGInventoryComponent.h"
#include "HyperstorageContainer.h"
#include "HyperstorageTank.h"
#include "HyperstorageTankWindow.h"
#include "HyperstorageWindow.h"
#include "ImageUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Slate/WidgetRenderer.h"

struct FHyperstorageShot
{
    FAutomationTestBase &Test;
    FString Out, Icons;
    UWorld *Bare = nullptr;

    void Draw(const TCHAR *Name, const TSharedRef<SWidget> &Window) const
    {
        constexpr float Scale = 1.25f;
        const FVector2D Pixels(1500, 1250); // the window is in the middle; what is round it is trimmed off
        FWidgetRenderer Renderer(true, true);
        auto *Target = FWidgetRenderer::CreateTargetFor(Pixels, TF_Bilinear, true);
        Target->AddToRoot();
        for (int32 Pass = 0; Pass < 3; ++Pass)
        {
            Renderer.DrawWidget(Target, Window, Scale, Pixels, .1f);
            FlushRenderingCommands();
        }
        TArray<FColor> Data;
        // Comes out too pale, with gamma applied twice. Put it right, and trim it, with:
        // magick in.png -trim +repage -set colorspace sRGB -colorspace RGB -set colorspace sRGB out.png
        Target->GameThread_GetRenderTargetResource()->ReadPixels(Data);
        for (FColor &Each : Data)
            Each.A = 255;
        TArray64<uint8> Png;
        FImageUtils::PNGCompressImageArray(int32(Pixels.X), int32(Pixels.Y), Data, Png);
        Test.TestTrue(Name, FFileHelper::SaveArrayToFile(Png, *(Out / Name + TEXT(".png"))));
        Target->RemoveFromRoot();
    }

    /** One of the game's items, wearing its real icon. */
    UClass *Item(const TCHAR *Path, const TCHAR *Icon) const
    {
        UClass *Class = LoadClass<UFGItemDescriptor>(nullptr, *FString::Printf(TEXT("/Game/FactoryGame/Resource/%s.%s_C"), Path, *FPaths::GetCleanFilename(Path)));
        if (!Test.TestNotNull(Path, Class))
            return nullptr;
        Class->AddToRoot();
        if (!Icon)
            return Class;
        UTexture2D *Picture = FImageUtils::ImportFileAsTexture2D(Icons / FString::Printf(TEXT("IconDesc_%s_256.png"), Icon));
        const auto *Small = FindFProperty<FObjectPropertyBase>(UFGItemDescriptor::StaticClass(), TEXT("mSmallIcon"));
        if (Test.TestNotNull(Icon, Picture) && Test.TestNotNull(TEXT("mSmallIcon"), Small))
        {
            Picture->AddToRoot();
            Small->SetObjectPropertyValue_InContainer(Class->GetDefaultObject(), Picture);
        }
        return Class;
    }

    AHyperstorageContainer *Container(UClass *Class, int32 Percent) const
    {
        auto *Box = Bare->SpawnActor<AHyperstorageContainer>(Class, FTransform::Identity);
        TInlineComponentArray<UFGFactoryConnectionComponent *> Ports(Box);
        const auto Find = [&Ports](const FString &Name) {
            UFGFactoryConnectionComponent **Found = Ports.FindByPredicate([&Name](const UFGFactoryConnectionComponent *Each) { return Each->GetName() == Name; });
            return Found ? *Found : nullptr;
        };
        Box->Ins.Reset(), Box->Outs.Reset();
        while (auto *Port = Find(FString::Printf(TEXT("Input%d"), Box->Ins.Num())))
            Box->Ins.Add(Port);
        while (auto *Port = Find(FString::Printf(TEXT("Output%d"), Box->Outs.Num())))
            Box->Outs.Add(Port);
        Box->Outs.Add(Find(TEXT("Reject0")));
        Box->Fill = uint8(Percent * AHyperstorageContainer::FillSteps / 100);
        return Box;
    }

    void Rules(const TCHAR *Name, AHyperstorageContainer *Box, const TFunction<void(FHyperstorageRules &)> &Set, const TFunction<void(UHyperstorageWindow &)> &With = {}) const
    {
        auto *Window = NewObject<UHyperstorageWindow>();
        Window->AddToRoot();
        Window->mInteractObject = Box;
        const auto Slate = Window->RebuildWidget();
        FHyperstorageRules New;
        New.Fit(Box->Ins.Num(), Box->Outs.Num() - 1);
        Set(New);
        Window->Start(New);
        if (With)
            With(*Window);
        Draw(Name, Slate);
        Window->RemoveFromRoot();
    }

    AHyperstorageTank *Tank(UClass *Class, const TArray<TPair<UClass *, float>> &Holds) const
    {
        auto *Box = Bare->SpawnActor<AHyperstorageTank>(Class, FTransform::Identity);
        TInlineComponentArray<UHyperstoragePipePort *> Ports(Box);
        Box->Ins.Reset(), Box->Outs.Reset();
        for (const bool bIn : {true, false})
            for (auto &Side = bIn ? Box->Ins : Box->Outs;;)
            {
                UHyperstoragePipePort **Found = Ports.FindByPredicate([Port = FString::Printf(TEXT("%s%d"), bIn ? TEXT("PipeIn") : TEXT("PipeOut"), Side.Num())](const UHyperstoragePipePort *Each) { return Each->GetName() == Port; });
                if (!Found)
                    break;
                Side.Add(*Found);
            }
        Box->Fluids.Reset(), Box->Levels.Reset();
        for (const auto &[Fluid, Percent] : Holds)
            Box->Fluids.Add(Fluid), Box->Levels.Add(uint8(Percent * AHyperstorageTank::LevelSteps / 100));
        Test.TestEqual(TEXT("A fluid for each tank"), Holds.Num(), Box->Rooms);
        return Box;
    }

    void TankRules(const TCHAR *Name, AHyperstorageTank *Box, const TFunction<void(FHyperstorageTankRules &)> &Set, int32 Emptying = INDEX_NONE) const
    {
        auto *Window = NewObject<UHyperstorageTankWindow>();
        Window->AddToRoot();
        Window->mInteractObject = Box;
        const auto Slate = StaticCast<UHyperstorageWindow *>(Window)->RebuildWidget();
        FHyperstorageTankRules New;
        New.Fit(Box->Ins.Num(), Box->Outs.Num(), Box->Rooms);
        Set(New);
        Window->Take(New);
        Window->Emptying = Emptying;
        Draw(Name, Slate);
        Window->RemoveFromRoot();
    }

    void Run()
    {
        Bare = UWorld::CreateWorld(EWorldType::Inactive, false);
        UClass *Plate = Item(TEXT("Parts/IronPlate/Desc_IronPlate"), TEXT("IronPlates")), *Rod = Item(TEXT("Parts/IronRod/Desc_IronRod"), TEXT("IronRods")),
               *Screw = Item(TEXT("Parts/IronScrew/Desc_IronScrew"), TEXT("IronScrews")), *Wire = Item(TEXT("Parts/Wire/Desc_Wire"), TEXT("Wire")),
               *Cable = Item(TEXT("Parts/Cable/Desc_Cable"), TEXT("Cables")), *Cement = Item(TEXT("Parts/Cement/Desc_Cement"), TEXT("Concrete"));
        Item(TEXT("Parts/IronPlateReinforced/Desc_IronPlateReinforced"), TEXT("ReinforcedIronPlates")); // in the picker
        UClass *Water = Item(TEXT("RawResources/Water/Desc_Water"), nullptr), *Oil = Item(TEXT("RawResources/CrudeOil/Desc_LiquidOil"), nullptr),
               *Fuel = Item(TEXT("Parts/Fuel/Desc_LiquidFuel"), nullptr), *Residue = Item(TEXT("Parts/HeavyOilResidue/Desc_HeavyOilResidue"), nullptr);
        using EPreset = EHyperstoragePreset;
        using EGive = EHyperstorageGive;
        using EKeep = EHyperstorageKeep;

        Rules(TEXT("ui-rules-new"), Container(AHyperstorageVault::StaticClass(), 35), [](FHyperstorageRules &) {});
        Rules(TEXT("ui-rules-sorter"), Container(AHyperstorageSplitter::StaticClass(), 5), [&](FHyperstorageRules &R) { R = R.Preset(EPreset::Sorter, {Plate, Rod, Screw, Wire}); });
        Rules(TEXT("ui-rules-stock"), Container(AHyperstorageDouble::StaticClass(), 40), [&](FHyperstorageRules &R) {
            R.Most = 500;
            for (FHyperstorageOutput &Each : R.Outputs)
                Each.Give = EGive::Off;
        });
        Rules(TEXT("ui-rules-only"), Container(AHyperstorageStandard::StaticClass(), 60), [&](FHyperstorageRules &R) {
            R.Keep = EKeep::Only;
            R.Items = {Screw};
        });
        Rules(TEXT("ui-rules-overflow"), Container(AHyperstorageTall::StaticClass(), 85), [&](FHyperstorageRules &R) { R = R.Preset(EPreset::Overflow, {}); });
        auto *Stuck = Container(AHyperstorageStandard::StaticClass(), 60);
        Stuck->Trouble = EHyperstorageTrouble::NoWay;
        Rules(TEXT("ui-rules-stopped"), Stuck, [&](FHyperstorageRules &R) {
            R.Keep = EKeep::Only;
            R.Items = {Screw};
        });
        Rules(TEXT("ui-picker"), Container(AHyperstorageStandard::StaticClass(), 60), [&](FHyperstorageRules &R) {
            R.Keep = EKeep::Only;
            R.Items = {Cable, Cement};
        }, [&](UHyperstorageWindow &W) {
            W.Picking = &W.Draft.Items;
            W.Show();
            W.FillPicker(TEXT("Iron ")); // those with a real picture: the project's own are stand-ins
        });

        using ETank = EHyperstorageTankPreset;
        TankRules(TEXT("ui-tank-overflow"), Tank(AHyperstorageTankLarge::StaticClass(), {{Residue, 95}}), [](FHyperstorageTankRules &R) { R = R.Preset(ETank::Overflow); });
        TankRules(TEXT("ui-tank-byproduct"), Tank(AHyperstorageTankLarge::StaticClass(), {{Water, 42.5f}}), [&](FHyperstorageTankRules &R) {
            R = R.Preset(ETank::Byproduct);
            R.Only[0] = Water;
        });
        TankRules(TEXT("ui-tank-batches"), Tank(AHyperstorageTankSilo::StaticClass(), {{Fuel, 63}}), [](FHyperstorageTankRules &R) { R = R.Preset(ETank::Batches); });
        TankRules(TEXT("ui-tank-multi"), Tank(AHyperstorageTankMulti::StaticClass(), {{Water, 80}, {Oil, 55}, {Fuel, 30}, {Residue, 12.5f}}), [&](FHyperstorageTankRules &R) { R.Only[1] = Oil; });
        TankRules(TEXT("ui-tank-empty"), Tank(AHyperstorageTankSmall::StaticClass(), {{Oil, 20}}), [](FHyperstorageTankRules &) {}, 0);
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHyperstorageWikiCaptureTest, "Hyperstorage.Wiki.Capture", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHyperstorageWikiCaptureTest::RunTest(const FString &)
{
    FHyperstorageShot Shot{*this};
    if (!FParse::Value(FCommandLine::Get(), TEXT("WikiCapture="), Shot.Out))
        return true;
    FParse::Value(FCommandLine::Get(), TEXT("WikiIcons="), Shot.Icons);
    Shot.Run();
    return true;
}
#endif
