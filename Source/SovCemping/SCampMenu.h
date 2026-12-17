#pragma once
#include "Engine/GameViewportClient.h"
#include "Brushes/SlateColorBrush.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SCompoundWidget.h"
#include "Interfaces/IPv4/IPv4Address.h"

class SCampMenu final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCampMenu) {}
        SLATE_ARGUMENT(UWorld*, MenuWorld)
        SLATE_ARGUMENT(TSharedPtr<FSlateDynamicImageBrush>, Background)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        PrimaryStyle.SetNormal(FSlateColorBrush(Gold))
            .SetHovered(FSlateColorBrush(FLinearColor(1.f,.67f,.31f)))
            .SetPressed(FSlateColorBrush(FLinearColor(.74f,.36f,.11f)));
        SecondaryStyle.SetNormal(FSlateColorBrush(FLinearColor(.014f,.034f,.036f,.88f)))
            .SetHovered(FSlateColorBrush(FLinearColor(.043f,.104f,.105f,.98f)))
            .SetPressed(FSlateColorBrush(FLinearColor(.021f,.064f,.067f)));
        World = Args._MenuWorld;
        Art = Args._Background;
        ChildSlot
        [
            SNew(SOverlay)
            + SOverlay::Slot()
            [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.005f,.016f,.017f)).Padding(0) ]
            + SOverlay::Slot()
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)
              [ SNew(SImage).Image(Art.Get()) ] ]
            + SOverlay::Slot()
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
              [ SNew(SBox).WidthOverride(1600).HeightOverride(900)
                [ SNew(SOverlay)
                  + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(108,0,0,0)
                  [ SAssignNew(Panel,SVerticalBox) ]
                  + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(108,0,0,44)
                  [ SNew(STextBlock).Text(FText::FromString(TEXT("ЛАГЕРЬ «СОЛНЕЧНЫЙ»    /    АВГУСТ 1991")))
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold",12)).ColorAndOpacity(Cream) ]
                ]
              ]
            ]
        ];
        Show(0);
    }
