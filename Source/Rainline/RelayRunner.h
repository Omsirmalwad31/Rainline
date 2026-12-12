#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RelayMovement.h"
#include "RelayRunner.generated.h"
class UCameraComponent;
class URelayFigure;
class ARelayGameMode;
UCLASS()
class RAINLINE_API ARelayRunner : public ACharacter
{
    GENERATED_BODY()
public:
    ARelayRunner(const FObjectInitializer& Init);
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Tick(float Dt) override;
    virtual void Landed(const FHitResult& Hit) override;
    void ResetAt(FVector P);
    float SurfaceGrip(bool Metal) const;
    URelayMovement* Motion() const;
    FString MotionLabel() const;
    bool Sliding() const { return SlideTime>0 && bIsCrouched; }
    float Stamina=100;
    float Impact=0;
    float Speed() const { return GetVelocity().Size2D(); }
private:
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<URelayFigure> Hands;
    float ForwardInput=0,SideInput=0,SlideTime=0,RollBuffer=-10,Stride=0,FootPhase=0,Injury=0;
    float EyeZ=154,Lean=0,SlidePose=0,PickupDelay=0,RollTime=0,AirTime=0,MaxDescent=0,GrabGrace=0;
    bool bSprint=false,bSlideHeld=false,bTraverseHeld=false,bOutOfBreath=false;
    ETraversal LastAction=ETraversal::None;
    ARelayGameMode* Mode() const;
    bool Active() const;
    void Forward(float V); void Strafe(float V); void Yaw(float V); void Pitch(float V);
    void Traverse(); void ReleaseTraverse(); void Sprint(); void ReleaseSprint();
    void Slide(); void ReleaseSlide(); void Use(); void SwitchMission(); void Retry(); void RestartDispatchFromInput(); void Brief(); void PauseRun(); void ExitRun();
    void UpdateGround(float Dt); void UpdateView(float Dt);
};
