#include "RelayMovement.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "RelayRunner.h"

URelayMovement::URelayMovement()
{
    GravityScale=1.42f; JumpZVelocity=604; MaxAcceleration=1370; AirControl=.32f;
    MaxStepHeight=35; PerchRadiusThreshold=9; BrakingDecelerationWalking=1350;
    MaxWalkSpeed=610; MaxWalkSpeedCrouched=305; SetCrouchedHalfHeight(48);
    GetNavAgentPropertiesRef().bCanCrouch=true;
}
ETraversal URelayMovement::Action() const
{
    return MovementMode==MOVE_Custom?static_cast<ETraversal>(CustomMovementMode):ETraversal::None;
}
bool URelayMovement::Trace(FHitResult& Hit,FVector From,FVector To) const
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(RelayContact),false,CharacterOwner);
    return GetWorld()->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Q);
}
bool URelayMovement::ClearAt(FVector P) const
{
    const auto* C=CharacterOwner->GetCapsuleComponent();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(RelayClearance),false,CharacterOwner);
    return !GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(C->GetScaledCapsuleRadius()-.5f,C->GetScaledCapsuleHalfHeight()-.5f),Q);
}
void URelayMovement::BeginAction(ETraversal A)
{
    Clock=0; TravelPhase=0; Velocity=FVector::ZeroVector;
    SetMovementMode(MOVE_Custom,static_cast<uint8>(A));
}
void URelayMovement::BeginArc(ETraversal A,FVector Target)
{
    const double Half=CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    Start=UpdatedComponent->GetComponentLocation(); End=Target;
    const double Clearance=FMath::Max(EdgeStand.Z+9.,FMath::Max(Start.Z,End.Z)+6.);
    PeakStart={Start.X,Start.Y,Clearance};
    PeakEnd={End.X,End.Y,Clearance};
    Duration=A==ETraversal::Vault?.49f:.67f;
    // Limit animations that begin above a lip to a shorter pull-up.
    if(A==ETraversal::Mantle && Clearance-Start.Z<Half*.7) Duration=.44f;
    BeginAction(A);
}
bool URelayMovement::TryLedge(bool bGrounded)
{
    if(Action()!=ETraversal::None || CharacterOwner->bIsCrouched || (!bGrounded && Velocity.Z < -970)) return false;
    const FVector P=UpdatedComponent->GetComponentLocation();
    const double Half=CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Radius=CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
    const FVector Fwd=CharacterOwner->GetActorForwardVector().GetSafeNormal2D();
    const FVector Feet=P-FVector(0,0,Half);
    FHitResult Face;
    bool bFound=false;
    for(float H : {54.f,95.f,138.f}) {
        FVector A=Feet+FVector(0,0,H);
        if(Trace(Face,A,A+Fwd*115) && FMath::Abs(Face.ImpactNormal.Z)<.28) { bFound=true; break; }
    }
    if(!bFound || FVector::DotProduct(Fwd,-Face.ImpactNormal)<.57) return false;
    const FVector In=-Face.ImpactNormal.GetSafeNormal2D();
    FVector Probe=Face.ImpactPoint+In*19; Probe.Z=Feet.Z+221;
    FHitResult Top;
    if(!Trace(Top,Probe,Probe-FVector(0,0,211))||Top.ImpactNormal.Z<.74) return false;
    const double H=Top.ImpactPoint.Z-Feet.Z;
    if(H<32||H>214) return false;
    FVector Lip=Face.ImpactPoint; Lip.Z=Top.ImpactPoint.Z;
    EdgeStand=Lip+In*(Radius+6)+FVector(0,0,Half+3);
    EdgeHang=Lip-In*(Radius+5)-FVector(0,0,45);
    ContactNormal=-In;
    ResumeSpeed=FMath::Clamp(float(Velocity.Size2D()),380.f,920.f);
    if(!ClearAt(EdgeStand)) return false;
    if(H<=113) {
        FVector Beyond=Lip+In*149+FVector(0,0,20);
        FHitResult Ground;
        if(Trace(Ground,Beyond,Beyond-FVector(0,0,196)) && Ground.ImpactNormal.Z>.68 &&
            Ground.ImpactPoint.Z<Lip.Z-20) {
            FVector Land=Ground.ImpactPoint+FVector(0,0,Half+3);
            if(ClearAt(Land)) { BeginArc(ETraversal::Vault,Land); return true; }
        }
        BeginArc(ETraversal::Mantle,EdgeStand); return true;
    }
    if(!ClearAt(EdgeHang)) return false;
    Start=P; BeginAction(ETraversal::Hang);
    return true;
}
bool URelayMovement::HandContacts(FVector& Left,FVector& Right) const
{
    const ETraversal A=Action();
    if(A==ETraversal::Wall) {
        FVector P=UpdatedComponent->GetComponentLocation();
        FHitResult Hit;
        if(!Trace(Hit,P,P-ContactNormal*95)) return false;
        Left=Right=Hit.ImpactPoint+ContactNormal*3+WallTangent*34+FVector(0,0,51);
        return true;
    }
    if(A!=ETraversal::Hang && A!=ETraversal::Mantle && A!=ETraversal::Vault) return false;
    const auto* Capsule=CharacterOwner->GetCapsuleComponent();
    const FVector Lip=EdgeStand+ContactNormal*(Capsule->GetScaledCapsuleRadius()+1)
                      -FVector(0,0,Capsule->GetScaledCapsuleHalfHeight());
    FVector Across=FVector::CrossProduct(FVector::UpVector,-ContactNormal).GetSafeNormal();
    Left=Lip-Across*17; Right=Lip+Across*17; return true;
}
void URelayMovement::Climb()
{
    if(Action()==ETraversal::Hang && ClearAt(EdgeStand)) BeginArc(ETraversal::Mantle,EdgeStand);
}
bool URelayMovement::TryWall()
{
    if(!IsFalling()||Velocity.Size2D()<340 || GetWorld()->GetTimeSeconds()-LastWallExit<.30) return false;
    FVector P=UpdatedComponent->GetComponentLocation();
    FVector F=CharacterOwner->GetActorForwardVector(), R=CharacterOwner->GetActorRightVector();
    for(int S:{-1,1}) {
        FHitResult Hit;
        if(!Trace(Hit,P,P+R*S*83)||FMath::Abs(Hit.ImpactNormal.Z)>.20) continue;
        FVector Along=FVector::CrossProduct(FVector::UpVector,Hit.ImpactNormal).GetSafeNormal();
        if(FVector::DotProduct(Along,F)<0) Along=-Along;
        if(FVector::DotProduct(Along,F)<.58) continue;
        ContactNormal=Hit.ImpactNormal; WallTangent=Along;
        ResumeSpeed=FMath::Clamp<float>(Velocity.Size2D(),660,940);
        WallRise=FMath::Clamp<float>(Velocity.Z,-20,145);
        if(auto* Runner=Cast<ARelayRunner>(CharacterOwner)) {
            const bool Steel=Hit.Component.IsValid() && Hit.Component->ComponentHasTag(TEXT("Steel"));
            Grip=Runner->SurfaceGrip(Steel);
        }
        BeginAction(ETraversal::Wall); return true;
    }
    return false;
}
void URelayMovement::Kick()
{
    if(Action()!=ETraversal::Wall) return;
    LastWallExit=GetWorld()->GetTimeSeconds();
    SetMovementMode(MOVE_Falling);
    Velocity=WallTangent*ResumeSpeed+ContactNormal*190+FVector(0,0,475);
}
void URelayMovement::Drop()
{
    if(Action()==ETraversal::Wall) { LastWallExit=GetWorld()->GetTimeSeconds(); Velocity=WallTangent*ResumeSpeed+FVector(0,0,-70); }
    if(Action()!=ETraversal::None) SetMovementMode(MOVE_Falling);
}
void URelayMovement::ResetTraversal()
{
    StopMovementImmediately(); SetMovementMode(MOVE_Falling); Clock=0; LastWallExit=-10; TravelPhase=0;
}
void URelayMovement::PhysCustom(float Dt,int32 Iterations)
{
    ETraversal A=Action(); if(A==ETraversal::None) { Super::PhysCustom(Dt,Iterations); return; }
    if(Dt<MIN_TICK_TIME) return;
    Clock+=Dt;
    FHitResult Hit;
    const FVector P=UpdatedComponent->GetComponentLocation();
    if(A==ETraversal::Wall) {
        FHitResult Wall;
        if(Clock>1.45f*Grip+.28f || !Trace(Wall,P,P-ContactNormal*91) || FMath::Abs(Wall.ImpactNormal.Z)>.24) { Drop(); return; }
        WallRise-=(108+185*(1-Grip))*Dt;
        const float DistanceError=FMath::Clamp(float(Wall.Distance-38),-9.f,35.f);
        Velocity=WallTangent*ResumeSpeed+FVector(0,0,WallRise)-ContactNormal*DistanceError*7;
        SafeMoveUpdatedComponent(Velocity*Dt,UpdatedComponent->GetComponentQuat(),true,Hit);
        if(Hit.IsValidBlockingHit() && Hit.ImpactNormal.Z>.68) { SetMovementMode(MOVE_Walking); return; }
        if(Hit.bBlockingHit && FVector::DotProduct(Hit.ImpactNormal,WallTangent)<-.5) Drop();
        TravelPhase=FMath::Clamp(Clock/1.7f,0.f,1.f); return;
    }
    if(A==ETraversal::Hang) {
        FVector Dest=FMath::Lerp(Start,EdgeHang,FMath::SmoothStep(0.f,1.f,FMath::Clamp(Clock/.15f,0.f,1.f)));
        SafeMoveUpdatedComponent(Dest-P,UpdatedComponent->GetComponentQuat(),true,Hit); return;
    }
    TravelPhase=FMath::Clamp(Clock/Duration,0.f,1.f);
    auto Ease=[](float V){return FMath::SmoothStep(0.f,1.f,FMath::Clamp(V,0.f,1.f));};
    FVector Dest;
    if(TravelPhase<.35f) Dest=FMath::Lerp(Start,PeakStart,Ease(TravelPhase/.35f));
    else if(TravelPhase<.76f) Dest=FMath::Lerp(PeakStart,PeakEnd,Ease((TravelPhase-.35f)/.41f));
    else Dest=FMath::Lerp(PeakEnd,End,Ease((TravelPhase-.76f)/.24f));
    SafeMoveUpdatedComponent(Dest-P,UpdatedComponent->GetComponentQuat(),true,Hit);
    if(Hit.IsValidBlockingHit() && FVector::DistSquared(UpdatedComponent->GetComponentLocation(),Dest)>36) { Drop(); return; }
    if(TravelPhase>=1) {
        SetMovementMode(MOVE_Falling);
        Velocity=-ContactNormal*ResumeSpeed*(A==ETraversal::Vault?.92f:.59f);
    }
}