private:
    FButtonStyle PrimaryStyle, SecondaryStyle;
    TWeakObjectPtr<UWorld> World;
    TSharedPtr<FSlateDynamicImageBrush> Art;
    TSharedPtr<SVerticalBox> Panel;
    TSharedPtr<SEditableTextBox> Address;
    TSharedPtr<STextBlock> Error;
    const FLinearColor Cream = FLinearColor::FromSRGBColor(FColor(244,235,209));
    const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(236,177,100));

    void Label(const FString& Text, int32 Size, FLinearColor Color)
    {
        Panel->AddSlot().AutoHeight().Padding(0,0,0,12)
        [ SNew(STextBlock).Text(FText::FromString(Text)).Font(FCoreStyle::GetDefaultFontStyle("Bold",Size)).ColorAndOpacity(Color) ];
    }
    void Button(const FString& Text, TFunction<void()> Action, bool Primary=false)
    {
        Panel->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,9)
        [ SNew(SBox).WidthOverride(430).HeightOverride(58)
          [ SNew(SButton).HAlign(HAlign_Left).VAlign(VAlign_Center).ContentPadding(FMargin(22,4))
            .ButtonStyle(Primary ? &PrimaryStyle : &SecondaryStyle)
            .OnClicked_Lambda([Action=MoveTemp(Action)](){ auto Invoke=Action; Invoke(); return FReply::Handled(); })
            [ SNew(STextBlock).Text(FText::FromString(Text)).Font(FCoreStyle::GetDefaultFontStyle("Bold",17))
              .ColorAndOpacity(Primary ? FLinearColor(.014f,.021f,.02f) : Cream) ]
          ]
        ];
    }
    void Play(bool Host)
    {
        if (World.IsValid())
            UGameplayStatics::OpenLevel(World.Get(),FName(TEXT("/Game/Maps/L_Solnechny_Blockout")),true,
                Host ? TEXT("listen") : TEXT(""));
    }
    void Show(int32 Page)
    {
        Panel->ClearChildren();
        Label(TEXT("ПИОНЕРСКИЙ ЛАГЕРЬ"),15,Gold);
        Label(TEXT("СОЛНЕЧНЫЙ"),57,Cream);
        Panel->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,34)
        [ SNew(SBox).WidthOverride(84).HeightOverride(3)
          [ SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Gold) ] ];
        if (Page==0)
        {
            Button(TEXT("Играть"),[this]{Show(1);},true);
            Button(TEXT("Настройки"),[this]{Show(2);});
            Button(TEXT("Выход"),[this]{if(World.IsValid()) UKismetSystemLibrary::QuitGame(World.Get(),nullptr,EQuitPreference::Quit,false);});
            return;
        }
        if (Page==1)
        {
            Label(TEXT("ВЫБОР РЕЖИМА"),14,Gold);
            Button(TEXT("Одиночная игра"),[this]{Play(false);},true);
            Button(TEXT("Создать игру по сети"),[this]{Play(true);});
            Button(TEXT("Подключиться по IP"),[this]{Show(3);});
        }
        if (Page==2)
        {
            auto* Settings=UGameUserSettings::GetGameUserSettings();
            if (Settings)
            {
                static const TCHAR* Levels[]={TEXT("Низкое"),TEXT("Среднее"),TEXT("Высокое"),TEXT("Эпическое"),TEXT("Кино")};
                const int32 Q=Settings->GetOverallScalabilityLevel();
                Label(TEXT("НАСТРОЙКИ ГРАФИКИ"),14,Gold);
                Button(FString(TEXT("Качество     "))+(Q>=0 && Q<5 ? Levels[Q] : TEXT("Своё")),
                    [this,Settings,Q]{Settings->SetOverallScalabilityLevel((Q+1)%5);Settings->ApplySettings(false);Show(2);});
                Button(Settings->IsVSyncEnabled()?TEXT("V-Sync    Вкл"):TEXT("V-Sync    Выкл"),
                    [this,Settings]{Settings->SetVSyncEnabled(!Settings->IsVSyncEnabled());Settings->ApplySettings(false);Show(2);});
                const int32 Limit=FMath::RoundToInt(Settings->GetFrameRateLimit());
                Button(Limit>0?FString::Printf(TEXT("Частота кадров    %d"),Limit):FString(TEXT("Частота кадров    Без лимита")),
                    [this,Settings,Limit]{Settings->SetFrameRateLimit(Limit==30?60:Limit==60?90:Limit==90?120:Limit==120?0:30);Settings->ApplySettings(false);Show(2);});
            }
        }
        if (Page==3)
        {
            Label(TEXT("АДРЕС ХОСТА IPv4   /   ПОРТ 7777"),14,Gold);
            Panel->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,10)
            [ SNew(SBox).WidthOverride(430).HeightOverride(54)
              [ SAssignNew(Address,SEditableTextBox).HintText(FText::FromString(TEXT("192.168.1.10"))).Font(FCoreStyle::GetDefaultFontStyle("Regular",18)) ] ];
            Panel->AddSlot().AutoHeight()[ SAssignNew(Error,STextBlock).ColorAndOpacity(Gold) ];
            Button(TEXT("Подключиться"),[this]{
                FIPv4Address IP;
                if (!FIPv4Address::Parse(Address->GetText().ToString().TrimStartAndEnd(),IP))
                { Error->SetText(FText::FromString(TEXT("Проверь адрес IPv4")));return; }
                if (World.IsValid())
                    if(auto* PC=World->GetFirstPlayerController()) PC->ClientTravel(IP.ToString()+TEXT(":7777"),TRAVEL_Absolute);
            },true);
        }
        Button(TEXT("Назад"),[this,Page]{Show(Page==3?1:0);});
    }
};
