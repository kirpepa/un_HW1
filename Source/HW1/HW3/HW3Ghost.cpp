#include "HW3/HW3Ghost.h"

#include "AI/HW2AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
const FName HitParameter(TEXT("Hit"));
const FName HealthParameter(TEXT("Health"));
const FName DissolveParameter(TEXT("Dissolve"));
constexpr float DamagePerSecond = 41.0f;
constexpr float DissolveDuration = 1.15f;
}

AHW3Ghost::AHW3Ghost()
{
    PrimaryActorTick.bCanEverTick = true;
    GetMesh()->SetCastShadow(false);
}

void AHW3Ghost::BeginPlay()
{
    Super::BeginPlay();
    Health = MaxHealth;
    if (GhostMaterial && GetMesh()->GetSkinnedAsset())
    {
        GhostVisual = UMaterialInstanceDynamic::Create(GhostMaterial, this);
        for (int32 Index = 0; Index < GetMesh()->GetNumMaterials(); ++Index)
        {
            GetMesh()->SetMaterial(Index, GhostVisual);
        }
    }
}

void AHW3Ghost::ApplyTorchDamage(float DeltaSeconds)
{
    if (IsDissolving())
    {
        return;
    }
    Health = FMath::Max(0.0f, Health - DamagePerSecond * DeltaSeconds);
    HitFlash = 1.0f;
    if (GhostVisual)
    {
        GhostVisual->SetScalarParameterValue(HealthParameter, Health / MaxHealth);
        GhostVisual->SetScalarParameterValue(HitParameter, HitFlash);
    }
    if (IsDissolving())
    {
        if (AHW2AIController* AI = Cast<AHW2AIController>(GetController()))
        {
            AI->SetGuardState(EHW2GuardState::Dissolving);
            AI->GetBrainComponent()->StopLogic(TEXT("Ghost banished"));
            AI->StopMovement();
        }
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        GetCharacterMovement()->DisableMovement();
    }
}

void AHW3Ghost::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (HitFlash > 0.0f)
    {
        HitFlash = FMath::Max(0.0f, HitFlash - DeltaSeconds * 3.8f);
        if (GhostVisual)
        {
            GhostVisual->SetScalarParameterValue(HitParameter, HitFlash);
        }
    }
    if (IsDissolving())
    {
        DissolveTime += DeltaSeconds;
        if (GhostVisual)
        {
            GhostVisual->SetScalarParameterValue(DissolveParameter,
                FMath::Clamp(DissolveTime / DissolveDuration, 0.0f, 1.0f));
        }
        if (DissolveTime >= DissolveDuration)
        {
            Destroy();
        }
    }
}
