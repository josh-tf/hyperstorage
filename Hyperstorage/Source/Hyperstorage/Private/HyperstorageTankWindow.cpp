// A fluid tank's window. It edits a copy; Save sends that to the server.
#include "HyperstorageTankWindow.h"
#include "FGPlayerController.h"
#include "Hyperstorage.h"
#include "HyperstorageStyle.h"

#define LOCTEXT_NAMESPACE "Hyperstorage"
using namespace HyperstorageUi;

AHyperstorageTank *UHyperstorageTankWindow::Tank() const { return Cast<AHyperstorageTank>(mInteractObject); }

FText UHyperstorageTankWindow::Title() const { return Tank() ? Tank()->mDisplayName : FText(); }

void UHyperstorageTankWindow::Take(const FHyperstorageTankRules &From)
{
    Rules = From;
    if (const AHyperstorageTank *Of = Tank())
        Rules.Fit(Of->GetIns().Num(), Of->GetOuts().Num(), Of->GetRooms());
    Emptying = INDEX_NONE;
    Show();
}

void UHyperstorageTankWindow::Reset() { Take(Tank() ? Tank()->GetRules() : FHyperstorageTankRules()); }

void UHyperstorageTankWindow::SaveDraft()
{
    if (AHyperstorageTank *Of = Tank())
        Of->AskForRules(Rules, Player());
}

void UHyperstorageTankWindow::CopyDraft()
{
    if (AHyperstorageTank *From = Tank())
    {
        const TGuardValue<const FHyperstorageTankRules *> Wear(From->CopyInstead, &Rules);
        CopyFactoryClipboard();
    }
}

void UHyperstorageTankWindow::PasteDraft()
{
    if (AHyperstorageTank *To = Tank())
    {
        TFunction<void(const FHyperstorageTankRules &)> Into = [this](const FHyperstorageTankRules &Pasted) { Take(Pasted); };
        const TGuardValue<TFunction<void(const FHyperstorageTankRules &)>> Wear(To->PasteInstead, Into);
        PasteFactoryClipboard();
    }
}

TSharedRef<SWidget> UHyperstorageTankWindow::Other() { return SNullWidget::NullWidget; }

TSharedRef<SWidget> UHyperstorageTankWindow::Main()
{
    const TWeakObjectPtr<AHyperstorageTank> Of = Tank();
    const auto All = SNew(SVerticalBox);
    if (!Of.IsValid())
        return All;
    for (int32 Index = 0; Index < Of->GetRooms(); ++Index)
        All->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[Room(Index)];
    const auto Trouble = [Of] { return Of.IsValid() ? Of->GetTrouble() : EHyperstorageTankTrouble::None; };
    All->AddSlot().AutoHeight()[SNew(SBox).Padding(FMargin(16, 6)).Visibility_Lambda([Trouble] { return Trouble() == EHyperstorageTankTrouble::None ? EVisibility::Collapsed : EVisibility::Visible; })[Line(
        TAttribute<FText>::CreateLambda([Trouble] {
            return Trouble() == EHyperstorageTankTrouble::FluidIn ? LOCTEXT("FluidIn", "Stopped: a pipe going in has a fluid this doesn't take. To change fluid, empty the tank and its pipes.")
                                                                  : LOCTEXT("FluidOut", "Stopped: a pipe going out still has another fluid in it. Empty the tank and its pipes.");
        }),
        14, FSlateColor(Amber), true)]];
    All->AddSlot().AutoHeight().Padding(12, 14, 12, 0)[Starts()];
    for (const bool bIn : {true, false})
    {
        All->AddSlot().AutoHeight().Padding(12, 18, 12, 6)[Label(bIn ? LOCTEXT("TankIns", "WHEN EACH INPUT FILLS IT") : LOCTEXT("TankOuts", "WHEN EACH OUTPUT GIVES"))];
        for (int32 Index = 0; Index < (bIn ? Rules.Ins : Rules.Outs).Num(); ++Index)
            All->AddSlot().AutoHeight().Padding(12, 0, 12, 4)[Port(bIn, Index)];
    }
    return All;
}

