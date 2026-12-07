#include "Tests/HW3VerificationSubsystem.h"

#include "AI/HW2AIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "HW1Character.h"
#include "HW3/HW3Brazier.h"
#include "HW3/HW3Ghost.h"
#include "HW3/HW3Torch.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
void Place(ACharacter& Character, const FVector& Position, const FRotator& Rotation)
{
    Character.GetCharacterMovement()->StopMovementImmediately();
    Character.SetActorLocationAndRotation(Position, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void Tap(APlayerController& Controller, const FKey& Key)
{
    Controller.InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Key, IE_Pressed, FPlatformTime::Cycles64()));
    const auto Release = FTimerDelegate::CreateWeakLambda(&Controller, [&Controller, Key]
    {
        Controller.InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Key, IE_Released, FPlatformTime::Cycles64()));
    });
    FTimerHandle Handle;
    Controller.GetWorldTimerManager().SetTimer(Handle, Release, 0.12f, false);
}
}

bool UHW3VerificationSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    const UWorld* World = Cast<UWorld>(Outer);
    return !UE_BUILD_SHIPPING && World && World->IsGameWorld()
        && FParse::Param(FCommandLine::Get(), TEXT("HW3Verify"))
        && Super::ShouldCreateSubsystem(Outer);
}

bool UHW3VerificationSubsystem::Require(bool bCondition, const TCHAR* Message)
{
    UE_LOG(LogTemp, Display, TEXT("HW3 VERIFY: %s: %s"), bCondition ? TEXT("PASS") : TEXT("FAIL"), Message);
    if (!bCondition)
    {
        Finish(false);
    }
    return bCondition;
}

void UHW3VerificationSubsystem::Advance()
{
    ++Phase;
    PhaseTime = 0.0f;
}

void UHW3VerificationSubsystem::Finish(bool bSuccess)
{
    bFinished = true;
    UE_LOG(LogTemp, Display, TEXT("HW3 VERIFY RESULT: %s"), bSuccess ? TEXT("PASS") : TEXT("FAIL"));
    FPlatformMisc::RequestExit(false);
}

