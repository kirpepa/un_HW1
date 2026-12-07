#include "HW3/HW3Brazier.h"

#include "AI/Navigation/NavigationRelevantData.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "NavAreas/NavArea_Null.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FVector RefugeExtent(AHW3Brazier::SafeHalfWidth, AHW3Brazier::SafeHalfWidth, 340);
const FVector RefugeLift(0, 0, 120);
}

UHW3RefugeNavigation::UHW3RefugeNavigation()
{
    ForceNavigationRelevancy(true);
}

void UHW3RefugeNavigation::CalcAndCacheBounds() const
{
    const FVector Center = GetOwner()->GetActorLocation() + RefugeLift;
    Bounds = FBox(Center - RefugeExtent, Center + RefugeExtent);
    bBoundsInitialized = true;
}

void UHW3RefugeNavigation::GetNavigationData(FNavigationRelevantData& Data) const
{
    const FTransform Transform(GetOwner()->GetActorLocation() + RefugeLift);
    Data.Modifiers.Add(FAreaNavModifier(RefugeExtent, Transform, UNavArea_Null::StaticClass()));
}

AHW3Brazier::AHW3Brazier()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("BrazierRoot"));
    RefugeNavigation = CreateDefaultSubobject<UHW3RefugeNavigation>(TEXT("RefugeNavigation"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Metal(TEXT("/Game/HW2/Materials/M_CoverSlate.M_CoverSlate"));

    const auto AddPiece = [this](const TCHAR* Name, UStaticMesh* Mesh, UMaterialInterface* Material,
        const FVector& Position, const FVector& Scale)
    {
        UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        if (!Material)
        {
            FirePieces.Add(Piece);
        }
        Piece->SetupAttachment(RootComponent);
        Piece->SetStaticMesh(Mesh);
        Piece->SetMaterial(0, Material);
        Piece->SetRelativeLocation(Position);
        Piece->SetRelativeScale3D(Scale);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCastShadow(false);
    };

    AddPiece(TEXT("Base"), Cylinder.Object, Metal.Object, FVector(0, 0, 7), FVector(0.85, 0.85, 0.14));
    AddPiece(TEXT("Stand"), Cylinder.Object, Metal.Object, FVector(0, 0, 38), FVector(0.27, 0.27, 0.62));
    AddPiece(TEXT("Bowl"), Cylinder.Object, Metal.Object, FVector(0, 0, 69), FVector(0.83, 0.83, 0.25));
    AddPiece(TEXT("Fire"), Sphere.Object, nullptr, FVector(0, 0, 90), FVector(0.43, 0.43, 0.54));

    const FVector LongEdge(2.0f * SafeHalfWidth / 100.0f, 0.045, 0.025);
    const FVector ShortEdge(0.045, 2.0f * SafeHalfWidth / 100.0f, 0.025);
    AddPiece(TEXT("SafeNorth"), Cube.Object, nullptr, FVector(0, SafeHalfWidth, 2), LongEdge);
    AddPiece(TEXT("SafeSouth"), Cube.Object, nullptr, FVector(0, -SafeHalfWidth, 2), LongEdge);
    AddPiece(TEXT("SafeEast"), Cube.Object, nullptr, FVector(SafeHalfWidth, 0, 2), ShortEdge);
    AddPiece(TEXT("SafeWest"), Cube.Object, nullptr, FVector(-SafeHalfWidth, 0, 2), ShortEdge);

    FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BrazierPointLight"));
    FireLight->SetupAttachment(RootComponent);
    FireLight->SetRelativeLocation(FVector(0, 0, 122));
    FireLight->SetMobility(EComponentMobility::Movable);
    FireLight->SetLightColor(FLinearColor(1.0, 0.48, 0.19));
    FireLight->SetIntensity(24000.0f);
    FireLight->SetAttenuationRadius(820.0f);
    FireLight->SourceRadius = 22.0f;
}

void AHW3Brazier::SetFireMaterial(UMaterialInterface* Material)
{
    for (UStaticMeshComponent* Piece : FirePieces)
    {
        Piece->SetMaterial(0, Material);
    }
}

const AHW3Brazier* AHW3Brazier::FindShelter(const UWorld& World, const FVector& Position)
{
    for (TActorIterator<AHW3Brazier> It(&World); It; ++It)
    {
        const FVector Offset = Position - It->GetActorLocation();
        if (FMath::Abs(Offset.X) <= SafeHalfWidth && FMath::Abs(Offset.Y) <= SafeHalfWidth
            && FMath::Abs(Offset.Z) <= 460.0f)
        {
            return *It;
        }
    }
    return nullptr;
}