TSharedRef<SWidget> UHyperstorageTankWindow::Room(int32 Index)
{
    const TWeakObjectPtr<AHyperstorageTank> Of = Tank();
    // How it is now, whatever is being changed here.
    const auto Now = [Of, Index] {
        if (!Of.IsValid())
            return FText();
        const double Share = double(Of->GetLevel(Index)) / AHyperstorageTank::LevelSteps;
        FNumberFormattingOptions Tenths;
        Tenths.MaximumFractionalDigits = 1;
        const FText Amount = FText::Format(LOCTEXT("TankAmount", "{0} of {1} m³ ({2})"), FText::AsNumber(FMath::RoundToInt32(Share * Of->GetCapacity())), FText::AsNumber(FMath::RoundToInt32(Of->GetCapacity())), FText::AsPercent(Share, &Tenths));
        return Of->GetLevel(Index) && Of->GetFluid(Index) ? FText::Format(LOCTEXT("TankHolds", "{0}: {1}"), UFGItemDescriptor::GetItemName(Of->GetFluid(Index)), Amount) : Amount;
    };
    const auto Row = SNew(SHorizontalBox);
    if (Of->GetRooms() > 1)
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)[Line(FText::Format(LOCTEXT("TankNumber", "Tank {0}"), Index + 1), 14, FSlateColor(TextMuted), true)];
    Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Line(TAttribute<FText>::CreateLambda(Now), 15, FSlateColor(TextPrimary), true)];
    // Empty asks what to throw away, in place of the button beside it.
    const auto While = [this, Index](bool bEmptying, const TSharedRef<SWidget> &What) {
        return SNew(SBox).Visibility_Lambda([this, Index, bEmptying] { return (Emptying == Index) == bEmptying ? EVisibility::Visible : EVisibility::Collapsed; })[What];
    };
    if (Of->GetKinds().Num() != 1)
        Row->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[While(false, Action(
            TAttribute<FText>::CreateLambda([this, Of, Index] {
                const TSubclassOf<UFGItemDescriptor> Kept = Rules.Only.IsValidIndex(Index) ? Rules.Only[Index] : nullptr, Shown = Kept || !Of.IsValid() ? Kept : Of->GetFluid(Index);
                return Shown ? FText::Format(LOCTEXT("OnlyFluid", "Only {0}"), UFGItemDescriptor::GetItemName(Shown)) : LOCTEXT("AnyFluid", "Any fluid");
            }),
            [this, Of, Index] {
                if (Of.IsValid() && Rules.Only.IsValidIndex(Index))
                    Rules.Only[Index] = Rules.Only[Index] ? nullptr : Of->GetFluid(Index);
            },
            [this, Index] { return Rules.Only.IsValidIndex(Index) && Rules.Only[Index]; }))];
    for (const bool bPipes : {false, true})
        Row->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[While(true, Action(bPipes ? LOCTEXT("EmptyPipes", "Tank and its pipes") : LOCTEXT("EmptyTank", "Tank only"), [this, Of, Index, bPipes] {
            Emptying = INDEX_NONE;
            if (Of.IsValid())
                Of->AskToEmpty(Index, bPipes, Player());
        }))];
    Row->AddSlot().AutoWidth()[Action(
        TAttribute<FText>::CreateLambda([this, Index] { return Emptying == Index ? LOCTEXT("EmptyCancel", "Cancel") : LOCTEXT("Empty", "Empty"); }),
        [this, Index] { Emptying = Emptying == Index ? INDEX_NONE : Index; },
        [this, Index] { return Emptying == Index; })];
    return Surface(Row, PanelRaised, FMargin(16, 6, 6, 6));
}

TSharedRef<SWidget> UHyperstorageTankWindow::Starts()
{
    const auto Row = SNew(SHorizontalBox);
    const auto Add = [&](const FText &Name, const FText &What, EHyperstorageTankPreset Which) {
        Row->AddSlot().FillWidth(1).Padding(Which == EHyperstorageTankPreset::Normal ? 0 : 6, 0, 0, 0)
            [Press(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Line(Name, 15, FSlateColor(TextPrimary), true)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Line(What, 12)],
                   [this, Which] { Take(Rules.Preset(Which)); }, [this, Which] { return Rules == Rules.Preset(Which); }, FMargin(4, 6))];
    };
    Add(LOCTEXT("PresetNormal", "Normal"), LOCTEXT("TankNormalWhat", "every port open"), EHyperstorageTankPreset::Normal);
    Add(LOCTEXT("PresetOverflow", "Overflow"), LOCTEXT("TankOverflowWhat", "last output from 95%"), EHyperstorageTankPreset::Overflow);
    Add(LOCTEXT("TankReserve", "Reserve"), LOCTEXT("TankReserveWhat", "keeps half for output 1"), EHyperstorageTankPreset::Reserve);
    if (Rules.Ins.Num() > 1 && Rules.Only.Num() == 1)
        Add(LOCTEXT("TankByproduct", "Byproduct first"), LOCTEXT("TankByproductWhat", "last input tops up to 30%"), EHyperstorageTankPreset::Byproduct);
    Add(LOCTEXT("TankBatches", "Batches"), LOCTEXT("TankBatchesWhat", "gives from 80% to 20%"), EHyperstorageTankPreset::Batches);
    return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Label(LOCTEXT("PresetsLabel", "START FROM"))] + SVerticalBox::Slot().AutoHeight()[Row];
}

