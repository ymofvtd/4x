#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "BuildSteppeCommandlet.generated.h"

UCLASS()
class UBuildSteppeCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UBuildSteppeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
