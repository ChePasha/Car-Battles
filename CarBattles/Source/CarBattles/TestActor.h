#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TestActor.generated.h"

UCLASS()
class CARBATTLES_API ATestActor : public AActor
{
    GENERATED_BODY()

public:
    ATestActor();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
};