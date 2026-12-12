#include "RelayPursuer.h"
#include "RelayRunner.h"
#include "RelayFigure.h"
#include "RelayGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"

ARelayPursuer::ARelayPursuer()
{
    PrimaryActorTick.bCanEverTick=false;
    Figure=CreateDefaultSubobject<URelayFigure>(TEXT("Interceptor")); RootComponent=Figure;
}
void ARelayPursuer::ResetTrack(FVector Feet)
{
    SetActorLocationAndRotation(Feet,FRotator::ZeroRotator); Track.Reset(); Next=0; LastSample=Feet;
    Grace=3.7f; Speed=0; SampleClock=1; CloseClock=PoseClock=StepClock=Phase=0; Pose=ETraversal::None; bLow=bAir=false;
    Figure->Guard(.02f,0,0,Pose,false,false); DistanceMetres=16;
}
bool ARelayPursuer::Pursue(ARelayRunner* Target,float Dt)
{
    FVector Feet=Target->GetActorLocation()-FVector(0,0,Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    FVector P=GetActorLocation(); DistanceMetres=FVector::Distance(Feet,P)*.01f;
    // Remember the actual junction selected and the trajectory over its obstacles.
    // Points are distance sampled so standing still never grows the queue.
    SampleClock+=Dt;
    const ETraversal State=Target->Motion()->Action();
    if(SampleClock>.065f && (FVector::DistSquared(Feet,LastSample)>18*18||Track.IsEmpty())) {
        Track.Add({Feet,State,Target->bIsCrouched!=0,Target->Motion()->IsFalling()}); LastSample=Feet; SampleClock=0;
    }
    Grace=FMath::Max(0.f,Grace-Dt);
    const float Desired=Grace>0?305:DistanceMetres>37?1030:DistanceMetres>18?845:630;
    Speed=FMath::FInterpTo(Speed,Desired,Dt,2.2f);
    // A clear, supported line allows an interceptor to cut a close corner.
    // Otherwise it follows the saved track, including the runner's vaults and wall contacts.
    if(DistanceMetres<5 && Next+2<Track.Num() && FMath::Abs(Feet.Z-P.Z)<45 && State==ETraversal::None) {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(InterceptorSight),false,this); Q.AddIgnoredActor(Target);
        FVector Mid=(Feet+P)*.5;
        FHitResult Floor;
        bool Supported=GetWorld()->LineTraceSingleByChannel(Floor,Mid+FVector(0,0,60),Mid-FVector(0,0,60),ECC_Visibility,Q);
        if(Supported && !GetWorld()->SweepTestByChannel(P+FVector(0,0,86),Feet+FVector(0,0,86),FQuat::Identity,
                ECC_Visibility,FCollisionShape::MakeCapsule(26,78),Q)) Next=Track.Num()-1;
    }
    float Budget=Speed*Dt; FVector From=P;
    while(Next<Track.Num() && Budget>0) {
        const auto& Node=Track[Next]; FVector V=Node.Feet-P; float D=V.Size();
        Pose=Node.Act; bLow=Node.Slide; bAir=Node.Air;
        if(D<=Budget) {P=Node.Feet; Budget-=D; ++Next;}
        else {P+=V*(Budget/D); Budget=0;}
    }
    if(Next>128) { Track.RemoveAt(0,Next); Next=0; }
    FVector Delta=P-From;
    SetActorLocation(P);
    if(Delta.SizeSquared2D()>1) SetActorRotation(FMath::RInterpTo(GetActorRotation(),Delta.GetSafeNormal2D().Rotation(),Dt,10));
    float Actual=Delta.Size()/FMath::Max(Dt,.001f); Phase+=Actual*Dt/57.f;
    PoseClock+=Dt; StepClock+=Actual*Dt;
    if(PoseClock>=.025f) {Figure->Guard(PoseClock,Phase,FMath::Clamp(Actual/800.f,0.f,1.f),Pose,bLow,bAir); PoseClock=0;}
    if(StepClock>210) {
        StepClock=0;
        if(DistanceMetres<20) if(auto* G=GetWorld()->GetAuthGameMode<ARelayGameMode>())
            G->GuardFootstep(P);
    }
    DistanceMetres=FVector::Distance(Feet,P)*.01f;
    CloseClock=DistanceMetres<1.2f && Grace<=0?CloseClock+Dt:0;
    return CloseClock>.58f;
}
