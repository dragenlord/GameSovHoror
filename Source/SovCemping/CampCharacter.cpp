#include "CampPlay.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Net/UnrealNetwork.h"

ACampCharacter::ACampCharacter()
{
    bReplicates=true;
    SetReplicateMovement(true);
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(34,90);
    BaseEyeHeight=70;
    bUseControllerRotationYaw=true;
    bUseControllerRotationPitch=false;
    GetCharacterMovement()->MaxWalkSpeed=400;
    GetCharacterMovement()->JumpZVelocity=450;
    GetCharacterMovement()->bOrientRotationToMovement=false;
    Eyes=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eyes->SetupAttachment(GetCapsuleComponent());
    Eyes->SetRelativeLocation(FVector(0,0,70));
    Eyes->bUsePawnControlRotation=true;
    Eyes->FieldOfView=90;
}
bool ACampCharacter::IsMedic() const {return IsA<ANastyaCharacter>();}
void ACampCharacter::BeginPlay()
{
    Super::BeginPlay();
    if(HasAuthority())
    {
        Slots.SetNum(6);
        if(IsMedic()){AddItem(ECampItem::Thermos,1);AddItem(ECampItem::FirstAid,1);AddItem(ECampItem::Bandage,2);}
        else {AddItem(ECampItem::Flashlight,1);AddItem(ECampItem::Whistle,1);AddItem(ECampItem::StoreKey,1);}
    }
    if(GetNetMode()!=NM_DedicatedServer) BuildBody();
}
void ACampCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACampCharacter,Health);
    DOREPLIFETIME_CONDITION(ACampCharacter,Slots,COND_OwnerOnly);
    DOREPLIFETIME(ACampCharacter,bRunning);
}
void ACampCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxisKey(EKeys::MouseX,this,&ACampCharacter::LookX);
    Input->BindAxisKey(EKeys::MouseY,this,&ACampCharacter::LookY);
    Input->BindKey(EKeys::SpaceBar,IE_Pressed,this,&ACharacter::Jump);
    Input->BindKey(EKeys::SpaceBar,IE_Released,this,&ACharacter::StopJumping);
    Input->BindKey(EKeys::LeftShift,IE_Pressed,this,&ACampCharacter::RunOn);
    Input->BindKey(EKeys::LeftShift,IE_Released,this,&ACampCharacter::RunOff);
    Input->BindKey(EKeys::E,IE_Pressed,this,&ACampCharacter::Use);
}
void ACampCharacter::LookX(float V){AddControllerYawInput(V*2.f);}
void ACampCharacter::LookY(float V){AddControllerPitchInput(-V*2.f);}
void ACampCharacter::RunOn(){GetCharacterMovement()->MaxWalkSpeed=600;ServerRun(true);}
void ACampCharacter::RunOff(){GetCharacterMovement()->MaxWalkSpeed=400;ServerRun(false);}
void ACampCharacter::ServerRun_Implementation(bool Enabled){bRunning=Enabled;OnRep_Run();}
void ACampCharacter::OnRep_Run(){GetCharacterMovement()->MaxWalkSpeed=bRunning?600:400;}
void ACampCharacter::Tick(float Delta)
{
    Super::Tick(Delta);
    if(IsLocallyControlled())
    {
        if(auto* PC=Cast<APlayerController>(GetController()))
        {
            const int32 F=int32(PC->IsInputKeyDown(EKeys::W))-int32(PC->IsInputKeyDown(EKeys::S));
            const int32 R=int32(PC->IsInputKeyDown(EKeys::D))-int32(PC->IsInputKeyDown(EKeys::A));
            AddMovementInput((GetActorForwardVector()*F+GetActorRightVector()*R).GetSafeNormal());
        }
    }
    if(GetNetMode()!=NM_DedicatedServer) Animate(Delta);
}
bool ACampCharacter::AddItem(ECampItem Item,int32 Count)
{
    if(!HasAuthority() || Item==ECampItem::Empty || Count<=0) return false;
    for(auto& S:Slots) if(S.Item==Item){S.Count+=Count;ForceNetUpdate();return true;}
    for(auto& S:Slots) if(S.Item==ECampItem::Empty){S.Item=Item;S.Count=Count;ForceNetUpdate();return true;}
    return false;
}
ACampInteractable* ACampCharacter::Target() const
{
    const FVector P=GetPawnViewLocation();
    const FVector End=P+GetBaseAimRotation().Vector()*225;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(CampUse),false,this);
    GetWorld()->LineTraceSingleByChannel(Hit,P,End,ECC_Visibility,Params);
    return Cast<ACampInteractable>(Hit.GetActor());
}
void ACampCharacter::Use(){if(auto* A=Target()) ServerUse(A);}
void ACampCharacter::ServerUse_Implementation(ACampInteractable* Object)
{
    // Клиент только запрашивает действие. Сервер повторно проверяет луч и дистанцию.
    if(!IsValid(Object) || GetWorld()->GetTimeSeconds()-LastUse<.2 || Target()!=Object) return;
    LastUse=GetWorld()->GetTimeSeconds();
    Object->Activate(this);
}
static FString ItemName(ECampItem I)
{
    switch(I)
    {
        case ECampItem::Flashlight:return TEXT("Фонарик");
        case ECampItem::Whistle:return TEXT("Свисток");
        case ECampItem::StoreKey:return TEXT("Ключ от кладовки");
        case ECampItem::Thermos:return TEXT("Термос");
        case ECampItem::FirstAid:return TEXT("Аптечка");
        case ECampItem::Bandage:return TEXT("Бинты");
        case ECampItem::Water:return TEXT("Вода");
        case ECampItem::Iodine:return TEXT("Йод");
        default:return TEXT("—");
    }
}
void ACampHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<ACampController>(GetOwningPlayerController());
    auto* P=PC?Cast<ACampCharacter>(PC->GetPawn()):nullptr;
    if(!P || !Canvas) return;
    float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    const float K=FMath::Clamp(Canvas->SizeY/850.f,.8f,1.8f);
    FLinearColor Ink(.95,.86,.63),Dark(.008,.015,.016,.78);
    DrawRect(Ink,X-2,Y-2,4,4);
    FString Hint;
    if(auto* Obj=P->Target()) Hint=Obj->Prompt();
    if(PC->NoticeUntil>FPlatformTime::Seconds()) Hint=PC->Notice;
    UFont* Font=GEngine->GetMediumFont();
    if(!Hint.IsEmpty())
    {
        float W=0,H=0;GetTextSize(Hint,W,H,Font,K);
        DrawRect(Dark,X-W/2-12,Y+34,W+24,H+12);
        DrawText(Hint,Ink,X-W/2,Y+40,Font,K);
    }
    float Top=Canvas->SizeY-198*K;
    DrawRect(Dark,22,Top,227*K,177*K);
    DrawText(FString::Printf(TEXT("%s    + %d"),P->IsMedic()?TEXT("Настя"):TEXT("Виталий"),FMath::RoundToInt(P->Health)),Ink,34,Top+8*K,Font,K);
    for(int32 I=0;I<P->Slots.Num();++I)
    {
        const auto& S=P->Slots[I];
        FString Row=FString::Printf(TEXT("%d   %s"),I+1,*ItemName(S.Item));
        if(S.Count>1) Row+=FString::Printf(TEXT(" ×%d"),S.Count);
        DrawText(Row,S.Count?FLinearColor::White:FLinearColor::Gray,34,Top+(36+I*22)*K,Font,K);
    }
}

