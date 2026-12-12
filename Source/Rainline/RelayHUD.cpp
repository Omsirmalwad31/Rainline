#include "RelayHUD.h"
#include "RelayGameMode.h"
#include "RelayRunner.h"
#include "RelayDistrict.h"
#include "RelayPursuer.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
namespace {
const FLinearColor Ink(.016,.028,.038,.93),White(.91,.94,.92,1),Muted(.62,.72,.75,1), Mint(.24,.95,.76,1),Orange(1,.45,.14,1);
FString TimeText(float S) {return FString::Printf(TEXT("%02d:%02d.%01d"),int(S)/60,int(S)%60,int(S*10)%10);}
}
void ARelayHUD::Type(const FString& S,float X,float Y,float Size,FLinearColor C,bool Big)
{
    DrawText(S,C,X*Unit,Y*Unit,Big?GEngine->GetLargeFont():GEngine->GetSmallFont(),Size*Unit,false);
}
void ARelayHUD::Box(float X,float Y,float W,float H,FLinearColor C) { DrawRect(C,X*Unit,Y*Unit,W*Unit,H*Unit); }
void ARelayHUD::DrawHUD()
{
    Super::DrawHUD(); if(!Canvas||!PlayerOwner) return;
    const auto* G=GetWorld()->GetAuthGameMode<ARelayGameMode>(); auto* P=Cast<ARelayRunner>(PlayerOwner->GetPawn());
    if(!G||!P||!G->City) return;
    Unit=FMath::Max(.40f,FMath::Min(Canvas->ClipX/1280.f,Canvas->ClipY/720.f));
    float W=Canvas->ClipX/Unit,H=Canvas->ClipY/Unit;
    if(UGameplayStatics::IsGamePaused(this)) {
        float X=W*.5f-202,Y=H*.5f-70;
        Box(X,Y,404,140,Ink); Box(X,Y,404,4,Mint);
        Type(TEXT("DISPATCH PAUSED"),X+26,Y+22,1.18,White,true);
        Type(TEXT("[ P ]  Resume       [ Q ]  Quit game"),X+28,Y+90,1.14,Mint);
        return;
    }
    if(G->Phase==EDispatch::Briefing||G->Phase==EDispatch::Delivered) {
        bool Done=G->Phase==EDispatch::Delivered;
        float X=48,Y=H*.5f-220;
        Box(X,Y,585,438,Ink); Box(X,Y,585,4,Done?Mint:Orange);
        Type(G->HasTerminals()?TEXT("NORTHLINE MAINTENANCE    /    CIRCUIT RESPONSE"):TEXT("NORTHLINE COURIER     /     FIELD DISPATCH  07"),X+30,Y+25,1.05,Mint);
        Type(G->HasTerminals()?(Done?TEXT("GRID ONLINE"):TEXT("GRID BLACKOUT")):(Done?TEXT("CORE DELIVERED"):TEXT("RAINLINE")),X+28,Y+55,2.0,White,true);
        Type(G->HasTerminals()?TEXT("EMERGENCY POWER  /  BREAKER RUN"):Done?TEXT("NORTH TERMINAL  /  PROOF OF DELIVERY"):TEXT("NIGHT DISPATCH  /  ROOFTOP PURSUIT"),X+31,Y+121,1.16,Orange);
        Box(X+30,Y+157,525,1,Muted);
        if(Done) {
            Type(TEXT("Dispatch time     ")+TimeText(G->Elapsed),X+30,Y+177,1.25,White);
            Type(TEXT("Personal best     ")+TimeText(G->Best),X+30,Y+207,1.16,Mint);
            Type(FString::Printf(TEXT("Checkpoint recoveries   %d%s"),G->Falls,G->HasTerminals()?TEXT(""):TEXT("     /     Par   05:00")),X+30,Y+240,1,Muted);
            for(int I=0;I<G->Splits.Num()&&I<6;++I) {
                float Prev=I?G->Splits[I-1]:0;
                Type(FString::Printf(TEXT("%02d  %s"),I+1,*TimeText(G->Splits[I]-Prev)),X+30+(I%3)*173,Y+282+(I/3)*24,1,White);
            }
        } else {
            Type(G->HasTerminals()?TEXT("Restore the rooftop breakers in sequence. Press E beside each."):TEXT("Carry the relay core across six districts to North Terminal."),X+30,Y+178,1,White);
            Type(TEXT("An interceptor follows your route. Keep moving."),X+30,Y+203,1,Muted);
            Type(TEXT("AMBER   Upper roofs / gaps and wall runs"),X+30,Y+246,1.1,Orange);
            Type(TEXT("MINT       Service decks / vaults, ducts and climbs"),X+30,Y+273,1.1,Mint);
            Type(TEXT("WASD move     Shift sprint     Space traverse     Ctrl slide"),X+30,Y+319,1,White);
        }
        Type(G->HasTerminals()?TEXT("[ N ]   Switch to Night Dispatch"):TEXT("[ N ]   Switch to Grid Blackout"),X+30,Y+344,1,Mint);
        Box(X+30,Y+370,525,40,Done?Mint:Orange);
        Type(Done?TEXT("[ E ]   RUN ANOTHER DISPATCH"):TEXT("[ E ]   START DISPATCH"),X+46,Y+381,1.09,Ink);
        return;
    }
    float X=26;
    Box(X,24,327,72,Ink); Box(X,24,4,72,Mint);
    Type(FString::Printf(TEXT("%s    /    SECTOR %02d"),G->HasTerminals()?TEXT("GRID BLACKOUT"):TEXT("DISPATCH 07"),G->Check/3+1),X+15,32,.95,Mint);
    Type(G->City->Sector(G->Check),X+15,52,.93,White,true);
    Box(W-236,24,210,72,Ink); Type(G->HasTerminals()?TEXT("RESPONSE TIME"):TEXT("RUN TIME     /     PAR 05:00"),W-223,32,.9,Muted);
    Type(TimeText(G->Elapsed),W-223,52,.95,White,true);
    Box(X,H-91,350,65,Ink);
    Type(FString::Printf(TEXT("%02d KM/H    /    %s"),FMath::RoundToInt(P->Speed()*.036f),*P->MotionLabel()),X+12,H-81,1.03,White);
    Type(TEXT("STAMINA"),X+12,H-52,.8,Muted); Box(X+85,H-47,245,5,FLinearColor(.13,.17,.18,1)); Box(X+85,H-47,2.45*P->Stamina,5,Mint);
    Box(W-277,H-91,251,65,Ink);
    float Distance=G->Guard?G->Guard->DistanceMetres:0;
    Type(FString::Printf(TEXT("INTERCEPTOR   %02d m"),FMath::RoundToInt(Distance)),W-264,H-80,1.0,Distance<10?Orange:White);
    Type(G->HasTerminals()?FString::Printf(TEXT("%d / %d BREAKERS ONLINE"),G->NextTerminal,G->Terminals.Num()):FString::Printf(TEXT("%s     /     %d m TO GATE"),G->Wet>.35?TEXT("RAIN"):TEXT("DAMP"),FMath::Max(0,FMath::RoundToInt(float((RelayPlan::GoalX-P->GetActorLocation().X)/100.)))),W-264,H-53,.88,Muted);
    Box(W*.5f-1,H*.5f-1,2,2,White);
    if(G->NoticeLife>0 || G->Phase==EDispatch::Recovering) {
        Box(W*.5f-260,28,520,34,Ink); Type(G->Notice,W*.5f-245,37,.99,Orange);
    }
    FString Hint=G->HasTerminals()?G->TerminalHint(P->GetActorLocation()):G->City->Hint(P->GetActorLocation());
    if(!Hint.IsEmpty()) {Box(W*.5f-267,H-148,534,34,Ink); Type(Hint,W*.5f-252,H-139,.97,White);}
    Type(TEXT("H  /  CONTROLS      P  /  PAUSE"),W*.5f-97,H-45,.82,Muted);
    if(G->bHelp) {
        Box(X,115,476,204,Ink); Type(TEXT("RUNNER CONTROLS"),X+15,131,1.13,Mint);
        const TCHAR* Lines[]={TEXT("WASD move   /   Mouse look   /   Shift sprint"),TEXT("Space jump or vault; hold near a ledge to catch"),TEXT("While hanging: Space climb / Ctrl drop"),TEXT("Hold Space beside a wall; tap again to kick off"),TEXT("Hold Ctrl or C to slide. Tap just before impact to roll."),TEXT("R recover (+8 s)   /   T restart   /   H close")};
        for(int I=0;I<6;++I) Type(Lines[I],X+15,160+I*24,.98,White);
    }
}
