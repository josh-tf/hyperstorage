#pragma once
#include "CoreMinimal.h"
#include "HyperstorageTank.h"
#include "HyperstorageWindow.h"
#include "HyperstorageTankWindow.generated.h"

/** A fluid tank's only window: what is in it, and when each port is open. The Use key opens it. */
UCLASS()
class HYPERSTORAGE_API UHyperstorageTankWindow : public UHyperstorageWindow
{
    GENERATED_BODY()
  protected:
    virtual FText Title() const override;
    virtual void Reset() override;
    virtual void SaveDraft() override;
    virtual void CopyDraft() override;
    virtual void PasteDraft() override;
    virtual TSharedRef<SWidget> Main() override;
    virtual TSharedRef<SWidget> Other() override;

  private:
    friend struct FHyperstorageShot; // the wiki's pictures, Private/Tests
    class AHyperstorageTank *Tank() const;
    void Take(const FHyperstorageTankRules &From);
    TSharedRef<SWidget> Room(int32 Index);
    TSharedRef<SWidget> Starts();
    TSharedRef<SWidget> Port(bool bIn, int32 Index);
    FText PortName(bool bIn, int32 Index) const;

    FHyperstorageTankRules Rules; // as shown
    int32 Emptying = INDEX_NONE;  // the room whose Empty was clicked once
};
