#include "RelayFigure.h"
#include "Materials/MaterialInterface.h"
namespace {
const FLinearColor Sleeve(.082,.115,.132), Cuff(.027,.036,.042), Leather(.096,.073,.062), Pad(.044,.048,.049), Stitch(.44,.36,.23), Reflect(.72,.84,.76), Visor(.067,.16,.18), Stripe(1,.25,.04);
}
URelayFigure::URelayFigure(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetCollisionEnabled(ECollisionEnabled::NoCollision); SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false); bUseAsyncCooking=false;
}
void URelayFigure::StartPose()
{
    Verts.Reset(); Normals.Reset(); Colors.Reset(); UV.Reset(); if(!bReady) Indices.Reset();
    if(!bReady) {
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Relay/Materials/M_Figure.M_Figure"));
        if(!Mat) Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
        if(Mat) SetMaterial(0,Mat);
    }
}
void URelayFigure::FinishPose()
{
    const TArray<FProcMeshTangent> Empty;
    if(!bReady) { CreateMeshSection_LinearColor(0,Verts,Indices,Normals,UV,Colors,Empty,false,false); bReady=true; }
    else UpdateMeshSection_LinearColor(0,Verts,Normals,UV,Colors,Empty,false);
}
void URelayFigure::Loft(FVector A,FVector B,float RA,float RB,float Aspect,FLinearColor Tint,int Sides)
{
    FVector Axis=(B-A).GetSafeNormal(); if(Axis.IsNearlyZero()) Axis=FVector::ForwardVector;
    FVector U=FVector::CrossProduct(FVector::UpVector,Axis);
    if(!U.Normalize()) U=FVector::RightVector;
    FVector W=FVector::CrossProduct(Axis,U).GetSafeNormal();
    constexpr float T[]={0,.09f,.35f,.77f,.94f,1.f};
    constexpr float Bulge[]={.20f,.83f,1.02f,.99f,.79f,.22f};
    int Base=Verts.Num();
    for(int J=0;J<6;++J) for(int K=0;K<Sides;++K) {
        float Angle=2*PI*K/Sides,C=FMath::Cos(Angle),S=FMath::Sin(Angle);
        float R=FMath::Lerp(RA,RB,T[J])*Bulge[J];
        FVector N=(U*C+W*S/Aspect+Axis*(J==0?-.8:J==5?.8:0.)).GetSafeNormal();
        Verts.Add(FMath::Lerp(A,B,T[J])+(U*C+W*S*Aspect)*R); Normals.Add(N);
        Colors.Add(Tint); UV.Emplace(float(K)/Sides,T[J]);
        if(!bReady && J<5) {
            int I0=Base+J*Sides+K,I1=Base+J*Sides+(K+1)%Sides;
            Indices.Append({I0,I0+Sides,I1,I1,I0+Sides,I1+Sides});
        }
    }
}
void URelayFigure::Glove(FVector P,FVector F,int Side,float Curl)
{
    F=F.GetSafeNormal();
    FVector Across=FVector::CrossProduct(FVector::UpVector,F).GetSafeNormal()*Side;
    FVector Up=FVector::CrossProduct(F,Across).GetSafeNormal()*Side;
    Loft(P-F*2.7,P+F*7,4.6,4.1,.56,Leather);
    Loft(P+Up*1.5,P+F*6.6+Up*1.7,3.8,3.6,.31,Pad);
    for(int J=0;J<4;++J) {
        FVector Base=P+F*(5.5-.25*FMath::Abs(J-1))+Across*((J-1.5)*1.85);
        float Len=(J==3?4.6f:J==1?6.7f:6.05f);
        FVector Knuckle=Base+F*Len*.57-Up*Curl*1.6;
        FVector Tip=Knuckle+F*Len*(.49-.34*Curl)-Up*(.25+Curl*3.3);
        Loft(Base,Knuckle,1.04,.97,.87,Leather,7);
        Loft(Knuckle,Tip,.99,.79,.87,Pad,7);
        Loft(Base+Up*.58,Base+F*1.8+Up*.68,.91,.83,.44,Stitch,7);
    }
    FVector Thumb=P+F*.8-Across*2.7;
    FVector Joint=Thumb+F*1.9-Across*2.55-Up*.8;
    Loft(Thumb,Joint,1.65,1.41,.87,Leather,8);
    Loft(Joint,Joint+F*3.5+Across*(Curl*1.8)-Up*1.5,1.38,.94,.87,Pad,8);
}
void URelayFigure::Arms(float Dt,float Phase,float Pace,ETraversal A,float Progress,float Slide,float Shock,float WallSide,const FVector* Contacts)
{
    StartPose();
    for(int I=0;I<2;++I) {
        int S=I?1:-1; float Wave=FMath::Sin(Phase+(I?PI:0));
        FVector Shoulder(-10,S*18.,-27);
        FVector Target(42+Wave*9*Pace,S*(20+1.7*Wave*Pace),-21+Wave*4.7*Pace+Shock*4);
        float Curl=.83f; FVector Fingers(1,-S*.29,.13);
        if(A==ETraversal::Vault || A==ETraversal::Mantle || A==ETraversal::Hang) {
            float Lift=A==ETraversal::Hang?1.f:FMath::Sin(PI*FMath::Clamp(Progress*.91f+.05f,0.f,1.f));
            Target=FMath::Lerp(Target,FVector(47-I*3,S*15.,A==ETraversal::Vault?-21.:-4.),Lift);
            Fingers={1.,S*.11,-.28}; Curl=A==ETraversal::Hang?.68f:.13f;
        } else if(A==ETraversal::Wall && S*WallSide>0) {
            Target={35.,S*33.,-10.}; Fingers={.45,S*.76,.49}; Curl=.24f;
        } else if(Slide>.01f) {
            Target=FMath::Lerp(Target,FVector(40,S*24.,-14.),Slide); Fingers={1,S*.12,.2}; Curl=.22f;
        }
        if(Contacts && (A!=ETraversal::Wall || S*WallSide>0)) {
            float Hold=(A==ETraversal::Hang||A==ETraversal::Wall)?1.f:
                1.f-FMath::SmoothStep(.30f,.70f,Progress);
            FVector Wrist=Contacts[I]-Fingers.GetSafeNormal()*6;
            Wrist=Shoulder+(Wrist-Shoulder).GetClampedToMaxSize(62.);
            Target=FMath::Lerp(Target,Wrist,Hold);
        }
        FVector& Hand=SmoothedWrist[I]; Hand=FMath::VInterpTo(Hand,Target,Dt,16);
        FVector Aim=(Hand-Shoulder).GetSafeNormal(); double D=FVector::Distance(Hand,Shoulder);
        // Elbow pole points out and down. The wrist remains on target over the whole reach.
        FVector Pole(0,S*.72,-1); Pole=(Pole-Aim*FVector::DotProduct(Pole,Aim)).GetSafeNormal();
        FVector Elbow=(Shoulder+Hand)*.5+Pole*FMath::Sqrt(FMath::Max(8.,32.*32.-D*D*.25));
        Loft(Shoulder,Elbow,7.7,5.9,.94,Sleeve); Loft(Elbow,Hand,6.1,3.9,.86,Sleeve);
        FVector Fore=(Hand-Elbow).GetSafeNormal();
        Loft(Hand-Fore*8,Hand-Fore*3,4.8,4.4,.88,Reflect);
        Loft(Hand-Fore*5,Hand+Fore*.7,4.62,4.25,.84,Cuff);
        Glove(Hand,Fingers,S,Curl);
    }
    FinishPose();
}
void URelayFigure::Guard(float Dt,float Phase,float Pace,ETraversal A,bool Sliding,bool Air)
{
    StartPose();
    const bool Climb=A==ETraversal::Hang||A==ETraversal::Mantle;
    const bool Leap=Air||Climb||A==ETraversal::Vault||A==ETraversal::Wall;
    double H=Sliding?49.:Climb?74.:77.;
    H+=FMath::Abs(FMath::Sin(Phase))*3*Pace;
    FVector Hip(0,0,H),Chest(Sliding?-11:8,0,H+42),Head=Chest+FVector(1,0,22);
    Loft(Hip-FVector(0,0,7),Chest,17,23,.70,Sleeve,14);
    Loft(Chest-FVector(1,0,20),Chest+FVector(0,0,1),21,22,.71,Pad,14);
    Loft(Chest-FVector(0,0,7),Chest-FVector(0,0,3),22,22,.74,Stripe,14);
    Loft(Head-FVector(0,0,13),Head+FVector(0,0,13),12.7,13.1,.89,Pad,14);
    Loft(Head+FVector(8,0,-5),Head+FVector(8,0,6),10.5,10.1,.66,Visor,14);
    Loft(Hip+FVector(-12,0,8),Chest+FVector(-12,0,-3),14,15,.65,Cuff);
    for(int I=0;I<2;++I) {
        int S=I?1:-1; double W=FMath::Sin(Phase+I*PI)*Pace;
        FVector Thigh=Hip+FVector(0,S*10.,0),Knee=Thigh+FVector(Leap?24:Sliding?34:11+W*22,0,-35+FMath::Max(0.,W*11));
        FVector Boot=Knee+FVector(Sliding?28:-11+W*18,0,Sliding?-8:-34+FMath::Max(0.,-W*16));
        Loft(Thigh,Knee,10.5,8.6,.92,Sleeve); Loft(Knee,Boot,8.2,5.2,.9,Cuff);
        Loft(Boot-FVector(5,0,2),Boot+FVector(15,0,-2),6.6,5.7,.72,Pad);
        FVector Shoulder=Chest+FVector(0,S*18.,-3),Elbow=Shoulder+FVector(-5-W*14,S*6.,Climb?7.:-24.);
        FVector Hand=Elbow+FVector(Climb?19:22-W*10,-S*3.,Climb?23:8.);
        Loft(Shoulder,Elbow,8.2,6.4,.87,Sleeve); Loft(Elbow,Hand,6.4,4.3,.9,Sleeve);
        Loft(Hand,Hand+FVector(7,0,4),4.9,4.1,.74,Leather);
    }
    FinishPose();
}
