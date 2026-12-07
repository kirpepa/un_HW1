#pragma once

#include "CoreMinimal.h"
#include "AI/HW2AICharacter.h"
#include "HW3Ghost.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;

UCLASS()
class HW1_API AHW3Ghost : public AHW2AICharacter
{
    GENERATED_BODY()

public:
    AHW3Ghost();
    virtual void Tick(float DeltaSeconds) override;
    void ApplyTorchDamage(float DeltaSeconds);

    float GetHealth() const { return Health; }
    bool IsDissolving() const { return Health <= 0.0f; }

    UPROPERTY(EditAnywhere, Category="Ghost")
    TObjectPtr<UMaterialInterface> GhostMaterial;

    UPROPERTY(EditAnywhere, Category="Ghost", meta=(ClampMin="1"))
    float MaxHealth = 100.0f;

    UPROPERTY(EditAnywhere, Category="Ghost", meta=(ClampMin="1"))
    float FleeSpeed = 300.0f;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> GhostVisual;

    float Health = 100.0f;
    float HitFlash = 0.0f;
    float DissolveTime = 0.0f;
};