TSharedRef<SWidget> UHyperstorageTankWindow::Port(bool bIn, int32 Index)
{
    using EFlow = EHyperstorageFlow;
    FHyperstorageFlow &Rule = (bIn ? Rules.Ins : Rules.Outs)[Index];
    const auto Row = SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(260)[Line(PortName(bIn, Index))]];
    const auto Choice = [&](const FText &Name, EFlow When) {
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)[Action(Name, [this, &Rule, When] {
            if (Rule.When != When)
                Rule = FHyperstorageFlow::Of(When);
            Show();
        }, [&Rule, When] { return Rule.When == When; })];
    };
    Choice(LOCTEXT("FlowAlways", "Always"), EFlow::Always);
    if (bIn)
        Choice(LOCTEXT("FlowBelow", "Up to a level"), EFlow::Below);
    else
    {
        Choice(LOCTEXT("FlowAbove", "Above a level"), EFlow::Above);
        Choice(LOCTEXT("FlowBatch", "In batches"), EFlow::Batch);
    }
    Choice(LOCTEXT("FlowOff", "Off"), EFlow::Off);
    Row->AddSlot().FillWidth(1)[SNullWidget::NullWidget];
    const auto Level = [&](const FText &Before, int32 &Value) {
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 8, 0)[Line(Before)];
        Row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(64)[Number(Value, FText())]];
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 6, 0)[Line(INVTEXT("%"))];
    };
    if (Rule.When == EFlow::Below)
        Level(LOCTEXT("LevelBelow", "fills up to"), Rule.At);
    if (Rule.When == EFlow::Above || Rule.When == EFlow::Batch)
        Level(Rule.When == EFlow::Above ? LOCTEXT("LevelAbove", "gives what is over") : LOCTEXT("LevelFrom", "starts at"), Rule.At);
    if (Rule.When == EFlow::Batch)
        Level(LOCTEXT("LevelTo", "stops at"), Rule.Stop);
    return Surface(SNew(SBox).MinDesiredHeight(36)[Row], PanelRaised, FMargin(12, 5, 6, 5));
}

/** By the side it is on, as the game's compass has it, and left or right looking at that side. */
FText UHyperstorageTankWindow::PortName(bool bIn, int32 Index) const
{
    const FText Kind = FText::Format(bIn ? LOCTEXT("InputNumber", "Input {0}") : LOCTEXT("OutputNumber", "Output {0}"), Index + 1);
    const AHyperstorageTank *Of = Tank();
    if (!Of || !(bIn ? Of->GetIns() : Of->GetOuts()).IsValidIndex(Index))
        return Kind;
    const UHyperstoragePipePort *At = (bIn ? Of->GetIns() : Of->GetOuts())[Index];
    const FText Sides[] = {LOCTEXT("East", "east"), LOCTEXT("SouthEast", "south-east"), LOCTEXT("South", "south"), LOCTEXT("SouthWest", "south-west"), LOCTEXT("West", "west"), LOCTEXT("NorthWest", "north-west"), LOCTEXT("North", "north"), LOCTEXT("NorthEast", "north-east")};
    const FText Side = Sides[(FMath::RoundToInt32(At->GetComponentRotation().Yaw / 45) % 8 + 8) % 8];
    const double Off = FVector::DotProduct(At->GetComponentLocation() - Of->GetActorLocation(), At->GetComponentRotation().RotateVector(FVector::RightVector));
    return FMath::Abs(Off) < 1 ? FText::Format(LOCTEXT("PortSide", "{0} ({1})"), Kind, Side) : FText::Format(LOCTEXT("PortSideHalf", "{0} ({1}, {2})"), Kind, Side, Off > 0 ? LOCTEXT("PortLeft", "left") : LOCTEXT("PortRight", "right"));
}

#undef LOCTEXT_NAMESPACE
