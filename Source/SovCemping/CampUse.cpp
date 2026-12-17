#include "CampPlay.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

ACampInteractable::ACampInteractable()
{
    bReplicates=true;
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Pivot")));
    Visual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
    Visual->SetupAttachment(RootComponent);
}
void ACampInteractable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACampInteractable,Kind);
    DOREPLIFETIME(ACampInteractable,Item);
    DOREPLIFETIME(ACampInteractable,bActive);
}
void ACampInteractable::BeginPlay(){Super::BeginPlay();Refresh();}
void ACampInteractable::Refresh()
{
    if(!HasActorBegunPlay() && !IsActorBeginningPlay()) return;
    SetActorTickEnabled(Kind==ECampUse::Door);
    if(Kind==ECampUse::Pickup)
    {
        const TCHAR* Key=Item==ECampItem::Bandage?TEXT("Gauze"):Item==ECampItem::FirstAid?TEXT("FirstAid"):
            Item==ECampItem::Iodine?TEXT("Rx_Iodine"):TEXT("Water");
        Visual->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SovCamp/Props91/SM_%s.SM_%s"),Key,Key)));
        Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        auto* Box=FindComponentByClass<UBoxComponent>();
        if(!Box)
        {
            Box=NewObject<UBoxComponent>(this);
            Box->SetupAttachment(RootComponent);
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Box->RegisterComponent();
        }
        FVector Extent=Visual->GetStaticMesh()?Visual->GetStaticMesh()->GetBounds().BoxExtent:FVector(5);
        Extent=Extent.ComponentMax(FVector(5,5,5));
        Box->SetBoxExtent(Extent);
        Box->SetRelativeLocation(FVector(0,0,Extent.Z));
        return;
    }
    const bool Door=Kind==ECampUse::Door;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    Visual->SetStaticMesh(Cube);
    Visual->SetRelativeScale3D(Door?FVector(1.995,.055,2.24):FVector(.15,.065,.19));
    Visual->SetRelativeLocation(Door?FVector(100,0,112):FVector::ZeroVector);
    Visual->SetCollisionProfileName(Door?TEXT("BlockAllDynamic"):TEXT("BlockAll"));
    auto Mat=[](const FString& Name)
    {
        return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/SovCamp/Meshes/M_%s.M_%s"),*Name,*Name));
    };
    Visual->SetMaterial(0,Mat(Door?TEXT("Paint_Green"):bActive?TEXT("Paint_Green"):TEXT("Paint_WhiteTrim")));
    if(!GetComponentsByTag(UStaticMeshComponent::StaticClass(),TEXT("Trim")).IsEmpty()) return;
    auto Part=[&](FVector Pos,FVector Size,FString Material)
    {
        auto* C=NewObject<UStaticMeshComponent>(this);
        C->ComponentTags.Add(TEXT("Trim"));
        C->SetupAttachment(RootComponent);
        C->SetStaticMesh(Cube);C->SetMaterial(0,Mat(Material));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetRelativeLocation(Pos);C->SetRelativeScale3D(Size/100.);C->RegisterComponent();
    };
    if(Door)
    {
        for(int S:{-1,1})
        {
            for(int X:{6,100,194}) Part(FVector(X,S*3.1,112),FVector(7,1.3,223),TEXT("Paint_WhiteTrim"));
            for(int Z:{6,97,218}) Part(FVector(100,S*3.1,Z),FVector(197,1.4,6),TEXT("Paint_WhiteTrim"));
            for(int X:{53,147}) Part(FVector(X,S*3,158),FVector(76,1,100),TEXT("Interior_PanelBlue"));
            Part(FVector(181,S*6,107),FVector(6,7,23),TEXT("Metal_Galvanized"));
            Part(FVector(175,S*10,107),FVector(17,3,3),TEXT("Metal_Galvanized"));
        }
    }
    else Part(FVector(0,3.8,0),FVector(9,2,12),TEXT("Metal_Galvanized"));
}
void ACampInteractable::Tick(float Delta)
{
    Super::Tick(Delta);
    float Next=FMath::FInterpConstantTo(Angle,bActive?92.f:0.f,Delta,125.f);
    if(!FMath::IsNearlyEqual(Next,Angle))
    {
        Angle=Next;
        RootComponent->SetRelativeRotation(FRotator(0,Angle,0));
    }
}
FString ACampInteractable::Prompt() const
{
    if(Kind==ECampUse::Pickup)return TEXT("E — Подобрать");
    if(Kind==ECampUse::Button)return TEXT("E — Нажать");
    return bActive?TEXT("E — Закрыть"):TEXT("E — Открыть");
}
void ACampInteractable::Activate(ACampCharacter* Who)
{
    if(!HasAuthority() || !Who || bTaken)return;
    if(Kind==ECampUse::Pickup)
    {
        if(!Who->AddItem(Item,1))
        {
            if(auto* C=Cast<ACampController>(Who->GetController())) C->ClientNotice(TEXT("Инвентарь заполнен"));
            return;
        }
        bTaken=true;SetActorEnableCollision(false);Destroy();return;
    }
    bActive=!bActive;
    if(Kind==ECampUse::Button && IsValid(LinkedDoor) && LinkedDoor->Kind==ECampUse::Door)
    {
        LinkedDoor->Activate(Who);
        bActive=LinkedDoor->bActive;
    }
    Refresh();ForceNetUpdate();
}

