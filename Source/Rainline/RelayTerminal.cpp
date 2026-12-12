#include "RelayTerminal.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"

ARelayTerminal::ARelayTerminal()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Stand"));
    auto* Cabinet=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cabinet"));
    Cabinet->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Cabinet->SetStaticMesh(Cube.Object);
    Cabinet->SetRelativeLocation(FVector(0,0,65));
    Cabinet->SetRelativeScale3D(FVector(.45,.95,1.3));
    Display=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Status"));
    Display->SetupAttachment(RootComponent);
    Display->SetRelativeLocation(FVector(-25,0,145));
    Display->SetRelativeRotation(FRotator(0,180,0));
    Display->SetHorizontalAlignment(EHTA_Center);
    Display->SetWorldSize(27);
    SetOnline(false);
}
void ARelayTerminal::SetOnline(bool bOnline)
{
    Display->SetText(FText::FromString(bOnline?TEXT("ONLINE"):TEXT("BREAKER")));
    Display->SetTextRenderColor(bOnline?FColor::Green:FColor::Orange);
}
