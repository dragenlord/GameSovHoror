#include "CampPlay.h"
#include "CampInstance.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

void ACampPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACampPlayerState,bMedic);
    DOREPLIFETIME(ACampPlayerState,bReady);
    DOREPLIFETIME(ACampPlayerState,StartIndex);
}
void ACampState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACampState,bStarted);
}
ACampMode::ACampMode()
{
    PlayerStateClass=ACampPlayerState::StaticClass();
    GameStateClass=ACampState::StaticClass();
    PlayerControllerClass=ACampController::StaticClass();
    DefaultPawnClass=AVitaliyCharacter::StaticClass();
    HUDClass=ACampHUD::StaticClass();
}
void ACampMode::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& Id,FString& Error)
{
    Super::PreLogin(Options,Address,Id,Error);
    if(GetNumPlayers()>=4) Error=TEXT("GameFull");
}
APlayerController* ACampMode::Login(UPlayer* NewPlayer,ENetRole RoleIn,const FString& Portal,const FString& Options,const FUniqueNetIdRepl& Id,FString& Error)
{
    if(GetNumPlayers()>=4){ Error=TEXT("GameFull");return nullptr; }
    return Super::Login(NewPlayer,RoleIn,Portal,Options,Id,Error);
}
void ACampMode::BeginPlay()
{
    Super::BeginPlay();
    if(UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("Entry")) return;
    CacheStarts();
    if(GetNetMode()==NM_ListenServer)
        if(auto* GI=Cast<UCampInstance>(GetGameInstance())) GI->Advertise();
    if(UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("L_Solnechny_Blockout")) PlaceObjects();
}
void ACampMode::CacheStarts()
{
    if(!Starts.IsEmpty()) return;
    for(TActorIterator<APlayerStart> It(GetWorld());It;++It)
        if(!It->GetClass()->GetName().Contains(TEXT("PlayerStartPIE"))) Starts.Add(*It);
    Starts.Sort([](const AActor& A,const AActor& B){return A.GetName()<B.GetName();});
    // На карте два исходных старта. Резервные точки ищем рядом, на свободном полу.
    const int32 Originals=Starts.Num();
    if(!Originals) return;
    for(int32 Pass=0;Pass<12 && Starts.Num()<4;++Pass)
    for(int32 I=0;I<Originals && Starts.Num()<4;++I)
    {
        const FVector Origin=Starts[I]->GetActorLocation();
        const FVector P=Origin+FRotator(0,Pass*45,0).Vector()*(Pass<8?125:230);
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,35),P-FVector(0,0,200),ECC_Visibility)) continue;
        const FVector Candidate=Hit.ImpactPoint+FVector(0,0,94);
        if(Hit.ImpactNormal.Z<.8 || FMath::Abs(Candidate.Z-Origin.Z)>60) continue;
        if(Starts.ContainsByPredicate([&](const TObjectPtr<AActor>& S){return FVector::Dist2D(Candidate,S->GetActorLocation())<93;})) continue;
        if(GetWorld()->OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,90))) continue;
        if(auto* Added=GetWorld()->SpawnActor<APlayerStart>(Candidate,Starts[I]->GetActorRotation())) Starts.Add(Added);
    }
    UE_LOG(LogTemp,Display,TEXT("Camp starts: %d"),Starts.Num());
}
void ACampMode::HandleStartingNewPlayer_Implementation(APlayerController* PC)
{
    if(UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("Entry")) return;
    CacheStarts();
    auto* PS=PC->GetPlayerState<ACampPlayerState>();
    if(!PS || PS->StartIndex>=0) return;
    for(int32 I=0;I<Starts.Num();++I)
    {
        bool Used=false;
        for(APlayerState* S:GameState->PlayerArray)
            if(auto* Other=Cast<ACampPlayerState>(S);Other && Other!=PS && Other->StartIndex==I) Used=true;
        if(!Used){PS->StartIndex=I;break;}
    }
    PS->ForceNetUpdate();
}
UClass* ACampMode::GetDefaultPawnClassForController_Implementation(AController* PC)
{
    auto* PS=PC->GetPlayerState<ACampPlayerState>();
    return PS && PS->bMedic ? ANastyaCharacter::StaticClass() : AVitaliyCharacter::StaticClass();
}
void ACampMode::RestartPlayer(AController* PC)
{
    auto* PS=PC?PC->GetPlayerState<ACampPlayerState>():nullptr;
    if(PS && PS->bReady && CastChecked<ACampState>(GameState)->bStarted) SpawnReady(PC);
}
void ACampMode::SpawnReady(AController* PC)
{
    auto* PS=PC->GetPlayerState<ACampPlayerState>();
    if(!PS || !PS->bReady || PC->GetPawn()) return;
    if(Starts.IsValidIndex(PS->StartIndex)) RestartPlayerAtPlayerStart(PC,Starts[PS->StartIndex]);
    if(!PC->GetPawn())
    {
        PS->bReady=false;
        if(auto* C=Cast<ACampController>(PC)) C->ClientNotice(TEXT("Точка занята. Повтори вход."));
    }
    else UE_LOG(LogTemp,Display,TEXT("Camp spawn slot=%d class=%s"),PS->StartIndex,*PC->GetPawn()->GetClass()->GetName());
}
void ACampMode::StartForAll(ACampController* Sender)
{
    ACampState* GS=CastChecked<ACampState>(GameState);
    if(!Sender || !Sender->IsHost() || GS->bStarted) return;
    for(APlayerState* S:GS->PlayerArray)
        if(auto* PS=Cast<ACampPlayerState>(S);PS && PS!=Sender->GetPlayerState<ACampPlayerState>() && !PS->bReady)
        {Sender->ClientNotice(TEXT("Ждём готовности остальных игроков"));return;}
    Sender->GetPlayerState<ACampPlayerState>()->bReady=true;
    GS->bStarted=true;GS->ForceNetUpdate();
    for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if(auto* C=It->Get()) SpawnReady(C);
}
bool ACampController::IsHost() const { return HasAuthority() && IsLocalController(); }
void ACampController::ServerChoose_Implementation(bool Medic)
{
    if(auto* PS=GetPlayerState<ACampPlayerState>(); PS && !GetPawn())
    {PS->bMedic=Medic;PS->bReady=false;PS->ForceNetUpdate();}
}
void ACampController::ServerReady_Implementation()
{
    auto* PS=GetPlayerState<ACampPlayerState>();
    auto* GS=GetWorld()->GetGameState<ACampState>();
    auto* GM=GetWorld()->GetAuthGameMode<ACampMode>();
    if(!PS || !GS || !GM || GetPawn()) return;
    PS->bReady=GS->bStarted || !PS->bReady;
    PS->ForceNetUpdate();
    if(GS->bStarted) GM->SpawnReady(this);
}
void ACampController::ServerStart_Implementation()
{
    if(auto* GM=GetWorld()->GetAuthGameMode<ACampMode>()) GM->StartForAll(this);
}
void ACampController::ClientNotice_Implementation(const FString& Text)
{
    Notice=Text;NoticeUntil=FPlatformTime::Seconds()+3.;
}
void ACampMode::PlaceObjects()
{
    auto Place=[this](ECampUse Use,ECampItem Item,FVector P)
    {
        auto* A=GetWorld()->SpawnActorDeferred<ACampInteractable>(ACampInteractable::StaticClass(),FTransform(P),nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(A){A->Kind=Use;A->Item=Item;A->FinishSpawning(FTransform(P));}
        return A;
    };
    // Проём изолятора. Кнопка у косяка, обе точки управляют одной дверью.
    auto* Door=Place(ECampUse::Door,ECampItem::Empty,{3707,-6597,52});
    if(auto* Switch=Place(ECampUse::Button,ECampItem::Empty,{3936,-6586,166})) Switch->LinkedDoor=Door;
    Place(ECampUse::Pickup,ECampItem::Bandage,{3810,-6192,126.1});
    Place(ECampUse::Pickup,ECampItem::FirstAid,{2510,-6525,157.1});
    Place(ECampUse::Pickup,ECampItem::Iodine,{2550,-6515,157.1});
    Place(ECampUse::Pickup,ECampItem::Water,{-1850,-5960,125.85});
    Place(ECampUse::Pickup,ECampItem::Bandage,{3629,-6813,109.1});
}

