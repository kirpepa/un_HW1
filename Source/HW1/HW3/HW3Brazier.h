#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NavRelevantComponent.h"
#include "HW3Brazier.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class UHW3RefugeNavigation : public UNavRelevantComponent
{
    GENERATED_BODY()

public:
    UHW3RefugeNavigation();
    virtual void CalcAndCacheBounds() const override;
    virtual void GetNavigationData(FNavigationRelevantData& Data) const override;
};

/** The lit square and the NavArea_Null modifier share the same dimensions. */
UCLASS()
class HW1_API AHW3Brazier : public AActor
{
    GENERATED_BODY()

public:
    AHW3Brazier();

    void SetFireMaterial(UMaterialInterface* Material);
    UHW3RefugeNavigation* GetRefugeNavigation() const { return RefugeNavigation; }

    static const AHW3Brazier* FindShelter(const UWorld& World, const FVector& Position);

    static constexpr float SafeHalfWidth = 290.0f;
    static constexpr float RefillDistance = 205.0f;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UHW3RefugeNavigation> RefugeNavigation;

    UPROPERTY()
    TObjectPtr<UPointLightComponent> FireLight;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> FirePieces;
};
