// The rules window: what a container keeps, and what each output gives. It edits a copy; Save sends that to the server.
#include "HyperstorageWindow.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateImageBrush.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/NativeWidgetHost.h"
#include "Engine/Texture2D.h"
#include "FGCharacterPlayer.h"
#include "FGFactoryConnectionComponent.h"
#include "FGHUD.h"
#include "FGInputLibrary.h"
#include "FGInventoryComponent.h"
#include "FGPlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Hyperstorage.h"
#include "HyperstorageContainer.h"
#include "HyperstorageStyle.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "UI/FGGameUI.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SOverlay.h"

#define LOCTEXT_NAMESPACE "Hyperstorage"

namespace HyperstorageWindow
{
using namespace HyperstorageUi;
constexpr float Wide = 1120.f;

bool IsTyping()
{
    const TSharedPtr<SWidget> Focus = FSlateApplication::Get().GetKeyboardFocusedWidget();
    return Focus && Focus->GetType() == FName(TEXT("SEditableText"));
}
FText UseKey(APlayerController *Player)
{
    const FText Key = Player ? UFGInputLibrary::GetInputActionNameAsText(Player, FName(TEXT("PlayerActions_Use"))) : FText();
    return Key.IsEmpty() ? INVTEXT("E") : Key;
}
/** The items in a container, each once, in the order they lie. */
FHyperstorageItems Inside(AHyperstorageContainer *Box)
{
    TArray<FInventoryStack> Stacks;
    if (Box && Box->GetStorageInventory())
        Box->GetStorageInventory()->GetInventoryStacks(Stacks);
    FHyperstorageItems Found;
    for (const FInventoryStack &Each : Stacks)
        if (FHyperstorageRules::IsItem(Each.Item.GetItemClass()))
            Found.AddUnique(Each.Item.GetItemClass());
    return Found;
}
void Open(AHyperstorageContainer *Box, APlayerController *Player, TSubclassOf<UFGInteractWidget> Window)
{
    if (auto *HUD = Player ? Cast<AFGHUD>(Player->GetHUD()) : nullptr; HUD && Box)
        HUD->OpenInteractUI(Window, Box);
}
void Shut(UFGInteractWidget *Window)
{
    auto *HUD = Window->GetOwningPlayer() ? Cast<AFGHUD>(Window->GetOwningPlayer()->GetHUD()) : nullptr;
    if (HUD && HUD->GetGameUI())
        HUD->GetGameUI()->PopWidget(Window);
}
} // namespace HyperstorageWindow

UHyperstorageWindow::UHyperstorageWindow(const FObjectInitializer &ObjectInitializer) : Super(ObjectInitializer)
{
    mSupportsCaching = false;
    mSupportsStacking = false;
    SetIsFocusable(true);
    mUseKeyboard = true;
    mUseMouse = true;
    mCaptureInput = true;
    mDisablePlayerActions = true;
    mDisableBuildGunActions = true;
    mDisablePlayerEquipmentManagement = true;
    mFlushMouseKeysOnOpen = true;
    mDesiredHorizontalAlignment = HAlign_Fill;
    mDesiredVerticalAlignment = VAlign_Fill;
    mDesiredAlignmentSize = FSlateChildSize(ESlateSizeRule::Fill);
}

AHyperstorageContainer *UHyperstorageWindow::Box() const { return Cast<AHyperstorageContainer>(mInteractObject); }
AFGPlayerController *UHyperstorageWindow::Player() const { return Cast<AFGPlayerController>(GetOwningPlayer()); }

// --- The way in -------------------------------------------------------------------------------------------------------

void UHyperstorageWindow::OfferIn(AHyperstorageContainer *Box, APlayerController *Player, int32 Tries)
{
    const auto *HUD = Cast<AFGHUD>(Player->GetHUD());
    if (UFGGameUI *UI = HUD ? HUD->GetGameUI() : nullptr)
        for (UFGInteractWidget *Window : UI->GetInteractWidgetStack())
            if (Window && Window->mInteractObject == Box && !Window->IsA<UHyperstorageWindow>() && AddButton(Window))
                return;
    if (Tries <= 0)
    {
        UE_LOG(LogHyperstorage, Warning, TEXT("No place for the Rules button in the container window: has a game update changed it?"));
        return;
    }
    Box->GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Box, [Box, Player = TWeakObjectPtr<APlayerController>(Player), Tries] {
        if (Player.IsValid())
            OfferIn(Box, Player.Get(), Tries - 1);
    }));
}

