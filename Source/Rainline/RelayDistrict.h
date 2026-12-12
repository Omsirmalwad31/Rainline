#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoutePlan.h"
#include "RelayDistrict.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UExponentialHeightFogComponent;
class UDirectionalLightComponent;
class UTextRenderComponent;

enum class EFinish : uint8 { Roof, Concrete, Steel, Glass, Window, Dark, Orange, Teal, Lamp, Wood, Leaf, White, Red };
enum class EForm : uint8 { Box, Tube, Ball, Cone, AirHandler, HeaderTank, Dish };

UCLASS()
class RAINLINE_API ARelayDistrict : public AActor
{
    GENERATED_BODY()
public:
    ARelayDistrict();
    UFUNCTION(BlueprintCallable,CallInEditor, Category="Rainline") void Rebuild();
    UFUNCTION(BlueprintCallable,Category="Rainline") FString CheckCollisionLayout() const;
    virtual void BeginPlay() override;
    FVector Checkpoint(int Index) const;
    int BlockAt(double X) const;
    const TCHAR* Sector(int Block) const;
    FString Hint(FVector Location) const;
    void Weather(float Wet, FVector Eye, float Time);
    float GripAt(const FVector& P, bool bSteel) const;
    float Wetness = 0.f;
private:
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY(Transient,DuplicateTransient) TMap<int32,TObjectPtr<UInstancedStaticMeshComponent>> Pools;
    UPROPERTY(Transient,DuplicateTransient) TMap<int32,TObjectPtr<UMaterialInstanceDynamic>> Paint;
    UPROPERTY(Transient,DuplicateTransient) TArray<TObjectPtr<UTextRenderComponent>> Lettering;
    UPROPERTY(Transient,DuplicateTransient) TObjectPtr<UInstancedStaticMeshComponent> Drops;
    UPROPERTY(Transient,DuplicateTransient) TObjectPtr<UInstancedStaticMeshComponent> Cars;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Forms;
    float WeatherClock = -1.f;
    UMaterialInstanceDynamic* Surface(EFinish Style);
    UInstancedStaticMeshComponent* Batch(EForm Form,EFinish Style,bool Solid,int Extra=0);
    void Shape(FVector P,FVector Size,EFinish Style,bool Solid=false,EForm Form=EForm::Box,FRotator R=FRotator::ZeroRotator);
    void Beam(FVector A,FVector B,float Width,EFinish Style,bool Solid=false);
    void Label(FVector P,const FString& Words,float Size,FColor Color, float Yaw=180.f);
    void BuildBlock(int I);
    void Skyline(int I);
    void Landmark(int SectorIndex,FVector Origin);
    void Machinery(FVector P,int Kind);
    void Crane(FVector P,int Side);
};
