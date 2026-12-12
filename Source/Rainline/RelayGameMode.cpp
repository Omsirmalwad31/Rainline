#include "RelayGameMode.h"
#include "RelayDistrict.h"
#include "RelayTerminal.h"
#include "RelayRunner.h"
#include "RelayPursuer.h"
#include "RelayHUD.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/World.h"
#include "Algo/Sort.h"

ARelayGameMode::ARelayGameMode()
{
    PrimaryActorTick.bCanEverTick=true; PrimaryActorTick.bStartWithTickEnabled=true; DefaultPawnClass=ARelayRunner::StaticClass();
    HUDClass=ARelayHUD::StaticClass(); bPauseable=true;
}
void ARelayGameMode::InitGame(const FString& MapName,const FString& Options,FString& Err)
{
    Super::InitGame(MapName,Options,Err);
    for(TActorIterator<ARelayDistrict> It(GetWorld());It;++It){City=*It;break;}
    for(TActorIterator<ARelayTerminal> It(GetWorld());It;++It) Terminals.Add(*It);
   Algo::Sort(Terminals, [](const TObjectPtr<ARelayTerminal>& A,
                         const TObjectPtr<ARelayTerminal>& B) {
    return A->GetActorLocation().X < B->GetActorLocation().X;
});
   
    MissionSection=HasTerminals()?FString(TEXT("Rainline."))+UGameplayStatics::GetCurrentLevelName(this):FString(TEXT("Rainline.Dispatch"));
    if(!City) City=GetWorld()->SpawnActor<ARelayDistrict>();
    for(TActorIterator<APlayerStart> It(GetWorld());It;++It){DispatchStart=*It;break;}
    if(!DispatchStart&&City) DispatchStart=GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(),City->Checkpoint(0),FRotator::ZeroRotator);
}
AActor* ARelayGameMode::ChoosePlayerStart_Implementation(AController* P)
{
    return DispatchStart?DispatchStart.Get():Super::ChoosePlayerStart_Implementation(P);
}
void ARelayGameMode::BeginPlay()
{
    Super::BeginPlay();
    for(const TCHAR* Name : {TEXT("RoofStep"),TEXT("MetalStep"),TEXT("GuardStep"),TEXT("Splash"),TEXT("Wall"),TEXT("Grip"),TEXT("Slide"),TEXT("Land"),TEXT("Impact"),TEXT("Push"),TEXT("Relay"),TEXT("Caught"),TEXT("Finish"),TEXT("Rain"),TEXT("City"),TEXT("Thunder")}) {
        FString Path=FString::Printf(TEXT("/Game/Relay/Audio/%s.%s"),Name,Name);
        if(auto* W=LoadObject<USoundWave>(nullptr,*Path)) Sounds.Add(FName(Name),W);
    }
    if(auto* W=Sounds.Find(TEXT("City"))) CityBed=UGameplayStatics::SpawnSound2D(this,W->Get(),.26f);
    if(auto* W=Sounds.Find(TEXT("Rain"))) RainBed=UGameplayStatics::SpawnSound2D(this,W->Get(),.015f);
    FootstepRange=NewObject<USoundAttenuation>(this);
    FootstepRange->Attenuation.bSpatialize=true;
    FootstepRange->Attenuation.bAttenuate=true;
    FootstepRange->Attenuation.AttenuationShapeExtents=FVector(110);
    FootstepRange->Attenuation.FalloffDistance=2050;
    Guard=GetWorld()->SpawnActor<ARelayPursuer>();
    if(Guard) Guard->ResetTrack({-1420,380,RelayPlan::Roof});
    GConfig->GetFloat(*MissionSection,TEXT("BestSeconds"),Best,GGameUserSettingsIni);
}
void ARelayGameMode::GuardFootstep(FVector At)
{
    if(auto* W=Sounds.Find(TEXT("GuardStep")))
        UGameplayStatics::PlaySoundAtLocation(this,W->Get(),At,FRotator::ZeroRotator,.80f,FMath::FRandRange(.9f,1.02f),0.f,FootstepRange);
}
void ARelayGameMode::PlayCue(FName Name,float Volume,float Pitch)
{
    if(auto* W=Sounds.Find(Name)) UGameplayStatics::PlaySound2D(this,W->Get(),Volume,Pitch);
}
void ARelayGameMode::Place(ARelayRunner* P)
{
    FVector At=City->Checkpoint(Check); P->ResetAt(At);
    FVector Feet=Check==0?FVector(-1420,380,RelayPlan::Roof):FVector(RelayPlan::StartX(Check)+38,At.Y+820,RelayPlan::Roof);
    if(Guard) Guard->ResetTrack(Feet);
}
void ARelayGameMode::StartDispatch()
{
    auto* P=Cast<ARelayRunner>(UGameplayStatics::GetPlayerPawn(this,0)); if(!P||!City) return;
    Check=Falls=0; Elapsed=WeatherTime=0; Splits.Reset(); Phase=EDispatch::Running;
    bHelp=false; Notice=TEXT("DISPATCH LIVE   /   Carry the relay core to North Terminal"); NoticeLife=4.8f;
    NextTerminal=0;
    for(auto& Terminal:Terminals) Terminal->SetOnline(false);
    if(HasTerminals()) {Notice=TEXT("GRID OFFLINE   /   Reach each breaker and press E"); WeatherTime=38;}
    Place(P); PlayCue("Relay",.8f);
}
FString ARelayGameMode::TerminalHint(FVector Position) const
{
    if(!Terminals.IsValidIndex(NextTerminal)) return FString();
    FVector Delta=Terminals[NextTerminal]->GetActorLocation()-Position;
    return FString::Printf(TEXT("Breaker %d/%d    %d m    /    %s"),NextTerminal+1,Terminals.Num(),
        FMath::RoundToInt(Delta.Size2D()/100.), Delta.Size()<260?TEXT("[ E ] Restore power"):
        Delta.X < -200?TEXT("Turn back"):Delta.Y < -180?TEXT("Bear left"):Delta.Y > 180?TEXT("Bear right"):TEXT("Straight ahead"));
}
void ARelayGameMode::UseTerminal(ARelayRunner* Runner)
{
    if(Phase!=EDispatch::Running || !Terminals.IsValidIndex(NextTerminal)) return;
    auto* Terminal=Terminals[NextTerminal].Get();
    if(FVector::Dist(Runner->GetActorLocation(),Terminal->GetActorLocation())>=260) return;
    Terminal->SetOnline(true);
    ++NextTerminal;
    if(NextTerminal==Terminals.Num()) { Deliver(); return; }
    PlayCue("Relay"); Notice=TEXT("Breaker online   /   Next circuit unlocked"); NoticeLife=3;
}
void ARelayGameMode::Recover(const FString& Reason)
{
    if(Phase!=EDispatch::Running) return;
    Phase=EDispatch::Recovering; ++Falls; Elapsed+=8; RecoveryClock=.90f;
    Notice=Reason; NoticeLife=3; PlayCue("Caught",.8f);
}
void ARelayGameMode::Deliver()
{
    Phase=EDispatch::Delivered; Splits.Add(Elapsed); PlayCue("Finish",.9f);
    if(Best<=0 || Elapsed<Best) {
        Best=Elapsed; GConfig->SetFloat(*MissionSection,TEXT("BestSeconds"),Best,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
}
void ARelayGameMode::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* P=Cast<ARelayRunner>(UGameplayStatics::GetPlayerPawn(this,0)); if(!P||!City) return;
    WeatherTime+=Dt;
    // A short dry opening, two rain bands and lulls. Timing continues across checkpoint retries.
    float W=FMath::Fmod(WeatherTime,151.f);
    auto Fade=[](float A,float B,float X){return FMath::SmoothStep(A,B,X);};
    Wet=FMath::Clamp(Fade(12,38,W)*(1-Fade(91,124,W))+.24f*Fade(119,133,W)*(1-Fade(139,151,W)),0.f,1.f);
    City->Weather(Wet,P->GetPawnViewLocation(),WeatherTime);
    if(RainBed) RainBed->SetVolumeMultiplier(.018f+Wet*.53f);
    if(W>=66&&W-Dt<66) PlayCue("Thunder",.44f);
    NoticeLife=FMath::Max(0.f,NoticeLife-Dt);
    if(Phase==EDispatch::Recovering) {
        RecoveryClock-=Dt;
        if(RecoveryClock<=0) { Place(P); Phase=EDispatch::Running; Notice=TEXT("Relay restored   /   +8 s"); NoticeLife=2.7f; }
        return;
    }
    if(Phase!=EDispatch::Running) return;
    Elapsed+=Dt; FVector Pos=P->GetActorLocation();
    if(Pos.Z<RelayPlan::Roof-560) {Recover(TEXT("Missed the roof"));return;}
    const int B=City->BlockAt(Pos.X);
    if((!Terminals.IsValidIndex(NextTerminal) || B<=City->BlockAt(Terminals[NextTerminal]->GetActorLocation().X)) && B==Check+1 && B<RelayPlan::Count && Pos.X<RelayPlan::StartX(B)+RelayPlan::Hub &&
        FMath::Abs(Pos.Y-RelayPlan::Blocks[B].Offset)<1280 && P->Motion()->IsMovingOnGround()) {
        Check=B; if(B%3==0) Splits.Add(Elapsed);
        Notice=FString::Printf(TEXT("RELAY %02d   /   %s"),B+1,City->Sector(B)); NoticeLife=2.8f; PlayCue("Relay",.53f);
    }
    if(!HasTerminals() && Check==RelayPlan::Count-1 && Pos.X>=RelayPlan::GoalX && FMath::Abs(Pos.Y)<805 && P->Motion()->IsMovingOnGround()) { Deliver();return; }
    if(Guard && Guard->Pursue(P,Dt)) Recover(TEXT("Interceptor made contact"));
}
