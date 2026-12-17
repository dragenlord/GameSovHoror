#include "CampInstance.h"
#include "OnlineSubsystem.h"
#include "Engine/Engine.h"
#include "OnlineSessionSettings.h"
#include "GameFramework/PlayerController.h"

void UCampInstance::Init()
{
    Super::Init();
    IOnlineSubsystem* OSS=IOnlineSubsystem::Get();
    if (!OSS || OSS->GetSubsystemName()!=FName(TEXT("STEAM")))
    {
        // Без Steam выбираем IP до открытия первой карты.
        if(GEngine) for(auto& D:GEngine->NetDriverDefinitions)
            if(D.DefName==NAME_GameNetDriver) D.DriverClassName=D.DriverClassNameFallback;
        Status=TEXT("Локальная сеть  /  IPv4");
        return;
    }
    Sessions=OSS->GetSessionInterface();
    if (!Sessions.IsValid()) return;
    Created=Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this,&UCampInstance::OnCreated));
    Accepted=Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateUObject(this,&UCampInstance::Invitation));
    Joined=Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this,&UCampInstance::OnJoined));
    Status=TEXT("Steam");
}
void UCampInstance::Advertise()
{
    if (!Sessions || Sessions->GetNamedSession(NAME_GameSession)) return;
    FOnlineSessionSettings S;
    S.NumPublicConnections=4;
    S.bIsLANMatch=false;
    S.bAllowJoinInProgress=true;
    S.bShouldAdvertise=true;
    S.bUsesPresence=true;
    S.bUseLobbiesIfAvailable=true;
    S.bAllowInvites=true;
    S.bAllowJoinViaPresence=true;
    S.bAllowJoinViaPresenceFriendsOnly=true;
    S.Set(FName(TEXT("CAMPBUILD")),FString(TEXT("Solar91-1")),EOnlineDataAdvertisementType::ViaOnlineService);
    Status=TEXT("Создание лобби Steam…");
    if (!Sessions->CreateSession(0,NAME_GameSession,S)) OnCreated(NAME_GameSession,false);
}
void UCampInstance::OnCreated(FName SessionName,bool Ok)
{
    if (SessionName==NAME_GameSession) Status=Ok?TEXT("Steam  /  Пригласить друзей · Shift+Tab"):TEXT("Ошибка создания лобби Steam");
}
void UCampInstance::Invitation(bool Ok,int32 User,FUniqueNetIdPtr Id,const FOnlineSessionSearchResult& Result)
{
    FString Build;
    if (!Ok || !Sessions || !Result.IsValid() || Sessions->GetNamedSession(NAME_GameSession)) return;
    if (!Result.Session.SessionSettings.Get(FName(TEXT("CAMPBUILD")),Build) || Build!=TEXT("Solar91-1")) return;
    Sessions->JoinSession(User,NAME_GameSession,Result);
}
void UCampInstance::OnJoined(FName SessionName,EOnJoinSessionCompleteResult::Type Result)
{
    FString Address;
    if (SessionName!=NAME_GameSession || !Sessions) return;
    if (Result==EOnJoinSessionCompleteResult::Success && Sessions->GetResolvedConnectString(SessionName,Address))
    {
        if(auto* PC=GetFirstLocalPlayerController()) PC->ClientTravel(Address,TRAVEL_Absolute);
    }
    else Status=TEXT("Не удалось подключиться к Steam");
}
void UCampInstance::Shutdown()
{
    if(Sessions)
    {
        Sessions->ClearOnCreateSessionCompleteDelegate_Handle(Created);
        Sessions->ClearOnSessionUserInviteAcceptedDelegate_Handle(Accepted);
        Sessions->ClearOnJoinSessionCompleteDelegate_Handle(Joined);
        if(Sessions->GetNamedSession(NAME_GameSession)) Sessions->DestroySession(NAME_GameSession);
        Sessions.Reset();
    }
    Super::Shutdown();
}

