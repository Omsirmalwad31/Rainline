#include "RelayRunner.h"
#include "RelayDistrict.h"
#include "RelayGameMode.h"
#include "RelayFigure.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Controller.h"

ARelayRunner::ARelayRunner(const FObjectInitializer& Init) : Super(Init.SetDefaultSubobjectClass<URelayMovement>(ACharacter::CharacterMovementComponentName))
{
    PrimaryActorTick.bCanEverTick=true; GetCapsuleComponent()->InitCapsuleSize(32,88);
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Eye")); Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation({0,0,66}); Camera->bUsePawnControlRotation=false; Camera->FieldOfView=92;
    Hands=CreateDefaultSubobject<URelayFigure>(TEXT("RunnerGloves")); Hands->SetupAttachment(Camera);
    Hands->SetOnlyOwnerSee(true); Hands->SetCastShadow(false);
    bUseControllerRotationYaw=true; bUseControllerRotationPitch=false; bUseControllerRotationRoll=false;
}
URelayMovement* ARelayRunner::Motion() const {return CastChecked<URelayMovement>(GetCharacterMovement());}
ARelayGameMode* ARelayRunner::Mode() const {return GetWorld()?GetWorld()->GetAuthGameMode<ARelayGameMode>():nullptr;}
bool ARelayRunner::Active() const { const auto* G=Mode(); return G && G->Phase==EDispatch::Running; }
void ARelayRunner::SetupPlayerInputComponent(UInputComponent* I)
{
    Super::SetupPlayerInputComponent(I);
    I->BindAxis("Forward",this,&ARelayRunner::Forward); I->BindAxis("Strafe",this,&ARelayRunner::Strafe);
    I->BindAxis("Yaw",this,&ARelayRunner::Yaw); I->BindAxis("Pitch",this,&ARelayRunner::Pitch);
    I->BindAction("Traverse",IE_Pressed,this,&ARelayRunner::Traverse); I->BindAction("Traverse",IE_Released,this,&ARelayRunner::ReleaseTraverse);
    I->BindAction("Sprint",IE_Pressed,this,&ARelayRunner::Sprint); I->BindAction("Sprint",IE_Released,this,&ARelayRunner::ReleaseSprint);
    I->BindAction("Slide",IE_Pressed,this,&ARelayRunner::Slide); I->BindAction("Slide",IE_Released,this,&ARelayRunner::ReleaseSlide);
    I->BindAction("SwitchMission",IE_Pressed,this,&ARelayRunner::SwitchMission);
    I->BindAction("Use",IE_Pressed,this,&ARelayRunner::Use); I->BindAction("Retry",IE_Pressed,this,&ARelayRunner::Retry);
    I->BindAction("PauseRun",IE_Pressed,this,&ARelayRunner::PauseRun).bExecuteWhenPaused=true;
    I->BindAction("ExitRun",IE_Pressed,this,&ARelayRunner::ExitRun).bExecuteWhenPaused=true;
    I->BindAction("Restart",IE_Pressed,this,&ARelayRunner::RestartDispatchFromInput); I->BindAction("Brief",IE_Pressed,this,&ARelayRunner::Brief);
}
void ARelayRunner::Forward(float V) {ForwardInput=V; if(Active() && Motion()->Action()==ETraversal::None && !Sliding()) AddMovementInput(GetActorForwardVector(),V);}
void ARelayRunner::Strafe(float V) {SideInput=V; if(Active() && Motion()->Action()==ETraversal::None && !Sliding()) AddMovementInput(GetActorRightVector(),V);}
void ARelayRunner::Yaw(float V) {AddControllerYawInput(V*.83f);}
void ARelayRunner::Pitch(float V) {AddControllerPitchInput(V*.79f);}
void ARelayRunner::Sprint(){bSprint=true;}
void ARelayRunner::ReleaseSprint(){bSprint=false;}
void ARelayRunner::Traverse()
{
    if(!Active()) return;
    bTraverseHeld=true;
    auto* M=Motion();
    if(M->Action()==ETraversal::Hang) {M->Climb(); return;}
    if(M->Action()==ETraversal::Wall) {M->Kick(); PickupDelay=.28f; Mode()->PlayCue("Push",.7f); return;}
    if(M->Action()!=ETraversal::None) return;
    if(bIsCrouched) { bSlideHeld=false; SlideTime=0; UnCrouch(); }
    if(ForwardInput>.1f && M->TryLedge(M->IsMovingOnGround())) return;
    if(M->IsMovingOnGround()) { Jump(); Mode()->PlayCue("Push",.72f); }
    else if(!M->TryWall()) GrabGrace=.24f;
}
void ARelayRunner::ReleaseTraverse(){bTraverseHeld=false; StopJumping();}
void ARelayRunner::Slide()
{
    if(!Active()) return;
    if(Motion()->Action()==ETraversal::Hang||Motion()->Action()==ETraversal::Wall) {Motion()->Drop(); PickupDelay=.3f; return;}
    bSlideHeld=true; RollBuffer=GetWorld()->GetTimeSeconds();
    if(Motion()->IsMovingOnGround()) {
        if(Speed()>420 && SlideTime<=0) {
            SlideTime=1.18f; Motion()->Velocity*=1.065; Mode()->PlayCue("Slide",.75f);
        }
        Crouch();
    }
}
void ARelayRunner::ReleaseSlide(){bSlideHeld=false; SlideTime=0; UnCrouch();}
void ARelayRunner::Use()
{
    if(auto* G=Mode()) {
        if(G->Phase==EDispatch::Briefing||G->Phase==EDispatch::Delivered) G->StartDispatch();
        else G->UseTerminal(this);
    }
}
void ARelayRunner::SwitchMission()
{
    auto* G=Mode();
    if(G && (G->Phase==EDispatch::Briefing || G->Phase==EDispatch::Delivered))
        UGameplayStatics::OpenLevel(this,FName(G->HasTerminals()?TEXT("/Game/Relay/Maps/NightDispatch"):TEXT("/Game/Relay/Maps/GridBlackout")));
}
void ARelayRunner::PauseRun()
{
    UGameplayStatics::SetGamePaused(this,!UGameplayStatics::IsGamePaused(this));
}
void ARelayRunner::ExitRun()
{
    if(UGameplayStatics::IsGamePaused(this))
        UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(Controller),EQuitPreference::Quit,false);
}
void ARelayRunner::Retry(){if(Active()) Mode()->Recover(TEXT("Returned to relay"));}
void ARelayRunner::RestartDispatchFromInput(){if(auto* G=Mode()) G->StartDispatch();}
void ARelayRunner::Brief(){if(auto* G=Mode()) G->bHelp=!G->bHelp;}
float ARelayRunner::SurfaceGrip(bool Metal) const
{
    const auto* G=Mode(); return G && G->City?G->City->GripAt(GetActorLocation(),Metal):1.f;
}
void ARelayRunner::ResetAt(FVector P)
{
    bSlideHeld=bTraverseHeld=false; SlideTime=0; UnCrouch(); StopJumping();
    Motion()->ResetTraversal(); SetActorLocationAndRotation(P,FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
    if(Controller) Controller->SetControlRotation(FRotator::ZeroRotator);
    Stamina=100; Impact=Injury=AirTime=MaxDescent=RollTime=0; bOutOfBreath=false;
    PickupDelay=.25f; GrabGrace=0; EyeZ=154; FootPhase=Stride=0; RollBuffer=-10;
}
void ARelayRunner::UpdateGround(float Dt)
{
    auto* M=Motion(); bool Metal=false;
    if(M->CurrentFloor.HitResult.Component.IsValid()) Metal=M->CurrentFloor.HitResult.Component->ComponentHasTag(TEXT("Steel"));
    float G=SurfaceGrip(Metal);
    bool Fast=bSprint && ForwardInput>.25f && !bOutOfBreath && !bIsCrouched;
    if(Stamina<4) bOutOfBreath=true; if(Stamina>28) bOutOfBreath=false;
    float Drain=M->Action()==ETraversal::Wall?-11.f:M->Action()==ETraversal::Hang?-5.f:Fast&&Speed()>650?-1.9f:7.5f;
    Stamina=FMath::Clamp(Stamina+Drain*Dt,0.f,100.f);
    if(Stamina<=0 && M->Action()==ETraversal::Hang) M->Drop();
    Injury=FMath::Max(0.f,Injury-Dt);
    M->MaxAcceleration=(Fast?1270:1530)*G;
    M->MaxWalkSpeed=(Fast?920:595)*(Injury>0?.66f:1.f);
    M->GroundFriction=Sliding()?.28f*G:5.1f*G;
    M->BrakingDecelerationWalking=Sliding()?160*G:1270*G;
    M->MaxWalkSpeedCrouched=Sliding()?1020:300;
    if(SlideTime>0) SlideTime=FMath::Max(0.f,SlideTime-Dt*(.76f+.24f*G));
    if(!bSlideHeld&&bIsCrouched) UnCrouch();
    if(bSlideHeld&&M->IsMovingOnGround()) Crouch();
    if(M->IsFalling()) { AirTime+=Dt; MaxDescent=FMath::Max(MaxDescent,float(-M->Velocity.Z)); }
    PickupDelay=FMath::Max(0.f,PickupDelay-Dt); GrabGrace=FMath::Max(0.f,GrabGrace-Dt);
    if((bTraverseHeld||GrabGrace>0) && ForwardInput>.12f && M->IsFalling() && PickupDelay<=0) {
        if(!M->TryLedge(false)) M->TryWall();
    }
    auto A=M->Action();
    if(A!=LastAction && (A==ETraversal::Hang||A==ETraversal::Vault||A==ETraversal::Mantle||A==ETraversal::Wall)) {
        Mode()->PlayCue(A==ETraversal::Wall?"Wall":"Grip",.75f);
        AirTime=MaxDescent=0;
    }
    LastAction=A;
    if(A==ETraversal::Wall || (M->IsMovingOnGround() && !Sliding())) {
        float StepDistance=bIsCrouched?145:Fast?218:175;
        FootPhase+=Speed()*Dt/StepDistance;
        if(FootPhase>=1) {
            FootPhase=FMath::Fmod(FootPhase,1.f);
            Mode()->PlayCue(A==ETraversal::Wall?"Wall":Metal?"MetalStep":"RoofStep",bIsCrouched?.25f:.52f,FMath::FRandRange(.9f,1.13f));
            if(G<.78) Mode()->PlayCue("Splash",.28f);
        }
    }
}
void ARelayRunner::Landed(const FHitResult& Hit)
{
    // UE calls Landed while the incoming falling velocity is still available.
    const float ImpactSpeed=FMath::Max(MaxDescent,float(FMath::Max(0.,-FVector::DotProduct(GetVelocity(),Hit.ImpactNormal))));
    Super::Landed(Hit);
    if(Active() && AirTime>.09f) {
        const bool Roll=GetWorld()->GetTimeSeconds()-RollBuffer<.38f && Speed()>240;
        const float Load=ImpactSpeed*(Roll?.65f:1.f);
        Impact=FMath::Clamp(Load/1150.f,0.f,1.5f);
        if(Load>1510) Mode()->Recover(TEXT("Hard fall"));
        else {
            Stamina=FMath::Max(0.f,Stamina-FMath::Max(0.f,(Load-600)*.026f));
            if(Load>900) { Injury=FMath::Clamp((Load-850)/170.f,.4f,3.4f); Motion()->Velocity.X*=.78; Motion()->Velocity.Y*=.78; }
            if(Roll) { RollTime=.56f; SlideTime=.65f; Crouch(); }
            Mode()->PlayCue(Roll?"Slide":Load>850?"Impact":"Land",FMath::Clamp(Impact,.38f,1.f));
        }
    }
    AirTime=MaxDescent=0;
}
void ARelayRunner::UpdateView(float Dt)
{
    auto* M=Motion(); float S=Speed(),Pace=FMath::Clamp(S/920.f,0.f,1.f);
    bool Ground=M->IsMovingOnGround()&&Active();
    Stride+=Dt*(Ground?S/58.f:2.1f);
    Impact=FMath::FInterpTo(Impact,0,Dt,5.6f);
    SlidePose=FMath::FInterpTo(SlidePose,bIsCrouched?1.f:0.f,Dt,9);
    float Side=FVector::DotProduct(-M->ContactNormal,GetActorRightVector());
    Lean=FMath::FInterpTo(Lean,M->Action()==ETraversal::Wall?Side*-8:SideInput*Pace*1.3f,Dt,6);
    float Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    // Filter world eye height through crouch transitions without changing the collision capsule.
    float DesiredEye=bIsCrouched?80:154; EyeZ=FMath::FInterpTo(EyeZ,DesiredEye,Dt,12);
    const float Bob=Ground&&!Sliding()?FMath::Sin(Stride*2)*Pace*1.35f:0;
    Camera->SetRelativeLocation({1.5+Impact*1.8,Ground?FMath::Sin(Stride)*Pace:0,EyeZ-Half+Bob-Impact*7});
    Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView,91+Pace*6+(Sliding()?2:0),Dt,4));
    RollTime=FMath::Max(0.f,RollTime-Dt);
    float Tuck=FMath::Sin(PI*RollTime/.56f);
    if(Controller) {
        FRotator View=Controller->GetControlRotation();
        View.Roll=Lean-16*Tuck; View.Pitch-=11*Tuck;
        Camera->SetWorldRotation(View);
    }
    FVector Contacts[2];
    bool HasContacts=M->HandContacts(Contacts[0],Contacts[1]);
    if(HasContacts) for(FVector& Point:Contacts) Point=Hands->GetComponentTransform().InverseTransformPosition(Point);
    Hands->Arms(Dt,Stride,Pace,M->Action(),M->TravelPhase,SlidePose,Impact,Side,HasContacts?Contacts:nullptr);
}
void ARelayRunner::Tick(float Dt)
{
    Super::Tick(Dt); if(Active()) UpdateGround(Dt);
    UpdateView(Dt);
}
FString ARelayRunner::MotionLabel() const
{
    switch(Motion()->Action()) {
        case ETraversal::Vault:return TEXT("VAULT"); case ETraversal::Wall:return TEXT("WALL RUN");
        case ETraversal::Hang:return TEXT("HANG  /  SPACE TO CLIMB"); case ETraversal::Mantle:return TEXT("CLIMB");
        default:break;
    }
    if(Injury>0) return TEXT("RECOVERING"); if(Sliding()) return TEXT("SLIDE"); if(bIsCrouched) return TEXT("CROUCH");
    if(Motion()->IsFalling()) return TEXT("AIRBORNE"); return Speed()>690?TEXT("SPRINT"):Speed()>50?TEXT("RUN"):TEXT("READY");
}
