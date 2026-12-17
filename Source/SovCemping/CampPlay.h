#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "CampPlay.generated.h"

class UCameraComponent;
class UProceduralMeshComponent;
class ACampInteractable;

UENUM(BlueprintType)
enum class ECampItem : uint8 { Empty, Flashlight, Whistle, StoreKey, Thermos, FirstAid, Bandage, Water, Iodine };

USTRUCT(BlueprintType)
struct FCampSlot
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) ECampItem Item = ECampItem::Empty;
    UPROPERTY(BlueprintReadOnly) int32 Count = 0;
};

UCLASS()
class SOVCEMPING_API ACampPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated,BlueprintReadOnly) bool bMedic = false;
    UPROPERTY(Replicated,BlueprintReadOnly) bool bReady = false;
    UPROPERTY(Replicated,BlueprintReadOnly) int32 StartIndex = -1;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
};

UCLASS()
class SOVCEMPING_API ACampState : public AGameStateBase
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated,BlueprintReadOnly) bool bStarted = false;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
};

UCLASS()
class SOVCEMPING_API ACampController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float Delta) override;
    UFUNCTION(Server,Reliable) void ServerChoose(bool Medic);
    UFUNCTION(Server,Reliable) void ServerReady();
    UFUNCTION(Server,Reliable) void ServerStart();
    UFUNCTION(Client,Reliable) void ClientNotice(const FString& Text);
    FString Notice;
    double NoticeUntil = 0;
    bool IsHost() const;
private:
    TSharedPtr<SWidget> Lobby;
    void CloseLobby();
};

UCLASS()
class SOVCEMPING_API ACampMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACampMode();
    virtual void BeginPlay() override;
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& Id,FString& Error) override;
    virtual APlayerController* Login(UPlayer* NewPlayer,ENetRole RoleIn,const FString& Portal,const FString& Options,const FUniqueNetIdRepl& Id,FString& Error) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* PC) override;
    virtual UClass* GetDefaultPawnClassForController_Implementation(AController* PC) override;
    virtual void RestartPlayer(AController* PC) override;
    void StartForAll(ACampController* Sender);
    void SpawnReady(AController* PC);
private:
    UPROPERTY() TArray<TObjectPtr<AActor>> Starts;
    void CacheStarts();
    void PlaceObjects();
};

UCLASS()
class SOVCEMPING_API ACampCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ACampCharacter();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UCameraComponent> Eyes;
    UPROPERTY(Replicated,BlueprintReadOnly) float Health = 100.f;
    UPROPERTY(Replicated,BlueprintReadOnly) TArray<FCampSlot> Slots;
    UPROPERTY(ReplicatedUsing=OnRep_Run,BlueprintReadOnly) bool bRunning = false;
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    bool AddItem(ECampItem Item,int32 Count);
    ACampInteractable* Target() const;
    bool IsMedic() const;
    UFUNCTION(Server,Reliable) void ServerUse(ACampInteractable* Object);
    UFUNCTION(Server,Reliable) void ServerRun(bool Enabled);
    UFUNCTION() void OnRep_Run();
private:
    void Use();
    void RunOn();
    void RunOff();
    void LookX(float V);
    void LookY(float V);
    void BuildBody();
    void Animate(float Delta);
    TArray<UProceduralMeshComponent*> Limbs;
    float Phase=0;
    double LastUse=-1;
};

UCLASS()
class SOVCEMPING_API AVitaliyCharacter : public ACampCharacter
{
    GENERATED_BODY()
};
UCLASS()
class SOVCEMPING_API ANastyaCharacter : public ACampCharacter
{
    GENERATED_BODY()
};

UENUM(BlueprintType)
enum class ECampUse : uint8 { Pickup, Door, Button };

UCLASS(Blueprintable)
class SOVCEMPING_API ACampInteractable : public AActor
{
    GENERATED_BODY()
public:
    ACampInteractable();
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Visual;
    UPROPERTY(EditAnywhere,ReplicatedUsing=Refresh,BlueprintReadOnly) ECampUse Kind = ECampUse::Pickup;
    UPROPERTY(EditAnywhere,ReplicatedUsing=Refresh,BlueprintReadOnly) ECampItem Item = ECampItem::Water;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) TObjectPtr<ACampInteractable> LinkedDoor;
    UPROPERTY(ReplicatedUsing=Refresh,BlueprintReadOnly) bool bActive = false;
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UFUNCTION() void Refresh();
    void Activate(ACampCharacter* Who);
    FString Prompt() const;
private:
    bool bTaken=false;
    float Angle=0;
};
UCLASS()
class SOVCEMPING_API ACampHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