bool UHyperstorageWindow::AddButton(UUserWidget *GameWindow)
{
    static const FName Name(TEXT("HyperstorageRules"));
    auto *Canvas = GameWindow->WidgetTree ? Cast<UCanvasPanel>(GameWindow->WidgetTree->FindWidget(FName(TEXT("StoragePanel")))) : nullptr;
    if (!Canvas)
        return false;
    for (const UWidget *Each : Canvas->GetAllChildren())
        if (Each && Each->GetFName() == Name)
            return true;
    // The game may show the same window again for a container that isn't ours: the button goes by what the window is open on.
    const TWeakObjectPtr<UFGInteractWidget> Window = Cast<UFGInteractWidget>(GameWindow);
    const auto Ours = [Window] { return Window.IsValid() ? Cast<AHyperstorageContainer>(Window->mInteractObject) : nullptr; };
    auto *Host = NewObject<UNativeWidgetHost>(GameWindow->WidgetTree, Name);
    Host->SetContent(SNew(SBox).WidthOverride(112).HeightOverride(44).Visibility_Lambda([Ours] { return Ours() ? EVisibility::Visible : EVisibility::Collapsed; })
                         [HyperstorageUi::Action(LOCTEXT("OpenRules", "Rules"), [Window, Ours] {
                             AHyperstorageContainer *Box = Ours();
                             if (!Box)
                                 return;
                             // Not from inside its own click: closing takes the button apart.
                             Box->GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Box, [Box, Window] {
                                 if (!Window.IsValid())
                                     return;
                                 APlayerController *Player = Window->GetOwningPlayer();
                                 HyperstorageWindow::Shut(Window.Get());
                                 HyperstorageWindow::Open(Box, Player, StaticClass());
                             }));
                         }, [] { return true; })]);
    // Under Store All, in the middle of its column.
    UCanvasPanelSlot *Slot = Canvas->AddChildToCanvas(Host);
    Slot->SetAnchors(FAnchors(1.f, .5f));
    Slot->SetAlignment(FVector2D(.5, .5));
    Slot->SetPosition(FVector2D(-85., 100.));
    Slot->SetAutoSize(true);
    Slot->SetZOrder(60);
    return true;
}

// --- The window -------------------------------------------------------------------------------------------------------

void UHyperstorageWindow::Start(const FHyperstorageRules &From)
{
    Picking = nullptr;
    Draft = From;
    if (const AHyperstorageContainer *Of = Box())
        Draft.Fit(Of->GetInputs().Num(), Of->GetOutputs().Num() - 1);
    Show();
}

FText UHyperstorageWindow::Title() const
{
    const AHyperstorageContainer *Of = Box();
    return Of ? FText::Format(LOCTEXT("RulesTitle", "{0}: rules"), Of->mDisplayName) : FText();
}

void UHyperstorageWindow::Reset()
{
    const AHyperstorageContainer *Of = Box();
    Start(Of ? Of->GetRules() : FHyperstorageRules());
}

void UHyperstorageWindow::SaveDraft()
{
    if (AHyperstorageContainer *Of = Box())
        Of->AskForRules(Draft, Player());
}

void UHyperstorageWindow::CopyDraft()
{
    // As shown, saved or not: the container copies its own rules, so it wears these for a moment.
    if (AHyperstorageContainer *From = Box())
    {
        const TGuardValue<const FHyperstorageRules *> Wear(From->CopyInstead, &Draft);
        CopyFactoryClipboard();
    }
}

void UHyperstorageWindow::PasteDraft()
{
    if (AHyperstorageContainer *To = Box())
    {
        TFunction<void(const FHyperstorageRules &)> Into = [this](const FHyperstorageRules &Pasted) { Start(Pasted); };
        const TGuardValue<TFunction<void(const FHyperstorageRules &)>> Take(To->PasteInstead, Into);
        PasteFactoryClipboard();
    }
}

