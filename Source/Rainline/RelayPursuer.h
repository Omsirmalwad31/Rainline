#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RelayMovement.h"
#include "RelayPursuer.generated.h"
class URelayFigure;
class ARelayRunner;
struct FRelayTrackPoint { FVector Feet; ETraversal Act; bool Slide; bool Air; };
UCLASS()
class RAINLINE_API ARelayPursuer : public AActor
{
    GENERATED_BODY()
public:
    ARelayPursuer();
    void ResetTrack(FVector Feet);
    bool Pursue(ARelayRunner* Target,float Dt);
    float DistanceMetres=20;
private:
    UPROPERTY() TObjectPtr<URelayFigure> Figure;
    TArray<FRelayTrackPoint> Track;
    int32 Next=0;
    FVector LastSample=FVector::ZeroVector;
    float Speed=0, Phase=0, SampleClock=0, CloseClock=0, Grace=0, PoseClock=0, StepClock=0;
    ETraversal Pose=ETraversal::None;
    bool bLow=false, bAir=false;
};
