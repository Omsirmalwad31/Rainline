#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "RelayMovement.h"
#include "RelayFigure.generated.h"

// Local dimensions are centimetres. Limbs are lofted ellipses, posed around two-bone joints.
UCLASS()
class RAINLINE_API URelayFigure : public UProceduralMeshComponent
{
    GENERATED_BODY()
public:
    URelayFigure(const FObjectInitializer& ObjectInitializer);
    void Arms(float Dt,float Phase,float Pace,ETraversal Act,float Progress,float Slide,float Shock,float WallSide,const FVector* Contacts);
    void Guard(float Dt,float Phase,float Pace,ETraversal Act,bool Slide,bool Air);
private:
    TArray<FVector> Verts,Normals;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Colors;
    FVector SmoothedWrist[2]={FVector(38,-21,-28),FVector(38,21,-28)};
    bool bReady=false;
    void StartPose();
    void FinishPose();
    void Loft(FVector A,FVector B,float RA,float RB,float Aspect,FLinearColor Tint,int Sides=10);
    void Glove(FVector Palm,FVector Forward,int Side,float Curl);
};