TSharedRef<SWidget> UHyperstorageWindow::Other()
{
    return HyperstorageUi::Action(LOCTEXT("Contents", "Contents"), [this] {
        AHyperstorageContainer *Of = Box();
        AFGPlayerController *Who = Player();
        Close();
        if (Of && Who)
            Of->GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Of, [Of, Who = TWeakObjectPtr<AFGPlayerController>(Who)] {
                if (auto *Character = Who.IsValid() ? Cast<AFGCharacterPlayer>(Who->GetPawn()) : nullptr)
                    IFGUseableInterface::Execute_OnUse(Of, Character, FUseState());
            }));
    });
}

TSharedRef<SWidget> UHyperstorageWindow::RebuildWidget()
{
    using namespace HyperstorageWindow;
    const auto TitleBar = Surface(SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(16, 0)[Line(Title(), 18)] +
                                      SHorizontalBox::Slot().AutoWidth()[SNew(SBox).ToolTipText(LOCTEXT("Close", "Close")).WidthOverride(54).HeightOverride(42)[Action(INVTEXT("×"), [this] { Close(); })]],
                                  TitleGrey, FMargin(0));
    const auto Footer = Surface(
        SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(140)[Action(LOCTEXT("Save", "Save"), [this] { Save(); }, [] { return true; })]] +
            SHorizontalBox::Slot().AutoWidth().Padding(8, 0, 0, 0)[Action(LOCTEXT("Copy", "Copy"), [this] { CopyDraft(); })] +
            SHorizontalBox::Slot().AutoWidth().Padding(8, 0, 0, 0)[Action(LOCTEXT("Paste", "Paste"), [this] { PasteDraft(); })] +
            SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(16, 0)[Line(FText::Format(LOCTEXT("Keys", "{0} or Esc closes without saving"), UseKey(GetOwningPlayer())), 12, FSlateColor(TextMuted))] +
            SHorizontalBox::Slot().AutoWidth()[Other()] +
            SHorizontalBox::Slot().AutoWidth().Padding(8, 0, 0, 0)[Action(LOCTEXT("Cancel", "Cancel"), [this] { Close(); })],
        PanelRaised, FMargin(14, 10));
    const auto Window = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[TitleBar] +
                        SVerticalBox::Slot().AutoHeight()[Surface(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[SAssignNew(Content, SBox)] + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[Footer], Panel, FMargin(8))];
    // Shrunk to fit a small screen or a large interface scale.
    SAssignNew(ContentRoot, SBox)[SNew(SOverlay) + SOverlay::Slot()[Surface(SNullWidget::NullWidget, FLinearColor(0, 0, 0, .38f), FMargin(0))] +
                                  SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[SNew(SBox).WidthOverride(Wide)[Window]]]];
    Reset();
    return ContentRoot.ToSharedRef();
}

void UHyperstorageWindow::Show()
{
    if (!Content)
        return;
    List.Reset();
    // Only then the icons: what is still shown uses the old ones.
    TArray<TSharedPtr<FSlateBrush>> Old = MoveTemp(Brushes);
    Content->SetContent(Picking ? Picker() : Main());
    SetKeyboardFocus(); // the field that had it may be gone, and Esc with it
}

