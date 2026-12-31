#pragma once
// Slate helpers of the rules window: the look of Hyperbelt's and Hypermonitors' windows. Client only.
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace HyperstorageUi
{
inline FLinearColor Hex(const TCHAR *Value) { return FLinearColor(FColor::FromHex(Value)); }
inline const FLinearColor TextPrimary = Hex(TEXT("E8E8E8")), TextMuted = Hex(TEXT("ADADAD")), Amber = Hex(TEXT("F2C14E"));
inline const FLinearColor Panel = Hex(TEXT("202021")), PanelRaised = Hex(TEXT("333333")), TitleGrey = Hex(TEXT("3E3E3E")), Well = Hex(TEXT("141414"));
/** Lighter than the panels, and a darker orange that white text reads on. */
inline const FLinearColor ButtonGrey = Hex(TEXT("414141")), ButtonOrange = Hex(TEXT("8F5015"));

inline FSlateFontInfo Font(float Size, bool bBold = false)
{
    Size *= .9f;
    // The game's composite font, so its weights and language fallbacks resolve.
    static TStrongObjectPtr<UFont> Family(LoadObject<UFont>(nullptr, TEXT("/Game/FactoryGame/Interface/Font/DescriptionText.DescriptionText")));
    return Family.IsValid() ? FSlateFontInfo(Family.Get(), Size, bBold ? TEXT("Bold") : TEXT("Regular")) : FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
}
/** One line, cut with an ellipsis where it doesn't fit. */
inline TSharedRef<STextBlock> Line(const TAttribute<FText> &Value, float Size = 14, const TAttribute<FSlateColor> &Color = FSlateColor(TextPrimary), bool bBold = false)
{
    return SNew(STextBlock).Text(Value).Font(Font(Size, bBold)).ColorAndOpacity(Color).OverflowPolicy(ETextOverflowPolicy::Ellipsis);
}
inline TSharedRef<STextBlock> Label(const FText &Value) { return Line(Value, 12, FSlateColor(TextMuted), true); }
/** A button for the keyboard too: the game never draws the focus, and leaves Enter and Space out of its menus. */
class SHyperstorageButton : public SButton
{
  public:
    virtual FReply OnKeyDown(const FGeometry &Geometry, const FKeyEvent &Key) override
    {
        if (Key.GetKey() != EKeys::Enter && Key.GetKey() != EKeys::SpaceBar)
            return SButton::OnKeyDown(Geometry, Key);
        return Key.IsRepeat() ? FReply::Handled() : ExecuteOnClick();
    }
    virtual int32 OnPaint(const FPaintArgs &Args, const FGeometry &Geometry, const FSlateRect &Culling, FSlateWindowElementList &Out, int32 Layer, const FWidgetStyle &Parent, bool bParentEnabled) const override
    {
        Layer = SButton::OnPaint(Args, Geometry, Culling, Out, Layer, Parent, bParentEnabled);
        // Not after a click.
        if (HasAnyUserFocus().Get(EFocusCause::Cleared) != EFocusCause::Navigation)
            return Layer;
        static const FSlateRoundedBoxBrush Ring(FLinearColor::Transparent, 0.f, FLinearColor::White, 2.f);
        FSlateDrawElement::MakeBox(Out, ++Layer, Geometry.ToPaintGeometry(), &Ring, ESlateDrawEffect::None, FLinearColor::Transparent);
        return Layer;
    }
};
/** Shades of the button's own colour, its ButtonColorAndOpacity. */
inline const FButtonStyle &ButtonStyle()
{
    static const FButtonStyle Style = [] {
        FButtonStyle V;
        V.SetNormal(FSlateColorBrush(FLinearColor::White));
        V.SetHovered(FSlateColorBrush(FLinearColor(1.5f, 1.5f, 1.5f)));
        V.SetPressed(FSlateColorBrush(FLinearColor(2.2f, 2.2f, 2.2f)));
        V.SetDisabled(FSlateColorBrush(FLinearColor(.4f, .4f, .4f)));
        V.SetNormalPadding(FMargin(0));
        V.SetPressedPadding(FMargin(0));
        return V;
    }();
    return Style;
}
inline const FEditableTextBoxStyle &InputStyle()
{
    static const FEditableTextBoxStyle Style = [] {
        auto V = FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(TEXT("NormalEditableTextBox"));
        V.SetFont(Font(14)).SetForegroundColor(TextPrimary).SetFocusedForegroundColor(TextPrimary).SetBackgroundColor(FLinearColor::White).SetPadding(FMargin(10, 6));
        V.SetBackgroundImageNormal(FSlateColorBrush(Well));
        V.SetBackgroundImageHovered(FSlateColorBrush(Hex(TEXT("202020"))));
        V.SetBackgroundImageFocused(FSlateRoundedBoxBrush(Hex(TEXT("3A2F22")), 0.f, Amber, 2.f));
        V.SetBackgroundImageReadOnly(FSlateColorBrush(Hex(TEXT("242424"))));
        return V;
    }();
    return Style;
}
inline TSharedRef<SWidget> Surface(const TSharedRef<SWidget> &Body, const FLinearColor &Color = Panel, const FMargin &Padding = FMargin(12))
{
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("GenericWhiteBox"))).BorderBackgroundColor(Color).Padding(Padding)[Body];
}
/** Any content as a button, orange while Active says so. */
inline TSharedRef<SWidget> Press(const TSharedRef<SWidget> &Body, TFunction<void()> Callback, TFunction<bool()> Active = nullptr, const FMargin &Padding = FMargin(10, 6))
{
    return SNew(SHyperstorageButton)
        .ButtonStyle(&ButtonStyle())
        .ContentPadding(Padding)
        .ButtonColorAndOpacity_Lambda([Active] { return FSlateColor(Active && Active() ? ButtonOrange : ButtonGrey); })
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        .OnClicked_Lambda([Callback] {
            Callback();
            return FReply::Handled();
        })[Body];
}
inline TSharedRef<SWidget> Action(const TAttribute<FText> &Name, TFunction<void()> Callback, TFunction<bool()> Active = nullptr) { return Press(Line(Name, 14, FSlateColor(FLinearColor::White)), MoveTemp(Callback), MoveTemp(Active)); }
} // namespace HyperstorageUi
