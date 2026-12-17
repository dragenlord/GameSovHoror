#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "CampInstance.generated.h"

UCLASS()
class SOVCEMPING_API UCampInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;
    void Advertise();
    FString Status;
private:
    IOnlineSessionPtr Sessions;
    FDelegateHandle Created, Accepted, Joined;
    void Invitation(bool Ok, int32 User, FUniqueNetIdPtr Id, const FOnlineSessionSearchResult& Result);
    void OnJoined(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
    void OnCreated(FName SessionName, bool Ok);
};