TSharedRef<SWidget> UHyperstorageWindow::Main()
{
    using namespace HyperstorageWindow;
    const TWeakObjectPtr<AHyperstorageContainer> Of = Box();
    // How it is now, whatever is being changed here.
    const auto Status = Surface(
        Line(TAttribute<FText>::CreateLambda([Of] {
                 if (!Of.IsValid())
                     return FText();
                 if (Of->GetTrouble() == EHyperstorageTrouble::NoWay)
                     return LOCTEXT("NoWay", "Stopped: an item it doesn't keep is waiting, and no Leftovers output has a belt.");
                 if (Of->GetTrouble() == EHyperstorageTrouble::Blocked)
                     return LOCTEXT("Blocked", "Stopped: Leftovers is blocked. Its belt is full or too slow.");
                 return FText::Format(LOCTEXT("Fine", "{0} full"), FText::AsPercent(double(Of->GetFill()) / AHyperstorageContainer::FillSteps));
             }),
             14, TAttribute<FSlateColor>::CreateLambda([Of] { return FSlateColor(Of.IsValid() && Of->GetTrouble() != EHyperstorageTrouble::None ? Amber : TextPrimary); }), true),
        PanelRaised, FMargin(16, 10));

    const auto Keep = [this](const FText &Name, EHyperstorageKeep Which) {
        return Action(Name, [this, Which] { Draft.Keep = Which, Show(); }, [this, Which] { return Draft.Keep == Which; });
    };
    const bool bList = Draft.Keep == EHyperstorageKeep::Only || Draft.Keep == EHyperstorageKeep::Except;
    const auto Keeps = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Label(LOCTEXT("KeepsLabel", "WHAT IT KEEPS"))] +
                       SVerticalBox::Slot().AutoHeight()
                           [SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[Keep(LOCTEXT("KeepAnything", "Anything"), EHyperstorageKeep::Anything)] +
                            SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[Keep(LOCTEXT("KeepOnly", "Only these"), EHyperstorageKeep::Only)] +
                            SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[Keep(LOCTEXT("KeepExcept", "All but these"), EHyperstorageKeep::Except)] +
                            SHorizontalBox::Slot().AutoWidth()[Keep(LOCTEXT("KeepAsked", "What the outputs give"), EHyperstorageKeep::Asked)] +
                            SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(16, 0, 10, 0)[Line(LOCTEXT("Most", "At most, of each item"))] +
                            SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(130)[Number(Draft.Most, LOCTEXT("NoLimit", "no limit"))]]] +
                       SVerticalBox::Slot().AutoHeight().Padding(0, bList ? 8 : 0, 0, 0)
                           [bList ? Items(Draft.Items, Draft.Keep == EHyperstorageKeep::Only ? LOCTEXT("FirstItem", "The first item that arrives") : LOCTEXT("NoItems", "No items chosen")) : SNullWidget::NullWidget];

    const auto Outputs = SNew(SVerticalBox) +
                         SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Label(LOCTEXT("OutputsLabel", "WHAT EACH OUTPUT GIVES"))] +
                                                                               SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(130)[Label(LOCTEXT("LeaveLabel", "LEAVE IN HERE"))]]];
    for (int32 Index = 0; Index < Draft.Outputs.Num(); ++Index)
        Outputs->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[Output(PortName(false, Index), Draft.Outputs[Index])];
    Outputs->AddSlot().AutoHeight()[Output(LOCTEXT("SidePort", "Side port"), Draft.Reject)];
    const auto Hint = Line(LOCTEXT("LeftoversHint", "Leftovers: what the container doesn't keep or has no room for."), 12, FSlateColor(TextMuted));

    const auto Inputs = SNew(SWrapBox).UseAllottedSize(true);
    for (int32 Index = 0; Index < Draft.Closed.Num(); ++Index)
        Inputs->AddSlot().Padding(0, 0, 6, 0)[Action(
            TAttribute<FText>::CreateLambda([this, Index, Name = PortName(true, Index)] {
                return FText::Format(Draft.Closed.IsValidIndex(Index) && Draft.Closed[Index] ? LOCTEXT("InputOff", "{0}: off") : LOCTEXT("InputOn", "{0}: on"), Name);
            }),
            [this, Index] { Draft.Closed[Index] = !Draft.Closed[Index]; }, [this, Index] { return Draft.Closed.IsValidIndex(Index) && !Draft.Closed[Index]; })];

    return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Status] + SVerticalBox::Slot().AutoHeight().Padding(12, 14, 12, 0)[Presets()] + SVerticalBox::Slot().AutoHeight().Padding(12, 18, 12, 0)[Keeps] +
           SVerticalBox::Slot().AutoHeight().Padding(12, 18, 12, 0)[Outputs] + SVerticalBox::Slot().AutoHeight().Padding(12, 6, 12, 0)[Hint] +
           SVerticalBox::Slot().AutoHeight().Padding(12, 18, 12, 8)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Label(LOCTEXT("InputsLabel", "INPUTS"))] + SVerticalBox::Slot().AutoHeight()[Inputs]];
}

