#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "HW3VerificationSubsystem.generated.h"

class AHW3Ghost;

UCLASS()
class UHW3VerificationSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Tick(float DeltaSeconds) override;
    virtual TStatId GetStatId() const override
    {
        RETURN_QUICK_DECLARE_CYCLE_STAT(UHW3VerificationSubsystem, STATGROUP_Tickables);
    }

private:
    bool Require(bool bCondition, const TCHAR* Message);
    void Advance();
    void Finish(bool bSuccess);

    TWeakObjectPtr<AHW3Ghost> Ghost;
    FVector RetreatStart = FVector::ZeroVector;
    float BeforeRefill = 1.0f;
    float PhaseTime = 0.0f;
    float TotalTime = 0.0f;
    int32 Phase = 0;
    bool bSawDissolve = false;
    bool bFinished = false;
};
