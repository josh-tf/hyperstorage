#pragma once
#include "CoreMinimal.h"
#include "HyperstorageRules.h"
#include "UI/FGInteractWidget.h"
#include "HyperstorageWindow.generated.h"

/** The rules of one container. Opened by a button that OfferIn puts in the game's own container window. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageWindow : public UFGInteractWidget
{
    GENERATED_BODY()
  public:
    UHyperstorageWindow(const FObjectInitializer &ObjectInitializer);
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry &Geometry, const FKeyEvent &Key) override;
    virtual FReply NativeOnKeyDown(const FGeometry &Geometry, const FKeyEvent &Key) override;
    virtual void OnEscapePressed_Implementation() override;
    virtual void ReleaseSlateResources(bool ReleaseChildren) override;

    /** Adds the Rules button to the window the game opened for Box. It can take a few frames to be there, so it tries again. */
    static void OfferIn(class AHyperstorageContainer *Box, class APlayerController *Player, int32 Tries = 20);
    /** The button, in that window. False without a place for it. */
    static bool AddButton(UUserWidget *GameWindow);

  private:
    friend struct FHyperstorageShot; // the pictures of it, in research/
    class AHyperstorageContainer *Box() const;
    class AFGPlayerController *Player() const;
    void Show(); // again, after a change to what it is made of
    TSharedRef<SWidget> Main();
    TSharedRef<SWidget> Picker();
    void FillPicker(const FString &Search);
    TSharedRef<SWidget> Presets();
    TSharedRef<SWidget> Output(const FText &Name, FHyperstorageOutput &Rule);
    /** The icons of List, which a click takes out, and a button that opens the picker for it. */
    TSharedRef<SWidget> Items(FHyperstorageItems &List, const FText &Empty);
    TSharedRef<SWidget> Icon(TSubclassOf<UFGItemDescriptor> Item, float Size);
    TSharedRef<SWidget> Number(int32 &Value, const FText &Hint);
    FText PortName(bool bIn, int32 Index) const;
    void Start(const FHyperstorageRules &From);
    FReply Save();
    FReply Close();

    FHyperstorageRules Draft;
    FHyperstorageItems *Picking = nullptr; // in Draft, while the picker is open
    TSharedPtr<class SBox> ContentRoot, Content;
    TSharedPtr<class SVerticalBox> List;
    TArray<TSharedPtr<struct FSlateBrush>> Brushes;
    bool bClosing = false;
};