TSharedRef<SWidget> UHyperstorageWindow::Presets()
{
    using namespace HyperstorageWindow;
    const auto Row = SNew(SHorizontalBox);
    const FHyperstorageItems Here = Inside(Box());
    const auto Add = [&](const FText &Name, const FText &What, EHyperstoragePreset Which) {
        const auto Is = [this, New = Draft.Preset(Which, Here)] { return Draft == New; };
        Row->AddSlot().FillWidth(1).Padding(0, 0, Which == EHyperstoragePreset::Overflow ? 0 : 6, 0)
            [Press(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Line(Name, 15, FSlateColor(TextPrimary), true)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Line(What, 12)],
                   [this, Which] { Start(Draft.Preset(Which, Inside(Box()))); }, Is)];
    };
    Add(LOCTEXT("PresetNormal", "Normal"), LOCTEXT("PresetNormalWhat", "keeps and gives anything"), EHyperstoragePreset::Normal);
    Add(LOCTEXT("PresetOne", "One item"), LOCTEXT("PresetOneWhat", "the first one that arrives"), EHyperstoragePreset::One);
    Add(LOCTEXT("PresetSorter", "Sorter"), LOCTEXT("PresetSorterWhat", "an item for each output"), EHyperstoragePreset::Sorter);
    Add(LOCTEXT("PresetOverflow", "Overflow"), LOCTEXT("PresetOverflowWhat", "fills up, then passes on"), EHyperstoragePreset::Overflow);
    return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Label(LOCTEXT("PresetsLabel", "START FROM"))] + SVerticalBox::Slot().AutoHeight()[Row];
}

TSharedRef<SWidget> UHyperstorageWindow::Output(const FText &Name, FHyperstorageOutput &Rule)
{
    using namespace HyperstorageWindow;
    const auto Row = SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(130)[Line(Name)]];
    for (const auto &[Text, Give] : {TPair<FText, EHyperstorageGive>(LOCTEXT("GiveAnything", "Anything"), EHyperstorageGive::Anything), TPair<FText, EHyperstorageGive>(LOCTEXT("GiveOnly", "Only these"), EHyperstorageGive::Only),
                                     TPair<FText, EHyperstorageGive>(LOCTEXT("GiveLeftovers", "Leftovers"), EHyperstorageGive::Leftovers), TPair<FText, EHyperstorageGive>(LOCTEXT("GiveOff", "Off"), EHyperstorageGive::Off)})
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)[Action(Text, [this, &Rule, Give = Give] { Rule.Give = Give, Show(); }, [&Rule, Give = Give] { return Rule.Give == Give; })];
    Row->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(8, 0)[Rule.Give == EHyperstorageGive::Only ? Items(Rule.Items, LOCTEXT("GivesNothing", "Nothing yet")) : SNullWidget::NullWidget];
    const bool bStored = Rule.Give == EHyperstorageGive::Anything || Rule.Give == EHyperstorageGive::Only;
    Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(130)[bStored ? Number(Rule.Leave, LOCTEXT("LeaveNone", "nothing")) : SNullWidget::NullWidget]];
    return Surface(SNew(SBox).MinDesiredHeight(36)[Row], PanelRaised, FMargin(12, 5, 6, 5));
}

TSharedRef<SWidget> UHyperstorageWindow::Icon(TSubclassOf<UFGItemDescriptor> Item, float Size)
{
    const auto &Brush = Brushes.Add_GetRef(MakeShared<FSlateImageBrush>(UFGItemDescriptor::GetSmallIcon(Item), FVector2D(Size, Size)));
    return SNew(SImage).Image(Brush.Get());
}

TSharedRef<SWidget> UHyperstorageWindow::Items(FHyperstorageItems &Of, const FText &Empty)
{
    using namespace HyperstorageWindow;
    const auto Row = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4, 4));
    if (Of.IsEmpty())
        Row->AddSlot().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[Line(Empty, 14, FSlateColor(TextMuted))];
    for (const TSubclassOf<UFGItemDescriptor> &Item : Of)
    {
        const FText Name = UFGItemDescriptor::GetItemName(Item);
        const auto Face = SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[Icon(Item, 28)];
        if (Of.Num() == 1) // room for its name
            Face->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 4, 0)[SNew(SBox).MaxDesiredWidth(150)[Line(Name)]];
        const auto Button = Press(Face, [this, &Of, Item] { Of.Remove(Item), Show(); }, nullptr, FMargin(3));
        Button->SetToolTipText(FText::Format(LOCTEXT("TakeOut", "{0} (click to take it off the list)"), Name));
        Row->AddSlot()[Button];
    }
    if (Of.Num() < FHyperstorageRules::MaxItems)
        Row->AddSlot().VAlign(VAlign_Center)[Action(LOCTEXT("AddItem", "+ Item"), [this, &Of] { Picking = &Of, Show(); })];
    return Row;
}

