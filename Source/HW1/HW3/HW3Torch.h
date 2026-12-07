#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "HW3Torch.generated.h"

class AHW3Ghost;
class UMaterialInstanceDynamic;
class UPointLightComponent;

UCLASS(ClassGroup=(Gameplay))
class HW1_API UHW3Torch : public USceneComponent
{
    GENERATED_BODY()

public:
    UHW3Torch();

    void Toggle();
    void Extinguish();
    bool Illuminates(const AHW3Ghost& Ghost) const;

    bool IsAvailable() const { return bAvailable; }
    bool IsLit() const { return bLit; }
    bool IsAtBrazier() const { return bAtBrazier; }
    float GetFuelFraction() const { return Fuel / MaxFuel; }
    float GetLightRadius() const;
    float GetLightIntensity() const;

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

private:
    UFUNCTION()
    void RefillAtBrazier();

    void CreateVisuals();
    void UpdateLight();

    UPROPERTY()
    TObjectPtr<UPointLightComponent> FlameLight;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> EmberMaterial;

    static constexpr float MaxFuel = 100.0f;
    static constexpr float BurnSeconds = 36.0f;
    float Fuel = MaxFuel;
    bool bAvailable = false;
    bool bLit = false;
    bool bAtBrazier = false;
};
