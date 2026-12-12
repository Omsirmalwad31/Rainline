#include "RelayDistrict.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Math/RandomStream.h"
#include "Components/TextRenderComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace {
using F = EFinish;
using B = EForm;
const TCHAR* Names[] = {TEXT("Roof"),TEXT("Concrete"),TEXT("Steel"),TEXT("Glass"),TEXT("Window"),TEXT("Dark"),TEXT("Orange"),TEXT("Teal"),TEXT("Lamp"),TEXT("Wood"),TEXT("Leaf"),TEXT("White"),TEXT("Red")};
const FLinearColor Tints[] = {{.19,.22,.24},{.56,.53,.48},{.46,.53,.55},{.09,.17,.23},{.67,.75,.75},{.075,.095,.11},{1,.29,.055},{.06,.91,.72},{1,.76,.45},{.48,.30,.16},{.11,.24,.16},{.79,.84,.80},{.94,.061,.045}};
constexpr float ClearSunLux = 5.f;
constexpr float RainSunLux = 2.f;
constexpr float LightningLux = 2.5f;
const TCHAR* Districts[] = {TEXT("Signal Yard"),TEXT("Foundry Row"),TEXT("Lantern Court"),TEXT("Switchworks"),TEXT("Glass Exchange"),TEXT("North Terminal")};
const FColor WayfindingAmber(255,168,76), WayfindingMint(110,255,212);
}
ARelayDistrict::ARelayDistrict()
{
    PrimaryActorTick.bCanEverTick=false;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("CityOrigin"));
    RootComponent->SetMobility(EComponentMobility::Static);
    Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("LastLight"));
    Sun->SetupAttachment(RootComponent); Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-19,-66,0)); Sun->SetIntensity(ClearSunLux);
    Sun->SetLightColor(FLinearColor(1,.78,.60)); Sun->SetAtmosphereSunLight(true);
    auto* Sky=CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("HarbourHaze")); Sky->SetupAttachment(RootComponent);
    auto* Fill=CreateDefaultSubobject<USkyLightComponent>(TEXT("CloudFill"));
    Fill->SetupAttachment(RootComponent); Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRealTimeCapture(true); Fill->SetIntensity(1.f);
    Fog=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("RainFog"));
    Fog->SetupAttachment(RootComponent); Fog->SetMobility(EComponentMobility::Movable); Fog->SetFogDensity(.019f); Fog->SetFogHeightFalloff(.1f);
    Fog->SetFogInscatteringColor(FLinearColor(.29,.36,.43));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Tube(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    Forms={Box.Object,Tube.Object,Ball.Object,Cone.Object};
}
UMaterialInstanceDynamic* ARelayDistrict::Surface(EFinish Style)
{
    int32 K=int32(Style);
    if(auto* M=Paint.Find(K)) return M->Get();
    const TCHAR* Family=Style==F::Roof?TEXT("Roof"):Style==F::Concrete?TEXT("Concrete"):Style==F::Window?TEXT("Window"):Style==F::Wood?TEXT("Wood"):Style==F::Steel?TEXT("Metal"):TEXT("Paint");
    FString Path=FString::Printf(TEXT("/Game/Relay/Materials/M_%s.M_%s"),Family,Family);
    auto* Base=LoadObject<UMaterialInterface>(nullptr,*Path);
    if(!Base) Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Base) return nullptr;
    auto* M=UMaterialInstanceDynamic::Create(Base,this); Paint.Add(K,M);
    M->SetVectorParameterValue(TEXT("Color"),Tints[K]);
    M->SetScalarParameterValue(TEXT("Glow"),Style==F::Lamp?7.f:Style==F::Window?.75f:Style==F::Teal||Style==F::Orange?.44f:.0f);
    M->SetScalarParameterValue(TEXT("Rough"),Style==F::Glass?.17f:Style==F::Steel?.39f:.77f);
    M->SetScalarParameterValue(TEXT("Metallic"),Style==F::Steel?.72f:Style==F::Glass?.42f:.04f);
    return M;
}
UInstancedStaticMeshComponent* ARelayDistrict::Batch(EForm Form,EFinish Style,bool Solid,int Extra)
{
    const int32 Key=int32(Form)*64+int32(Style)*2+int32(Solid)+Extra*512;
    if(auto* C=Pools.Find(Key)) return C->Get();
    auto* C=NewObject<UInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
    C->SetupAttachment(RootComponent); C->SetMobility(Extra?EComponentMobility::Movable:EComponentMobility::Static);
    UStaticMesh* Geometry=Forms[int32(Form)];
    C->SetStaticMesh(Geometry);
    if(int32(Form)>=int32(B::AirHandler) && Geometry) {
        const auto& Slots=Geometry->GetStaticMaterials();
        for(int I=0;I<Slots.Num();++I) {
            EFinish Part=F::Steel;
            for(int J=0;J<UE_ARRAY_COUNT(Names);++J) {
                if(Slots[I].MaterialSlotName.ToString().StartsWith(Names[J])) { Part=static_cast<EFinish>(J); break; }
            }
            C->SetMaterial(I,Surface(Part));
        }
    } else C->SetMaterial(0,Surface(Style));
    C->SetCanEverAffectNavigation(false);
    C->SetCollisionProfileName(Solid?TEXT("BlockAll"):TEXT("NoCollision"));
    C->SetGenerateOverlapEvents(false); C->SetCastShadow(!Extra&&Style!=F::Lamp);
    C->ComponentTags.Add(Style==F::Steel||Style==F::Glass?TEXT("Steel"):TEXT("Masonry"));
    C->RegisterComponent(); Pools.Add(Key,C); return C;
}
void ARelayDistrict::Shape(FVector P,FVector Size,EFinish Style,bool Solid,EForm Form,FRotator R)
{
    Batch(Form,Style,Solid)->AddInstance(FTransform(R,P,Size/100.));
}
void ARelayDistrict::Beam(FVector A,FVector B1,float Width,EFinish Style,bool Solid)
{
    const FVector V=B1-A;
    Shape((A+B1)*.5,FVector(V.Size(),Width,Width),Style,Solid,B::Box,V.Rotation());
}
void ARelayDistrict::Label(FVector P,const FString& Words,float Size,FColor Color,float Yaw)
{
    auto* C=NewObject<UTextRenderComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient);
    C->SetupAttachment(RootComponent); C->SetRelativeLocation(P); C->SetRelativeRotation(FRotator(0,Yaw,0));
    C->SetText(FText::FromString(Words)); C->SetTextRenderColor(Color); C->SetWorldSize(Size);
    C->SetHorizontalAlignment(EHTA_Center); C->SetCastShadow(false); C->RegisterComponent(); Lettering.Add(C);
}
void ARelayDistrict::Machinery(FVector P,int Kind)
{
    int Variant=Kind%3;
    EForm Form=Variant==0?B::AirHandler:Variant==1?B::HeaderTank:B::Dish;
    if(Forms.IsValidIndex(int32(Form)) && Forms[int32(Form)]) {
        Batch(Form,F::Steel,false)->AddInstance(FTransform(FRotator(0,(Kind%4)*90,0),P,FVector::OneVector));
        return;
    }
    if(Variant==0) {
        Shape(P+FVector(0,0,80),{315,200,160},F::Steel);
        for(int I=-3;I<=3;++I) Shape(P+FVector(I*38,-101,81),{17,5,104},F::Dark);
        for(int S : {-1,1}) {
            Shape(P+FVector(S*75,0,162),{101,101,6},F::Dark,false,B::Tube);
            for(int J=0;J<3;++J) Shape(P+FVector(S*75,0,166),{90,6,3},F::Steel,false,B::Box,FRotator(0,J*60,0));
        }
    } else if(Kind%3==1) {
        Shape(P+FVector(0,0,145),{235,235,230},F::Steel,false,B::Tube);
        Shape(P+FVector(0,0,277),{245,245,45},F::Dark,false,B::Cone);
        for(int S : {-1,1}) Shape(P+FVector(S*85,0,42),{24,110,84},F::Steel);
        for(int H : {68,170,245}) Shape(P+FVector(0,0,H),{240,240,8},F::Dark,false,B::Tube);
    } else {
        Shape(P+FVector(0,0,104),{260,150,208},F::Dark);
        for(int I=0;I<8;++I) Shape(P+FVector(0,-78,38+19*I),{211,7,5},F::Steel);
        Shape(P+FVector(0,0,212),{279,173,11},F::Steel);
    }
}
void ARelayDistrict::Crane(FVector P,int Side)
{
    for(int S : {-1,1}) for(int T : {-1,1})
        Beam(P+FVector(S*56,T*56,0),P+FVector(S*56,T*56,1700),14,F::Orange);
    for(int I=0;I<12;++I) for(int T : {-1,1})
        Beam(P+FVector(I%2?56:-56,T*56,140*I),P+FVector(I%2?-56:56,T*56,140*(I+1)),12,F::Orange);
    FVector Head=P+FVector(0,0,1670);
    for(int T : {-1,1}) Beam(Head+FVector(-450,T*50,0),Head+FVector(2150,T*50,0),17,F::Orange);
    for(int I=0;I<15;++I) Beam(Head+FVector(-450+I*170,-50,0),Head+FVector(-280+I*170,50,0),9,F::Orange);
    Beam(Head+FVector(0,0,290),Head+FVector(2050,0,0),8,F::Dark);
    Shape(Head+FVector(-330,0,42),{340,170,130},F::Concrete);
    Shape(Head+FVector(80,Side*83,39),{140,120,115},F::Glass);
    Beam(Head+FVector(1660,0,0),Head+FVector(1660,0,-620),5,F::Dark);
}
void ARelayDistrict::Skyline(int I)
{
    using namespace RelayPlan;
    FRandomStream Rand(1673+I*719);
    const auto& Spec=Blocks[I]; double X=StartX(I), L=Spec.Length;
    for(int Side : {-1,1}) for(int Row=0;Row<3;++Row) for(int Bay=0;Bay<3;++Bay) {
        const double CX=X+(Bay+.5)*L/3+Rand.FRandRange(-360,360);
        const double CY=Spec.Offset+Side*(4000+Row*4400+Rand.FRandRange(-530,520));
        double H=Rand.FRandRange(2400,Row?12900:8700);
        double W=Rand.FRandRange(1500,2550), D=Rand.FRandRange(1350,2150);
        Shape({CX,CY,H*.5},{W,D,H},F::Window);
        Shape({CX,CY,H+15},{W+30,D+30,30},F::Concrete);
        for(int J=1;J<=int(H/1350);++J) Shape({CX,CY,J*1320.},{W+16,D+16,26},F::Dark);
        Shape({CX,CY,H+150},{W*.49,D*.53,300},F::Glass);
        for(int J : {-1,1}) Shape({CX+J*W*.37,CY-Side*D*.5,H*.5},{20,22,H},F::Steel);
        if(!Row) { Machinery({CX+W*.28,CY,H+30},Bay+I); }
        if(Bay==1 && Row==1) { Shape({CX,CY,H+620},{12,12,950},F::Steel); Shape({CX,CY,H+1105},{24,24,20},F::Red); }
    }
    for(int Side : {-1,1}) {
        double Y=Spec.Offset+Side*2130;
        Shape({X+L*.5,Y,9},{L,950,18},F::Dark);
        for(int J=0;J<9;++J) Shape({X+J*L/9.,Y,20},{230,15,2},F::White);
    }
    if(Spec.Profile==EProfile::Scaffold||I==0) Crane({X+L*.36,Spec.Offset+1720.,Roof-1500.},1);
}
void ARelayDistrict::Landmark(int SectorIndex,FVector O)
{
    // Silhouettes at the district entrances are visible before the next route choice.
    switch(SectorIndex) {
    case 0: {
        for(int I=0;I<3;++I) {
            FVector P=O+FVector(1100+I*330,-1770-I*120,-360);
            for(int S:{-1,1}) Beam(P+FVector(0,S*43,0),P+FVector(0,S*8,1150-I*180),12,F::Steel);
            for(int J=1;J<7;++J) Beam(P+FVector(-72,0,100+J*112),P+FVector(72,0,100+J*112),7,F::Steel);
            Shape(P+FVector(0,0,1150-I*180),{22,22,20},F::Red);
        }
        break;
    }
    case 1:
        for(int I=0;I<4;++I) {
            FVector P=O+FVector(1050+I*448,1720,-1130);
            Shape(P+FVector(0,0,1080),{200,200,2160},F::Concrete,false,B::Tube);
            for(int H:{1300,1630,1950,2150}) Shape(P+FVector(0,0,H),{207,207,53},F::Orange,false,B::Tube);
            Shape(P+FVector(0,0,2165),{165,165,10},F::Dark,false,B::Tube);
        }
        break;
    case 2:
        for(int J=0;J<3;++J) {
            FVector P=O+FVector(900+J*780,0,675+J*85);
            Beam(P+FVector(0,-2600,80),P+FVector(0,0,0),5,F::Dark);
            Beam(P,P+FVector(0,2600,80),5,F::Dark);
            for(int I=-4;I<=4;++I) {
                FVector Top=P+FVector(0,I*410,FMath::Abs(I)*12);
                Beam(Top,Top-FVector(0,0,45),3,F::Dark);
                Shape(Top-FVector(0,0,78),{42,42,66},I%2?F::Orange:F::Lamp,false,B::Ball);
            }
        }
        break;
    case 3:
        for(int I=0;I<2;++I) {
            FVector P=O+FVector(1300+I*1200,0,460);
            Beam(P+FVector(0,-2000,0),P+FVector(0,1900,0),85,F::Steel);
            for(int J=-4;J<5;++J) Shape(P+FVector(0,J*400,0),{94,13,94},F::Dark);
            for(int S:{-1,1}) Beam(P+FVector(0,S*1750,-640),P+FVector(0,S*1750,0),48,F::Concrete);
        }
        break;
    case 4: {
        FVector P=O+FVector(2200,0,1020);
        Shape(P,{520,7200,370},F::Window);
        for(int S:{-1,1}) Shape(P+FVector(0,0,S*190),{546,7240,20},F::Steel);
        for(int I=-8;I<9;++I) Beam(P+FVector(-266,I*400,-180),P+FVector(-266,I*400+300,180),22,F::Steel);
        Shape(P+FVector(-270,0,-202),{12,7110,9},F::Teal);
        break;
    }
    default:
        for(int I=0;I<2;++I) {
            FVector P=O+FVector(1250+I*1370,-1760,0);
            Shape(P+FVector(0,0,-560),{670,680,1120},F::Concrete);
            if(Forms.IsValidIndex(int32(B::Dish)) && Forms[int32(B::Dish)])
                Batch(B::Dish,F::Steel,false)->AddInstance(FTransform(FRotator(0,I*120,0),P,FVector(3.4)));
        }
        break;
    }
}
void ARelayDistrict::BuildBlock(int I)
{
    using namespace RelayPlan;
    auto& S=Blocks[I]; const double X=StartX(I), L=S.Length, Y=S.Offset, Z=Roof;
    const double A=X+Hub, End=X+L, U=Y-Lane, D=Y+Lane, Top=Z+S.Upper;
    // Walkable surfaces have their top at H. Adjacent facades terminate exactly under their deck.
    auto Deck=[&](double Left,double Right,double MidY,double Width,double H,EFinish Mat,bool Tower) {
        Shape({(Left+Right)*.5,MidY,H-22},{Right-Left,Width,44},Mat,true);
        if(Tower) Shape({(Left+Right)*.5,MidY,(H-50)*.5},{Right-Left-10,Width-20,H-50},F::Window);
        Shape({(Left+Right)*.5,MidY-Width*.5,H-46},{Right-Left,13,22},F::Steel);
        Shape({(Left+Right)*.5,MidY+Width*.5,H-46},{Right-Left,13,22},F::Steel);
    };
    Deck(X, A, Y, 2660,Z,F::Roof,true);
    // Narrow machinery outside the two running lanes distinguishes the shared landings.
    Machinery({X+730,Y+1110,Z},I); Machinery({X+1130,Y-1110,Z},I+1);
    Shape({X+540,Y,Z+83},{35,340,166},F::Dark,true);
    Label({X+519,Y,Z+123},FString::Printf(TEXT("%02d  /  %s"),I+1,Sector(I)),30,FColor::White);
    Label({X+519,Y,Z+75},TEXT("<  HIGH       LOW  >"),23,WayfindingMint);
    for(int Side : {-1,1}) for(int J=0;J<4;++J) {
        Shape({X+560+J*225,Y+Side*(230+J*125),Z+1},{140,22,2},Side<0?F::Orange:F::Teal,false,B::Box,FRotator(0,Side*28,0));
    }
    // Open stair treads stay below the character step height even at the tallest upper deck.
    const double Run=StairRun;
    for(int J=0;J<DeckStepCount;++J) {
        double W=Run/DeckStepCount,H=S.Upper*(J+1.)/DeckStepCount;
        Shape({A+(J+.5)*W,U,Z+H*.5},{W,HalfLane*2.,H},F::Steel,true);
    }
    const double G=A+(End-A)*.53, Gap=RelayPlan::Gap(S.Profile);
    Deck(A+Run,G,U,HalfLane*2,Top,F::Roof,true);
    Deck(G+Gap,End,U,HalfLane*2,Top,F::Roof,true);
    Shape({G-64,U,Top+2},{62,HalfLane*2.-10,3},F::Orange);
    Shape({G+Gap+95,U,Top+2},{110,HalfLane*2.-10,3},F::Orange);
    const double WY=U-HalfLane+5;
    Shape({G+Gap*.5,WY-28,Top+200},{Gap+950,56,400},S.Profile==EProfile::Scaffold?F::Steel:F::Concrete,true);
    Shape({G+Gap*.5,WY+2,Top+133},{Gap+890,3,16},F::Orange);
    Label({G-268,U,Top+111},S.Profile==EProfile::Wall?TEXT("WALL  /  HOLD SPACE"):TEXT("JUMP"),24,WayfindingAmber);
    for(int J=0;J<5;++J) Shape({G-660+J*110,WY+69,Top+2},{52,88,3},F::Orange);
    if(S.Profile==EProfile::Garden) {
        for(int J=0;J<4;++J) {
            FVector P(A+1850+J*290,U+200,Top);
            Shape(P+FVector(0,0,31),{206,104,62},F::Concrete,true);
            Shape(P+FVector(0,0,101),{160,100,100},F::Leaf,false,B::Ball);
        }
    } else if(S.Profile==EProfile::Sign) {
        double BX=A+1240;
        for(int Side : {-1,1}) Shape({BX,U+Side*256,Top+245},{30,25,490},F::Steel,true);
        Shape({BX,U,Top+452},{60,570,142},F::Dark);
        Label({BX-31,U,Top+487},TEXT("NORTH  /  EXCHANGE"),36,WayfindingAmber);
    }
    const double LowStep=(S.Profile==EProfile::Plant||S.Profile==EProfile::Scaffold)?174:0;
    const double LP=A+(End-A)*.74;
    Deck(A,LP,D,HalfLane*2,Z,F::Steel,true);
    Deck(LP,End,D,HalfLane*2,Z+LowStep,F::Steel,true);
    const double V=A+(End-A)*(.17+.025*(I%4)), Gate=A+(End-A)*(.47+.025*(I%3));
    Shape({V,D,Z+43},{68,HalfLane*2.,86},F::Concrete,true);
    Shape({V,D,Z+86},{72,HalfLane*2.,4},F::Teal);
    Shape({Gate,D,Z+159},{260,HalfLane*2.,92},F::Dark,true);
    Shape({Gate-133,D,Z+128},{5,HalfLane*2.,20},F::Teal);
    for(int Side : {-1,1}) {
        Shape({Gate,D+Side*(HalfLane-10),Z+56},{260,22,112},F::Steel,true);
        for(int J=0;J<7;++J) {
            double PX=A+520+J*(End-A-1000)/6;
            Shape({PX,D+Side*(HalfLane+4),Z+51},{12,13,103},F::Steel);
        }
        Beam({A+500,D+Side*(HalfLane+4),Z+103},{End-400,D+Side*(HalfLane+4),Z+103},8,F::Steel);
    }
    for(int J=0;J<4;++J) Shape({Gate-550+J*94,D,Z+2},{44,108,3},F::Teal);
    if(LowStep) Shape({LP+16,D,Z+LowStep+2},{32,HalfLane*2.,3},F::Teal);
    if(S.Profile==EProfile::Plant || S.Profile==EProfile::Bridge) {
        const double Shelter=A+(End-A)*.37;
        Shape({Shelter,D,Z+375},{1350,HalfLane*2.+74,23},F::Steel);
        for(int Side:{-1,1}) for(int EndSide:{-1,1})
            Shape({Shelter+EndSide*628,D+Side*(HalfLane+19),Z+184},{26,26,368},F::Steel);
        Shape({Shelter,D,Z+359},{860,18,6},F::Lamp);
    }
    if(S.Profile==EProfile::Scaffold) for(int J=0;J<6;++J) {
        double PX=A+J*(End-A)/6;
        Beam({PX,D+HalfLane+16,Z-330},{PX+(End-A)/6,D+HalfLane+16,Z+121},12,F::Orange);
    }
    if(I%3==2) {
        Shape({End-460,U-228,Top+95},{44,44,190},F::Dark);
        Shape({End-460,U-228,Top+200},{34,34,26},F::Lamp);
    }
    if(I%3==0) Landmark(I/3,{X,Y,Z});
    Skyline(I);
}
void ARelayDistrict::Rebuild()
{
    for(auto& It:Pools) if(IsValid(It.Value)) It.Value->DestroyComponent();
    for(UTextRenderComponent* C:Lettering) if(IsValid(C)) C->DestroyComponent();
    Lettering.Empty(); Pools.Empty(); Paint.Empty(); Drops=nullptr; Cars=nullptr;
    Forms.SetNum(7);
    const TCHAR* PropNames[]={TEXT("SM_AirHandler"),TEXT("SM_HeaderTank"),TEXT("SM_MicrowaveDish")};
    for(int I=0;I<3;++I) {
        FString Path=FString::Printf(TEXT("/Game/Relay/Meshes/%s.%s"),PropNames[I],PropNames[I]);
        Forms[4+I]=LoadObject<UStaticMesh>(nullptr,*Path);
    }
    using namespace RelayPlan;
    // Rear landing provides enough space to see the pursuer at dispatch.
    Shape({-1290,0,Roof-40},{2580,2300,80},F::Roof,true);
    Shape({-1300,0,(Roof-80)*.5},{2490,2260,Roof-80.},F::Window);
    Shape({GoalX*.5,0,-72},{GoalX+56000.,62000,120},F::Concrete);
    for(int I=0;I<Count;++I) BuildBlock(I);
    double X=StartX(Count);
    Shape({X+1500,0,Roof-32},{3000,3000,64},F::Roof,true);
    Shape({X+1500,0,(Roof-65)*.5},{2990,2980,Roof-65.},F::Window);
    for(int Y:{-800,800}) Shape({double(GoalX),double(Y),Roof+190.},{42,42,380},F::Steel,true);
    Shape({double(GoalX),0,Roof+390.},{55,1650,65},F::Teal);
    Shape({GoalX+45.,0,Roof+515.},{50,950,160},F::Dark);
    Label({GoalX+16.,0,Roof+550.},TEXT("NORTH TERMINAL"),55,WayfindingMint);
    Shape({double(GoalX),0,Roof+2.},{210,1560,3},F::Teal);
}
FString ARelayDistrict::CheckCollisionLayout() const
{
    using namespace RelayPlan;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(RainlineLayout),false);
    auto AtHeight=[&](FVector Start,double Expected,bool Up) {
        FHitResult Hit;
        FVector End=Start+FVector(0,0,Up?125:-125);
        return GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Q) &&
               FMath::Abs(Hit.ImpactPoint.Z-Expected)<3;
    };
    for(int I=0;I<Count;++I) {
        const auto& S=Blocks[I];
        double X=StartX(I),A=X+Hub,R=X+S.Length;
        FVector HubProbe=Checkpoint(I);
        if(!AtHeight(HubProbe,Roof,false)) return FString::Printf(TEXT("Relay %d: hub floor"),I+1);
        double DeckZ=Roof+S.Upper;
        if(!AtHeight({A+StairRun+100.,S.Offset-double(Lane),DeckZ+65},DeckZ,false))
            return FString::Printf(TEXT("Relay %d: upper roof"),I+1);
        double Gate=A+(R-A)*(.47+.025*(I%3));
        if(!AtHeight({Gate,S.Offset+double(Lane),Roof+25.},Roof+113,true))
            return FString::Printf(TEXT("Relay %d: service duct"),I+1);
    }
    return FString();
}
void ARelayDistrict::BeginPlay()
{
    Super::BeginPlay();
    if(!Pools.Num()) Rebuild();
    Drops=Batch(B::Box,F::White,false,1); Cars=Batch(B::Box,F::Lamp,false,2);
    for(int I=0;I<180;++I) Drops->AddInstance(FTransform::Identity);
    for(int I=0;I<44;++I) Cars->AddInstance(FTransform::Identity);
}
int ARelayDistrict::BlockAt(double X) const
{
    for(int I=1;I<=RelayPlan::Count;++I) if(X<RelayPlan::StartX(I)) return I-1;
    return RelayPlan::Count;
}
FVector ARelayDistrict::Checkpoint(int I) const
{
    I=FMath::Clamp(I,0,RelayPlan::Count-1);
    return {RelayPlan::StartX(I)+170.,double(RelayPlan::Blocks[I].Offset),RelayPlan::Roof+94.};
}
const TCHAR* ARelayDistrict::Sector(int I) const { return Districts[FMath::Clamp(I/3,0,5)]; }
float ARelayDistrict::GripAt(const FVector& P,bool Metal) const
{
    using namespace RelayPlan;
    int I=BlockAt(P.X);
    float Exposure=1.f;
    if(I<Count) {
        const auto& S=Blocks[I];
        const double Canopy=StartX(I)+Hub+(S.Length-Hub)*.37;
        if((S.Profile==EProfile::Plant || S.Profile==EProfile::Bridge) &&
           FMath::Abs(P.X-Canopy)<675 && FMath::Abs(P.Y-S.Offset-Lane)<HalfLane)
            Exposure=.27f;
    }
    return 1.f-Wetness*Exposure*(Metal?.55f:.28f);
}
FString ARelayDistrict::Hint(FVector P) const
{
    using namespace RelayPlan;
    int I=BlockAt(P.X);
    if(I>=Count) return TEXT("Pass under the green terminal gate");
    const auto& S=Blocks[I];
    double X=P.X-StartX(I), T=(X-Hub)/(S.Length-Hub);
    if(X<Hub) return TEXT("WayfindingAmber left  /  high route     WayfindingMint right  /  service deck");
    if(P.Y<S.Offset && T>.31 && T<.63) return S.Profile==EProfile::Wall?TEXT("Wall gap  /  move to left stripe, sprint and hold Space"):TEXT("Precision gap  /  sprint, then jump at the amber lip");
    if(P.Y>=S.Offset) {
        if(T<.24) return TEXT("Vault  /  hold forward and tap Space near the barrier");
        if(T<.52) return TEXT("Low duct  /  hold Ctrl or C before the mint stripe");
        if(T<.76 && (S.Profile==EProfile::Plant||S.Profile==EProfile::Scaffold)) return TEXT("High ledge  /  hold Space to catch, tap again to climb");
    }
    return FString();
}
void ARelayDistrict::Weather(float Wet,FVector Eye,float Time)
{
    Wetness=Wet;
    if(Time-WeatherClock<.042f && Time>=WeatherClock) return;
    WeatherClock=Time;
    Fog->SetFogDensity(.016f+Wet*.036f);
    const float StormPhase=FMath::Fmod(Time,151.f);
    const float Flash=FMath::Exp(-FMath::Square((StormPhase-64.1f)/.16f));
    Sun->SetIntensity(FMath::Lerp(ClearSunLux,RainSunLux,Wet)+Flash*LightningLux);

    for(auto& It:Paint) if(It.Value) It.Value->SetScalarParameterValue(TEXT("Wet"),Wet);
    if(!Drops||!Cars) return;
    Drops->SetVisibility(Wet>.035f);
    if(Wet>.035f) {
        for(int I=0;I<180;++I) {
            float X=FMath::Fmod(I*173.3f+Time*130,1430.f)-715;
            float Y=FMath::Fmod(I*313.83f+Time*65,1260.f)-630;
            float Z=560-FMath::Fmod(I*127.71f+Time*(1310+I%7*48),1050.f);
            FVector V=Eye+FVector(X,Y,Z);
            Drops->UpdateInstanceTransform(I,FTransform(FRotator(0,0,-8),V,FVector(.006,.006,.15+Wet*.18)),false,I==179,true);
        }
    }
    for(int I=0;I<44;++I) {
        int S=I%2?1:-1;
        float PX=Eye.X+FMath::Fmod(I*731.f+S*Time*940+9000000.f,22000.f)-11000;
        int Id=FMath::Clamp(BlockAt(PX),0,RelayPlan::Count-1);
        Cars->UpdateInstanceTransform(I,FTransform(FRotator::ZeroRotator,FVector(PX,RelayPlan::Blocks[Id].Offset+S*(2100+I%3*90),62),FVector(2,.57,.16)),false,I==43,true);
    }
}
