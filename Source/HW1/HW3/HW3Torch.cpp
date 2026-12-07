#include "HW3/HW3Torch.h"

#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "HW1Character.h"
#include "HW3/HW3Brazier.h"
#include "HW3/HW3Ghost.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
const FName NightMapTag(TEXT("HW3Night"));
const FName TorchHand(TEXT("hand_r"));
const FName GlowParameter(TEXT("Glow"));
}

UHW3Torch::UHW3Torch()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UHW3Torch::BeginPlay()
{
    Super::BeginPlay();
    AHW1Character* Character = CastChecked<AHW1Character>(GetOwner());
    bAvailable = GetWorld()->GetWorldSettings()->ActorHasTag(NightMapTag);
    SetComponentTickEnabled(bAvailable);
    if (bAvailable)
    {
        USkeletalMeshComponent* Mesh = Character->GetMesh();
        if (Mesh->DoesSocketExist(TorchHand))
        {
            AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TorchHand);
            SetUsingAbsoluteRotation(true);
            SetWorldRotation(FRotator::ZeroRotator);
        }
        CreateVisuals();
        Character->OnInteraction.AddUniqueDynamic(this, &UHW3Torch::RefillAtBrazier);
        UpdateLight();
    }
}

void UHW3Torch::CreateVisuals()
{
    UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UMaterialInterface* Metal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HW2/Materials/M_CoverSlate.M_CoverSlate"));
    UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HW3/Materials/M_FireGlow.M_FireGlow"));

    const auto AddPiece = [this](const TCHAR* Name, UStaticMesh* Mesh, UMaterialInterface* Material,
        const FVector& Position, const FVector& Scale)
    {
        UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(GetOwner(), Name);
        Piece->SetupAttachment(this);
        Piece->SetRelativeLocation(Position);
        Piece->SetRelativeScale3D(Scale);
        Piece->SetStaticMesh(Mesh);
        Piece->SetMaterial(0, Material);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCastShadow(false);
        Piece->RegisterComponent();
        return Piece;
    };
    AddPiece(TEXT("TorchHandle"), Cylinder, Metal, FVector::ZeroVector, FVector(0.055, 0.055, 0.37));
    AddPiece(TEXT("TorchCollar"), Cylinder, Metal, FVector(0, 0, 15), FVector(0.105, 0.105, 0.10));
    UStaticMeshComponent* Ember = AddPiece(TEXT("TorchEmber"), Sphere, Glow, FVector(0, 0, 25), FVector(0.09, 0.09, 0.17));
    EmberMaterial = Ember->CreateDynamicMaterialInstance(0);

    FlameLight = NewObject<UPointLightComponent>(GetOwner(), TEXT("TorchPointLight"));
    FlameLight->SetupAttachment(this);
    FlameLight->SetRelativeLocation(FVector(0, 0, 32));
    FlameLight->SetMobility(EComponentMobility::Movable);
    FlameLight->SetLightColor(FLinearColor(1.0, 0.50, 0.21));
    FlameLight->SetIntensity(0.0f);
    FlameLight->bUseInverseSquaredFalloff = true;
    FlameLight->SourceRadius = 9.0f;
    FlameLight->RegisterComponent();
}

void UHW3Torch::Toggle()
{
    if (bAvailable && Fuel > 0.0f)
    {
        bLit = !bLit;
        UpdateLight();
    }
}

void UHW3Torch::Extinguish()
{
    bLit = false;
    UpdateLight();
}

float UHW3Torch::GetLightRadius() const
{
    return FlameLight ? FlameLight->AttenuationRadius : 0.0f;
}

float UHW3Torch::GetLightIntensity() const
{
    return FlameLight ? FlameLight->Intensity : 0.0f;
}

void UHW3Torch::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    const AHW3Brazier* Brazier = AHW3Brazier::FindShelter(*GetWorld(), GetOwner()->GetActorLocation());
    bAtBrazier = Brazier && FVector::Dist2D(Brazier->GetActorLocation(),
        GetOwner()->GetActorLocation()) <= AHW3Brazier::RefillDistance;
    if (bLit)
    {
        Fuel = FMath::Max(0.0f, Fuel - MaxFuel * DeltaTime / BurnSeconds);
        bLit = Fuel > 0.0f;
        UpdateLight();
    }
}

void UHW3Torch::UpdateLight()
{
    if (!FlameLight)
    {
        return;
    }
    const float Fraction = GetFuelFraction();
    FlameLight->SetAttenuationRadius(FMath::Lerp(390.0f, 950.0f, Fraction));
    FlameLight->SetIntensity(bLit ? FMath::Lerp(2800.0f, 15500.0f, Fraction) : 0.0f);
    if (EmberMaterial)
    {
        EmberMaterial->SetScalarParameterValue(GlowParameter, bLit ? FMath::Lerp(1.1f, 8.0f, Fraction) : 0.015f);
    }
}

bool UHW3Torch::Illuminates(const AHW3Ghost& Ghost) const
{
    if (!bLit)
    {
        return false;
    }
    const FVector Origin = FlameLight->GetComponentLocation();
    const FVector Target = Ghost.GetActorLocation() + FVector(0, 0, 26);
    if (FVector::DistSquared(Origin, Target) > FMath::Square(GetLightRadius()))
    {
        return false;
    }
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TorchOcclusion), false, GetOwner());
    Query.AddIgnoredActor(&Ghost);
    return !GetWorld()->LineTraceTestByChannel(Origin, Target, ECC_Visibility, Query);
}

void UHW3Torch::RefillAtBrazier()
{
    const FVector Position = GetOwner()->GetActorLocation();
    const AHW3Brazier* Brazier = AHW3Brazier::FindShelter(*GetWorld(), Position);
    if (Brazier && FVector::Dist2D(Brazier->GetActorLocation(), Position) <= AHW3Brazier::RefillDistance)
    {
        Fuel = MaxFuel;
        UpdateLight();
    }
}