TSharedRef<SWidget> UHyperstorageWindow::Number(int32 &Value, const FText &Hint)
{
    const auto Self = MakeShared<TWeakPtr<SEditableTextBox>>();
    const auto Field = SNew(SEditableTextBox)
                           .Style(&HyperstorageUi::InputStyle())
                           .Text(Value > 0 ? FText::FromString(FString::FromInt(Value)) : FText())
                           .HintText(Hint)
                           .MaximumLength(9)
                           .SelectAllTextWhenFocused(true)
                           .ClearKeyboardFocusOnCommit(false) // or Esc no longer reaches the window
                           .OnTextChanged_Lambda([&Value, Self](const FText &Typed) {
                               FString Digits;
                               for (const TCHAR Each : Typed.ToString())
                                   if (Each >= '0' && Each <= '9')
                                       Digits.AppendChar(Each);
                               Value = FCString::Atoi(*Digits);
                               if (const auto Shown = Self->Pin(); Shown && Digits != Typed.ToString())
                                   Shown->SetText(FText::FromString(Digits));
                           })
                           .OnTextCommitted_Lambda([this](const FText &, ETextCommit::Type Type) {
                               if (Type == ETextCommit::OnEnter)
                                   Save();
                           });
    *Self = Field;
    return Field;
}

/** By where it is, looking at that end of the container. */
FText UHyperstorageWindow::PortName(bool bIn, int32 Index) const
{
    const AHyperstorageContainer *Of = Box();
    const TArray<UFGFactoryConnectionComponent *> None, &All = !Of ? None : bIn ? Of->GetInputs() : Of->GetOutputs();
    const int32 Count = All.Num() - (bIn ? 0 : 1); // without the side port
    if (Count <= 1 || !All.IsValidIndex(Index))
        return bIn ? LOCTEXT("Input", "Input") : LOCTEXT("Output", "Output");
    const FVector At = All[Index]->GetRelativeLocation();
    const bool bTop = At.Z > 300, bLeft = (At.X < 0) != bIn, bWide = FMath::Abs(At.X) > 1;
    if (Count > 2)
        return bTop ? (bLeft ? LOCTEXT("TopLeft", "Top left") : LOCTEXT("TopRight", "Top right")) : (bLeft ? LOCTEXT("BottomLeft", "Bottom left") : LOCTEXT("BottomRight", "Bottom right"));
    return bWide ? (bLeft ? LOCTEXT("Left", "Left") : LOCTEXT("Right", "Right")) : bTop ? LOCTEXT("Top", "Top") : LOCTEXT("Bottom", "Bottom");
}

TSharedRef<SWidget> UHyperstorageWindow::Picker()
{
    using namespace HyperstorageWindow;
    const auto Body = SNew(SVerticalBox) +
                      SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                          [SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[SNew(SEditableTextBox).Style(&InputStyle()).HintText(LOCTEXT("Search", "Search items")).ClearKeyboardFocusOnCommit(false).OnTextChanged_Lambda([this](const FText &Typed) { FillPicker(Typed.ToString()); })] +
                           SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16, 0)[Line(TAttribute<FText>::CreateLambda([this] { return FText::Format(LOCTEXT("Chosen", "{0} of {1} chosen"), Picking ? Picking->Num() : 0, FHyperstorageRules::MaxItems); }))] +
                           SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(140)[Action(LOCTEXT("Done", "Done"), [this] { Picking = nullptr, Show(); }, [] { return true; })]]] +
                      SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(480)[Surface(SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll) + SScrollBox::Slot()[SAssignNew(List, SVerticalBox)], Well, FMargin(4))]];
    FillPicker(FString());
    return SNew(SBox).Padding(12)[Body];
}

