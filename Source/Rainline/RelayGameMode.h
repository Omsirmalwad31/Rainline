#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RelayGameMode.generated.h"
class ARelayDistrict;
class ARelayRunner;
class ARelayTerminal;
class ARelayPursuer;
class UAudioComponent;
class USoundWave;
class USoundAttenuation;
enum class EDispatch : uint8 { Briefing, Running, Recovering, Delivered };
UCLASS()
class RAINLINE_API ARelayGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARelayGameMode();
    virtual void InitGame(const FString& MapName,const FString& Options,FString& Error) override;
    virtual void Tick(float Dt) override;
    virtual void BeginPlay() override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    void StartDispatch();
    void UseTerminal(ARelayRunner* Runner);
    bool HasTerminals() const { return Terminals.Num()>0; }
    FString TerminalHint(FVector Position) const;
    UPROPERTY() TArray<TObjectPtr<ARelayTerminal>> Terminals;
    int32 NextTerminal=0;
    FString MissionSection;
    void Recover(const FString& Reason);
    void GuardFootstep(FVector At);
    void PlayCue(FName Name,float Volume=1,float Pitch=1);
    UPROPERTY() TObjectPtr<ARelayDistrict> City;
    UPROPERTY() TObjectPtr<ARelayPursuer> Guard;
    EDispatch Phase=EDispatch::Briefing;
    float Elapsed=0, Best=0, WeatherTime=0, Wet=0;
    int32 Check=0, Falls=0;
    bool bHelp=false;
    FString Notice;
    float NoticeLife=0;
    TArray<float> Splits;
private:
    UPROPERTY() TObjectPtr<AActor> DispatchStart;
    UPROPERTY() TMap<FName,TObjectPtr<USoundWave>> Sounds;
    UPROPERTY() TObjectPtr<UAudioComponent> RainBed;
    UPROPERTY() TObjectPtr<UAudioComponent> CityBed;
    UPROPERTY() TObjectPtr<USoundAttenuation> FootstepRange;
    float RecoveryClock=0;
    void Place(ARelayRunner* P);
    void Deliver();
};
