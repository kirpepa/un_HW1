#include "HW1HUD.h"

#include "AI/HW2AICharacter.h"
#include "AI/HW2AIController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "HW1Character.h"
#include "HW3/HW3Ghost.h"
#include "HW3/HW3Torch.h"

void AHW1HUD::DrawHUD()
{
    Super::DrawHUD();
    const AHW1Character* Character = Cast<AHW1Character>(GetOwningPawn());
    if (!Canvas || !Character)
    {
        return;
    }

    const float Scale = FMath::Clamp(Canvas->ClipY / 720.0f, 0.7f, 2.0f);
    const UHW3Torch* Torch = Character->GetTorch();
    const bool bNight = Torch->IsAvailable();
    const FLinearColor Panel(.018f, .026f, .045f, .90f);
    const FLinearColor Muted(.72f, .81f, .88f);
    const FLinearColor Amber(1.0f, .63f, .25f);
    const FLinearColor Teal(.24f, .89f, .78f);
    UFont* Small = GEngine->GetSmallFont();
    const auto Text = [&](const FString& Value, const FLinearColor& Color, float X, float Y)
    {
        DrawText(Value, Color, X * Scale, Y * Scale, Small, Scale);
    };
    const auto Rect = [&](const FLinearColor& Color, float X, float Y, float Width, float Height)
    {
        DrawRect(Color, X * Scale, Y * Scale, Width * Scale, Height * Scale);
    };

    double NearestDistSquared = TNumericLimits<double>::Max();
    const AHW2AICharacter* Nearest = nullptr;
    for (TActorIterator<AHW2AICharacter> It(GetWorld()); It; ++It)
    {
        const double DistanceSquared = FVector::DistSquared2D(Character->GetActorLocation(), It->GetActorLocation());
        if (It->GetController() && DistanceSquared < NearestDistSquared)
        {
            Nearest = *It;
            NearestDistSquared = DistanceSquared;
        }
    }

    Rect(Panel, 16, 16, 270, 66);
    DrawText(bNight ? TEXT("SILENT COURTYARD / NIGHT") : TEXT("SILENT COURTYARD"),
        FLinearColor::White, 28 * Scale, 25 * Scale, GEngine->GetMediumFont(), Scale);
    if (const AHW2AIController* AI = Nearest ? Cast<AHW2AIController>(Nearest->GetController()) : nullptr)
    {
        const EHW2GuardState State = AI->GetGuardState();
        const FLinearColor StateColor = State == EHW2GuardState::Chase ? FLinearColor(1, .34f, .3f)
            : State == EHW2GuardState::Investigate || State == EHW2GuardState::Flee ? Amber : Teal;
        const double Distance = FMath::Sqrt(NearestDistSquared) / 100.0;
        const AHW3Ghost* Ghost = Cast<AHW3Ghost>(Nearest);
        const FString Details = Ghost ? FString::Printf(TEXT("GHOST  %s  |  %.0f HP  |  %.0f m"),
            *AI->GetGuardStateLabel(), Ghost->GetHealth(), Distance) : FString::Printf(TEXT("GUARD  %s  |  %.0f m"),
            *AI->GetGuardStateLabel(), Distance);
        Text(Details, StateColor, 28, 54);
    }
    else if (bNight)
    {
        Text(TEXT("COURTYARD CLEAR"), Teal, 28, 54);
    }

    const float Y = Canvas->ClipY / Scale - (bNight ? 151.0f : 103.0f);
    const auto Meter = [&](const FString& Label, float Fraction, const FLinearColor& Color, float Top)
    {
        Text(Label, FLinearColor::White, 28, Top);
        Rect(FLinearColor(.12f, .17f, .22f), 28, Top + 19, 246, 8);
        Rect(Color, 28, Top + 19, 246 * Fraction, 8);
    };
    Rect(Panel, 16, Y - 10, 270, bNight ? 143 : 95);
    Meter(FString::Printf(TEXT("STAMINA  %.0f%%"), Character->GetStaminaFraction() * 100.0f),
        Character->GetStaminaFraction(), Teal, Y);
    if (bNight)
    {
        const float Fuel = Torch->GetFuelFraction();
        const TCHAR* State = Torch->IsLit() ? TEXT("LIT") : Fuel > 0.0f ? TEXT("OFF") : TEXT("EMPTY");
        Meter(FString::Printf(TEXT("TORCH  %s  |  %.0f%%"), State, Fuel * 100.0f), Fuel, Amber, Y + 37);
        Text(Torch->IsAtBrazier() ? TEXT("F  Toggle torch  /  E  Refill") : TEXT("F  Toggle torch  /  E  Interact"),
            Torch->IsAtBrazier() ? Amber : Muted, 28, Y + 73);
        Text(TEXT("WASD Move  /  Shift Sprint  /  Space Jump"), Muted, 28, Y + 103);
    }
    else
    {
        Text(TEXT("WASD Move  /  Shift Sprint  /  Space Jump"), Muted, 28, Y + 43);
        Text(TEXT("E  Interact"), Muted, 28, Y + 62);
    }
}
