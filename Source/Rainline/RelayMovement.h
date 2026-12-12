#pragma once
#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "RelayMovement.generated.h"

enum class ETraversal : uint8 { None, Wall, Hang, Mantle, Vault };

UCLASS()
class RAINLINE_API URelayMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    URelayMovement();
    bool TryLedge(bool bGrounded);
    bool TryWall();
    bool HandContacts(FVector& Left,FVector& Right) const;
    void Climb();
    void Kick();
    void Drop();
    void ResetTraversal();
    ETraversal Action() const;
    FVector ContactNormal = FVector::ZeroVector;
    float Grip = 1, TravelPhase = 0;
    float ResumeSpeed = 0;
    virtual void PhysCustom(float Dt,int32 Iterations) override;
private:
    bool Trace(FHitResult& Hit,FVector From,FVector To) const;
    bool ClearAt(FVector Center) const;
    void BeginAction(ETraversal State);
    void BeginArc(ETraversal State,FVector Target);
    FVector EdgeHang, EdgeStand, Start, PeakStart, PeakEnd, End, WallTangent;
    float Clock=0, Duration=0, WallRise=0, LastWallExit=-10;
};