void UHyperstorageWindow::FillPicker(const FString &Search)
{
    using namespace HyperstorageWindow;
    if (!List)
        return;
    // ponytail: the item classes already loaded, as in Hyperspawner. The game loads every recipe's items at the start.
    FHyperstorageItems All;
    for (TObjectIterator<UClass> It; It; ++It)
        if (FHyperstorageRules::IsItem(*It) && UFGItemDescriptor::GetSmallIcon(*It))
            All.Add(*It);
    // What is in the container first.
    const FHyperstorageItems Here = Inside(Box());
    All.Sort([&Here](const TSubclassOf<UFGItemDescriptor> &A, const TSubclassOf<UFGItemDescriptor> &B) {
        const bool bA = Here.Contains(A), bB = Here.Contains(B);
        return bA != bB ? bA : UFGItemDescriptor::GetItemName(A).CompareTo(UFGItemDescriptor::GetItemName(B)) < 0;
    });
    List->ClearChildren();
    Brushes.Reset();
    for (const TSubclassOf<UFGItemDescriptor> &Item : All)
    {
        const FText Name = UFGItemDescriptor::GetItemName(Item);
        if (!Search.IsEmpty() && !Name.ToString().Contains(Search))
            continue;
        const auto Row = SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[Icon(Item, 32)] + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Line(Name, 15)];
        if (Here.Contains(Item))
            Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Line(LOCTEXT("InHere", "in this container"), 12, TAttribute<FSlateColor>::CreateLambda([this, Item] {
                return FSlateColor(Picking && Picking->Contains(Item) ? FLinearColor::White : TextMuted);
            }))];
        List->AddSlot().AutoHeight().Padding(0, 0, 0, 2)
            [SNew(SHyperstorageButton)
                 .ButtonStyle(&ButtonStyle())
                 .ContentPadding(FMargin(10, 4))
                 .ButtonColorAndOpacity_Lambda([this, Item] { return FSlateColor(Picking && Picking->Contains(Item) ? ButtonOrange : ButtonGrey); })
                 .OnClicked_Lambda([this, Item] {
                     if (Picking && !Picking->Remove(Item) && Picking->Num() < FHyperstorageRules::MaxItems)
                         Picking->Add(Item);
                     return FReply::Handled();
                 })[Row]];
    }
}

// --- Closing and keys, as Hyperbelt's and Hypermonitors' windows --------------------------------------------------------

void UHyperstorageWindow::NativeConstruct()
{
    Super::NativeConstruct();
    SetAllNavigationRules(EUINavigationRule::Wrap, NAME_None); // Tab stays in the window
    // Focus on the window, not a field, so the Use key closes it straight away; click a field to type.
    SetKeyboardFocus();
}

FReply UHyperstorageWindow::Save()
{
    SaveDraft();
    return Close();
}

FReply UHyperstorageWindow::Close()
{
    if (bClosing)
        return FReply::Handled();
    bClosing = true;
    HyperstorageWindow::Shut(this);
    SetVisibility(ESlateVisibility::Collapsed);
    if (ContentRoot)
        ContentRoot->SetContent(SNullWidget::NullWidget);
    RemoveFromParent();
    return FReply::Handled();
}

FReply UHyperstorageWindow::NativeOnPreviewKeyDown(const FGeometry &Geometry, const FKeyEvent &Key)
{
    // Preview runs before a text field can swallow Escape.
    const FKey Pressed = Key.GetKey();
    if (Pressed == EKeys::Escape)
    {
        if (!Picking)
            return Close();
        Picking = nullptr; // one step back
        Show();
        return FReply::Handled();
    }
    // The Use key closes too, matched by name as the game's prompts show it. Not while typing, where it's a letter, and not on
    // repeat, so holding the press that opened the window doesn't shut it.
    if (!Key.IsRepeat() && !HyperstorageWindow::IsTyping() && UFGInputLibrary::GetAbbreviatedKeyName(Pressed).EqualTo(HyperstorageWindow::UseKey(GetOwningPlayer())))
        return Close();
    if (Pressed == EKeys::Tab) // the game leaves it out of its menus too
        return FReply::Handled().SetNavigation(Key.IsShiftDown() ? EUINavigation::Previous : EUINavigation::Next, ENavigationGenesis::Keyboard);
    return Super::NativeOnPreviewKeyDown(Geometry, Key);
}

FReply UHyperstorageWindow::NativeOnKeyDown(const FGeometry &Geometry, const FKeyEvent &Key)
{
    if (Key.GetKey() == EKeys::Escape)
        return Close();
    // What a field left over must not reach the game behind it.
    return HyperstorageWindow::IsTyping() ? FReply::Handled() : Super::NativeOnKeyDown(Geometry, Key);
}

void UHyperstorageWindow::OnEscapePressed_Implementation() { Close(); }

void UHyperstorageWindow::ReleaseSlateResources(bool ReleaseChildren)
{
    Super::ReleaseSlateResources(ReleaseChildren);
    ContentRoot.Reset();
    Content.Reset();
    List.Reset();
    Brushes.Reset();
}

#undef LOCTEXT_NAMESPACE
