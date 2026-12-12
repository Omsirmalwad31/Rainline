#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RelayTerminal.generated.h"

class UTextRenderComponent;

UCLASS()
class RAINLINE_API ARelayTerminal : public AActor
{
    GENERATED_BODY()
public:
    ARelayTerminal();
    void SetOnline(bool bOnline);
private:
    UPROPERTY() TObjectPtr<UTextRenderComponent> Display;
};