void UHW3VerificationSubsystem::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bFinished || !GetWorld()->HasBegunPlay())
    {
        return;
    }
    PhaseTime += DeltaSeconds;
    TotalTime += DeltaSeconds;
    if (TotalTime > 65.0f)
    {
        Require(false, *FString::Printf(TEXT("phase %d timed out"), Phase));
        return;
    }

    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    AHW1Character* Player = PC ? PC->GetPawn<AHW1Character>() : nullptr;
    if (!Player)
    {
        return;
    }
    UHW3Torch* Torch = Player->GetTorch();
    AHW2AIController* AI = Ghost.IsValid() ? Ghost->GetController<AHW2AIController>() : nullptr;
    const FVector NorthBrazier(-570, 2110, 98);

    switch (Phase)
    {
    case 0:
    {
        if (PhaseTime < 2.0f) return;
        int32 GhostCount = 0;
        for (TActorIterator<AHW3Ghost> It(GetWorld()); It; ++It)
        {
            if (!Ghost.IsValid()) Ghost = *It;
            ++GhostCount;
        }
        int32 BrazierCount = 0;
        for (TActorIterator<AHW3Brazier> It(GetWorld()); It; ++It)
        {
            ++BrazierCount;
        }
        if (!Require(GhostCount == 2 && BrazierCount == 3 && Torch->IsAvailable() && Torch->IsAtBrazier()
            && !Torch->IsLit(), TEXT("night map starts next to a brazier with the torch off"))) return;
        const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
        FNavLocation NavPoint;
        if (!Require(Nav && !Nav->ProjectPointToNavigation(NorthBrazier, NavPoint, FVector(35, 35, 200))
            && Nav->ProjectPointToNavigation(NorthBrazier + FVector(475, 0, 0), NavPoint, FVector(35, 35, 200)),
            TEXT("the refuge is excluded from the runtime navigation mesh"))) return;
        Place(*Player, FVector(800, 2480, 98), FRotator::ZeroRotator);
        PC->SetControlRotation(FRotator(-10, -13, 0));
        Place(*Ghost, FVector(1370, 2540, 98), FRotator(0, 180, 0));
        Advance();
        break;
    }
    case 1:
        if (!AI || AI->GetGuardState() != EHW2GuardState::Chase) return;
        if (!Require(Ghost->GetHealth() == 100.0f, TEXT("torch off: visible player is chased without damage"))) return;
        RetreatStart = Ghost->GetActorLocation();
        Tap(*PC, EKeys::F);
        Advance();
        break;
    case 2:
        if (PhaseTime < 0.85f) return;
        if (!Require(Torch->IsLit() && Torch->GetLightRadius() < 950.0f && Torch->GetLightIntensity() > 0.0f
            && Torch->GetLightIntensity() < 15500.0f,
            TEXT("F turns on the light and burning reduces fuel and range"))) return;
        if (!Require(AI && AI->GetGuardState() == EHW2GuardState::Flee
            && Ghost->GetHealth() < 85.0f
            && Ghost->GetActorLocation().X > RetreatStart.X + 85.0f,
            TEXT("lit ghost loses HP and physically retreats through the Behavior Tree"))) return;
        if (FParse::Param(FCommandLine::Get(), TEXT("HW3Capture")))
        {
            FScreenshotRequest::RequestScreenshot(TEXT("HW3-review"), true, false);
        }
        Advance();
        break;
    case 3:
        if (PhaseTime < 0.5f) return;
        Tap(*PC, EKeys::F);
        Advance();
        break;
    case 4:
        if (PhaseTime < .35f || Torch->IsLit() || !AI || AI->GetGuardState() == EHW2GuardState::Flee) return;
        Place(*Player, NorthBrazier, FRotator::ZeroRotator);
        Place(*Ghost, NorthBrazier + FVector(620, 0, 0), FRotator(0, 180, 0));
        RetreatStart = Ghost->GetActorLocation();
        BeforeRefill = Torch->GetFuelFraction();
        Advance();
        break;
    case 5:
    {
        if (AHW3Brazier::FindShelter(*GetWorld(), Ghost->GetActorLocation()))
        {
            Require(false, TEXT("ghost must stay outside the refuge boundary"));
            return;
        }
        if (PhaseTime < .8f) return;
        const bool bRetreated = AI && AI->GetGuardState() == EHW2GuardState::Flee
            && FVector::Dist2D(Ghost->GetActorLocation(), NorthBrazier) > FVector::Dist2D(RetreatStart, NorthBrazier) + 60.0;
        if (!bRetreated && PhaseTime < 3.0f) return;
        if (!Require(bRetreated, TEXT("ghost physically retreats from the refuge with the torch off"))) return;
        if (!Require(!Torch->IsLit() && Torch->GetFuelFraction() == BeforeRefill,
            TEXT("the extinguished torch does not consume fuel"))) return;
        Tap(*PC, EKeys::E);
        Advance();
        break;
    }
    case 6:
        if (PhaseTime < .32f) return;
        if (!Require(Torch->GetFuelFraction() == 1.0f, TEXT("E refills at a brazier through the interaction delegate"))) return;
        Place(*Player, FVector(800, 2540, 98), FRotator::ZeroRotator);
        Place(*Ghost, FVector(1120, 2540, 98), FRotator(0, 180, 0));
        Tap(*PC, EKeys::F);
        Advance();
        break;
    case 7:
        if (Ghost.IsValid())
        {
            if (Ghost->IsDissolving())
            {
                if (auto* Visual = Cast<UMaterialInstanceDynamic>(Ghost->GetMesh()->GetMaterial(0)))
                {
                    bSawDissolve |= Visual->K2_GetScalarParameterValue(TEXT("Dissolve")) > .05f;
                }
            }
            else
            {
                Place(*Player, Ghost->GetActorLocation() - FVector(340, 0, 0), FRotator::ZeroRotator);
            }
            return;
        }
        if (!Require(bSawDissolve, TEXT("zero HP advances the material dissolve before the ghost is destroyed"))) return;
        BeforeRefill = Torch->GetFuelFraction();
        Tap(*PC, EKeys::E);
        Advance();
        break;
    case 8:
        if (PhaseTime < .32f) return;
        if (!Require(Torch->GetFuelFraction() < BeforeRefill, TEXT("E away from a brazier does not refill"))) return;
        Advance();
        break;
    case 9:
        if (Torch->GetFuelFraction() > 0.0f) return;
        if (Require(!Torch->IsLit() && Torch->GetLightIntensity() == 0.0f, TEXT("empty fuel extinguishes the light")))
        {
            Finish(true);
        }
        break;
    }
}
