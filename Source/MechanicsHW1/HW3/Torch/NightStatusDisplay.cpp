#include "NightStatusDisplay.h"

#include "MechanicsHW1Character.h"
#include "TorchComponent.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<SWidget> MakeNightStatusDisplay(AMechanicsHW1Character& Player, UTorchComponent& Torch)
{
    const TWeakObjectPtr<AMechanicsHW1Character> LocalPlayer(&Player);
    const TWeakObjectPtr<UTorchComponent> LocalTorch(&Torch);
    const FSlateBrush* Panel = FCoreStyle::Get().GetBrush("WhiteBrush");
    const FLinearColor PanelColor(0.012f, 0.019f, 0.034f, 0.91f);
    const FLinearColor Gold(0.96f, 0.55f, 0.23f);
    const FLinearColor Ice(0.36f, 0.77f, 0.94f);
    const FLinearColor Ink(0.90f, 0.92f, 0.95f);
    const FLinearColor Muted(0.58f, 0.65f, 0.74f);
    const FSlateFontInfo Title = FCoreStyle::GetDefaultFontStyle("Bold", 12);
    const FSlateFontInfo Label = FCoreStyle::GetDefaultFontStyle("Regular", 10);

    const auto TorchHint = [LocalTorch]
    {
        if (!LocalTorch.IsValid())
        {
            return FText::GetEmpty();
        }
        if (LocalTorch->IsAtSafeFire())
        {
            return FText::FromString(TEXT("SAFE REFUGE  /  E Refuel"));
        }
        if (LocalTorch->GetFuelFraction() <= 0.0f)
        {
            return FText::FromString(TEXT("EMPTY  /  Find a fire to refuel"));
        }
        return FText::FromString(LocalTorch->IsTorchLit() ? TEXT("F Extinguish") : TEXT("F Light torch"));
    };

    const auto GhostLabel = [LocalTorch]
    {
        switch (LocalTorch.IsValid() ? LocalTorch->GetGhostFeedback() : EGhostLightFeedback::None)
        {
        case EGhostLightFeedback::Retreating: return FText::FromString(TEXT("GHOST RETREATING"));
        case EGhostLightFeedback::Burning: return FText::FromString(TEXT("GHOST BURNING"));
        case EGhostLightFeedback::Dissolving: return FText::FromString(TEXT("BANISHING GHOST"));
        case EGhostLightFeedback::Banished: return FText::FromString(TEXT("GHOST BANISHED"));
        default: return FText::GetEmpty();
        }
    };

    return SNew(SOverlay)
        .Visibility(EVisibility::HitTestInvisible)
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(24.0f))
        [
            SNew(SBox).WidthOverride(222.0f)
            [
                SNew(SBorder).BorderImage(Panel).BorderBackgroundColor(PanelColor).Padding(FMargin(14.0f, 11.0f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1.0f)
                        [ SNew(STextBlock).Text(FText::FromString(TEXT("TORCH"))).Font(Title).ColorAndOpacity(Gold) ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(STextBlock).Font(Title).ColorAndOpacity(Ink)
                            .Text_Lambda([LocalTorch]
                            {
                                const int32 Percent = LocalTorch.IsValid()
                                    ? FMath::RoundToInt(LocalTorch->GetFuelFraction() * 100.0f) : 0;
                                return FText::FromString(FString::Printf(TEXT("%d%%"), Percent));
                            })
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 5.0f, 0.0f, 7.0f)
                    [
                        SNew(SBox).HeightOverride(6.0f)
                        [
                            SNew(SProgressBar).FillColorAndOpacity(Gold)
                            .Percent_Lambda([LocalTorch] { return TOptional<float>(LocalTorch.IsValid() ? LocalTorch->GetFuelFraction() : 0.0f); })
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [ SNew(STextBlock).Text_Lambda(TorchHint).Font(Label).ColorAndOpacity(Ink) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
                    [ SNew(STextBlock).Text(FText::FromString(TEXT("STAMINA"))).Font(Label).ColorAndOpacity(Muted) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f, 0.0f, 0.0f)
                    [
                        SNew(SBox).HeightOverride(4.0f)
                        [
                            SNew(SProgressBar).FillColorAndOpacity(Ice)
                            .Percent_Lambda([LocalPlayer] { return TOptional<float>(LocalPlayer.IsValid() ? LocalPlayer->GetStaminaFraction() : 0.0f); })
                        ]
                    ]
                ]
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.0f, 26.0f))
        [
            SNew(SBox).WidthOverride(212.0f)
            .Visibility_Lambda([LocalTorch]
            {
                return LocalTorch.IsValid() && LocalTorch->GetGhostFeedback() != EGhostLightFeedback::None
                    ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
            })
            [
                SNew(SBorder).BorderImage(Panel).BorderBackgroundColor(PanelColor).Padding(FMargin(14.0f, 9.0f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    [ SNew(STextBlock).Text_Lambda(GhostLabel).Font(Title).ColorAndOpacity(Ice) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0.0f, 5.0f, 0.0f, 0.0f)
                    [
                        SNew(SBox).HeightOverride(5.0f)
                        .Visibility_Lambda([LocalTorch]
                        {
                            return LocalTorch.IsValid() && LocalTorch->GetGhostHealthFraction() > 0.0f
                                ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
                        })
                        [
                            SNew(SProgressBar).FillColorAndOpacity(Ice)
                            .Percent_Lambda([LocalTorch] { return TOptional<float>(LocalTorch.IsValid() ? LocalTorch->GetGhostHealthFraction() : 0.0f); })
                        ]
                    ]
                ]
            ]
        ];
}
