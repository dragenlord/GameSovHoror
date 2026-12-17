#include "CampPlay.h"
#include "CampInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

class SCampLobby final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCampLobby) {}
      SLATE_ARGUMENT(ACampController*,OwnerPC)
    SLATE_END_ARGS()
    TWeakObjectPtr<ACampController> Owner;
    TSharedPtr<FSlateDynamicImageBrush> Portraits;
    FButtonStyle Style;
    const FLinearColor Cream=FLinearColor::FromSRGBColor(FColor(245,236,215));
    const FLinearColor Gold=FLinearColor::FromSRGBColor(FColor(237,177,102));
    const FLinearColor Ink=FLinearColor(.006,.016,.018);
    ACampPlayerState* Me() const {return Owner.IsValid()?Owner->GetPlayerState<ACampPlayerState>():nullptr;}
    ACampState* State() const {return Owner.IsValid() && Owner->GetWorld()?Owner->GetWorld()->GetGameState<ACampState>():nullptr;}
    bool Selected(bool Medic) const {return (Me() && Me()->bMedic)==Medic;}
    TSharedRef<SWidget> Label(const TCHAR* S,int Size,FLinearColor Color)
    {
        return SNew(STextBlock).Text(FText::FromString(S)).ColorAndOpacity(Color).Font(FCoreStyle::GetDefaultFontStyle("Bold",Size));
    }
    TSharedRef<SWidget> Choice(bool Medic)
    {
        return SNew(SButton).ButtonStyle(&Style).ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
        .OnClicked_Lambda([this,Medic]{if(Owner.IsValid())Owner->ServerChoose(Medic);return FReply::Handled();})
        [ SNew(SVerticalBox)
          + SVerticalBox::Slot().AutoHeight()
          [ SNew(SBox).HeightOverride(340) ]
          + SVerticalBox::Slot().FillHeight(1)
          [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor_Lambda([this,Medic]{return Selected(Medic)?FSlateColor(Gold):FSlateColor(FLinearColor(.026,.058,.06));})
            .Padding(17)
            [ SNew(SVerticalBox)
              + SVerticalBox::Slot().AutoHeight()
              [ SNew(STextBlock).Text_Lambda([this,Medic]{
                    return FText::FromString(FString(Medic?TEXT("НАСТЯ"):TEXT("ВИТАЛИЙ"))+(Selected(Medic)?TEXT("   /   ВЫБРАНО"):TEXT("")));})
                .ColorAndOpacity_Lambda([this,Medic]{return FSlateColor(Selected(Medic)?Ink:Cream);})
                .Font(FCoreStyle::GetDefaultFontStyle("Bold",17)) ]
              + SVerticalBox::Slot().AutoHeight().Padding(0,7,0,9)
              [ SNew(STextBlock).Text(FText::FromString(Medic?TEXT("Работница лазарета"):TEXT("Вожатый")))
                .ColorAndOpacity_Lambda([this,Medic]{return FSlateColor(Selected(Medic)?Ink:Cream);})
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",15)) ]
              + SVerticalBox::Slot().AutoHeight()
              [ SNew(STextBlock).Text(FText::FromString(Medic?TEXT("Термос · Аптечка · Бинты ×2"):TEXT("Фонарик · Свисток · Ключ от кладовки")))
                .ColorAndOpacity_Lambda([this,Medic]{return FSlateColor(Selected(Medic)?Ink:Cream);})
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",12)) ]
            ]
          ]
        ];
    }
    FText Roster() const
    {
        FString List;
        if(auto* GS=State())
        for(APlayerState* Base:GS->PlayerArray)
        {
            auto* PS=Cast<ACampPlayerState>(Base);
            if(!PS || PS->IsInactive())continue;
            FString Name=PS->GetPlayerName().Left(15);
            if(Name.IsEmpty())Name=FString::Printf(TEXT("Игрок %d"),PS->StartIndex+1);
            List+=FString::Printf(TEXT("%s%s — %s\n%s\n\n"),*Name,PS==Me()?TEXT(" (вы)"):TEXT(""),PS->bMedic?TEXT("Настя"):TEXT("Виталий"),
              PS->GetPawn()?TEXT("В игре"):PS->bReady?TEXT("Готов"):TEXT("Выбирает"));
        }
        return FText::FromString(List);
    }
    void Construct(const FArguments& Args)
    {
        Owner=Args._OwnerPC;
        const FName File(*(FPaths::ProjectContentDir()/TEXT("Loading/Heroes.png")));
        const FIntPoint Size=FSlateApplication::Get().GetRenderer()->GenerateDynamicImageResource(File);
        if(Size.X>0) Portraits=MakeShared<FSlateDynamicImageBrush>(File,FVector2D(Size.X,Size.Y));
        Style.SetNormal(FSlateColorBrush(FLinearColor::Transparent))
             .SetHovered(FSlateColorBrush(FLinearColor(1,.83,.5,.08)))
             .SetPressed(FSlateColorBrush(FLinearColor(1,.83,.5,.15)));
        ChildSlot
        [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink).Padding(0)
          [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
            [ SNew(SBox).WidthOverride(1280).HeightOverride(720)
              [ SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(64,39,0,7)
                [ Label(TEXT("СОЛНЕЧНЫЙ     /     АВГУСТ 1991"),13,Gold) ]
                + SVerticalBox::Slot().AutoHeight().Padding(64,0,0,23)
                [ Label(TEXT("Выбор персонажа"),31,Cream) ]
                + SVerticalBox::Slot().AutoHeight().Padding(64,0,64,0)
                [ SNew(SBox).HeightOverride(465)
                  [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth()
                    [ SNew(SBox).WidthOverride(680)
                      [ SNew(SOverlay)
                        + SOverlay::Slot().VAlign(VAlign_Top)
                        [ SNew(SBox).HeightOverride(340)[ SNew(SImage).Image(Portraits.Get()) ] ]
                        + SOverlay::Slot()
                        [ SNew(SHorizontalBox)
                          + SHorizontalBox::Slot()[Choice(false)]
                          + SHorizontalBox::Slot()[Choice(true)] ]
                      ]
                    ]
                    + SHorizontalBox::Slot().Padding(42,0,0,0)
                    [ SNew(SVerticalBox)
                      + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,20)
                      [ Label(TEXT("ОТРЯД    /    ДО 4 ИГРОКОВ"),15,Gold) ]
                      + SVerticalBox::Slot().FillHeight(1)
                      [ SNew(STextBlock).Text(this,&SCampLobby::Roster).ColorAndOpacity(Cream).Font(FCoreStyle::GetDefaultFontStyle("Regular",15)) ]
                      + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,14)
                      [ SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(Gold).Font(FCoreStyle::GetDefaultFontStyle("Regular",14))
                        .Text_Lambda([this]{
                            if(!Owner.IsValid())return FText::GetEmpty();
                            if(Owner->NoticeUntil>FPlatformTime::Seconds())return FText::FromString(Owner->Notice);
                            if(Owner->GetNetMode()==NM_Standalone)return FText::FromString(TEXT("Одиночная игра"));
                            auto* GI=Cast<UCampInstance>(Owner->GetGameInstance());
                            return GI?FText::FromString(GI->Status):FText::GetEmpty();}) ]
                      + SVerticalBox::Slot().AutoHeight()
                      [ SNew(SBox).HeightOverride(60)
                        [ SNew(SButton).ButtonStyle(&Style).ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
                          .OnClicked_Lambda([this]{
                              if(Owner.IsValid()){
                                  if(Owner->IsHost() && State() && !State()->bStarted) Owner->ServerStart();
                                  else Owner->ServerReady();
                              }
                              return FReply::Handled();})
                          [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Gold)
                            .HAlign(HAlign_Center).VAlign(VAlign_Center)
                            [ SNew(STextBlock).ColorAndOpacity(Ink).Font(FCoreStyle::GetDefaultFontStyle("Bold",17))
                              .Text_Lambda([this]{
                                if(State() && State()->bStarted)return FText::FromString(TEXT("Войти в игру"));
                                if(Owner.IsValid() && Owner->IsHost())return FText::FromString(TEXT("Старт"));
                                return FText::FromString(Me() && Me()->bReady?TEXT("Отменить готовность"):TEXT("Готов"));}) ]
                          ]
                        ]
                      ]
                    ]
                  ]
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(64,25,0,0)
                [ Label(TEXT("Одинаковые персонажи разрешены.   Характеристики обеих ролей совпадают."),13,Cream) ]
              ]
            ]
          ]
        ];
    }
};
void ACampController::BeginPlay()
{
    Super::BeginPlay();
    if(PlayerCameraManager){PlayerCameraManager->ViewPitchMin=-80;PlayerCameraManager->ViewPitchMax=80;}
}
void ACampController::PlayerTick(float Delta)
{
    Super::PlayerTick(Delta);
    if(!IsLocalController() || !GetWorld() || !GetWorld()->GetGameViewport())return;
    if(GetPawn()){CloseLobby();return;}
    if(Lobby || !GetPlayerState<ACampPlayerState>() || UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("Entry"))return;
    Lobby=SNew(SCampLobby).OwnerPC(this);
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(Lobby.ToSharedRef(),120);
    SetInputMode(FInputModeUIOnly().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    SetShowMouseCursor(true);
}
void ACampController::CloseLobby()
{
    if(!Lobby)return;
    if(GetWorld() && GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Lobby.ToSharedRef());
    Lobby.Reset();SetShowMouseCursor(false);SetInputMode(FInputModeGameOnly());
}
void ACampController::EndPlay(const EEndPlayReason::Type Reason){CloseLobby();Super::EndPlay(Reason);}

