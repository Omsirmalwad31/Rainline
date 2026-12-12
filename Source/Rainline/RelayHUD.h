#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RelayHUD.generated.h"
UCLASS()
class RAINLINE_API ARelayHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    float Unit=1;
    void Type(const FString& S,float X,float Y,float Size,FLinearColor C,bool Big=false);
    void Box(float X,float Y,float W,float H,FLinearColor C);
};
