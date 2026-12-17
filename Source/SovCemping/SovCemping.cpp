#include "SovCemping.h"
#include "Modules/ModuleManager.h"
#include "MoviePlayer.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#include "SCampMenu.h"
#include "TimerManager.h"

class FSovCempingModule final : public FDefaultGameModuleImpl
{
    TSharedPtr<FSlateDynamicImageBrush> Photograph;
    FDelegateHandle PrepareHandle;

    void LoadArt()
    {
        if (!FSlateApplication::IsInitialized()) return;
        // Загружаем один раз и удерживаем кисть между переходами.
        if (!Photograph)
        {
            const FName File(*(FPaths::ProjectContentDir() / TEXT("Loading/CampNight.png")));
            const FIntPoint Size = FSlateApplication::Get().GetRenderer()->GenerateDynamicImageResource(File);
            if (Size.X > 0 && Size.Y > 0)
                Photograph = MakeShared<FSlateDynamicImageBrush>(File, FVector2D(Size.X, Size.Y));
            else
                UE_LOG(LogTemp, Warning, TEXT("Camp loading image unavailable: %s"), *File.ToString());
        }
    }

    TSharedPtr<SCampMenu> Menu;
    TWeakObjectPtr<UGameViewportClient> MenuViewport;

    void WorldLoaded(UWorld* World)
    {
        if (!World || !World->IsGameWorld() || World->GetNetMode()==NM_DedicatedServer) return;
        auto* Viewport = World->GetGameViewport();
        if (!Viewport) return;
        if (Menu && MenuViewport.Get()==Viewport)
        {
            Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
            Menu.Reset();
            MenuViewport.Reset();
            if (auto* Player=World->GetFirstPlayerController())
            {
                Player->SetShowMouseCursor(false);
                Player->SetInputMode(FInputModeGameOnly());
            }
        }
        if (UGameplayStatics::GetCurrentLevelName(World,true)!=TEXT("Entry") || World->GetNetMode()!=NM_Standalone) return;
        // Ждём первого кадра карты, чтобы экран загрузки освободил фокус.
        World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(World,[this,World]()
        {
            auto* Player=World->GetFirstPlayerController();
            auto* Client=World->GetGameViewport();
            if (!Client || !Player || !Player->IsLocalController() || Menu) return;
            LoadArt();
            MenuViewport=Client;
            Menu=SNew(SCampMenu).MenuWorld(World).Background(Photograph);
            Client->AddViewportWidgetContent(Menu.ToSharedRef(),100);
            Player->SetShowMouseCursor(true);
            Player->SetInputMode(FInputModeUIOnly().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        }));
    }

    void PrepareScreen()
    {
        if (!FSlateApplication::IsInitialized() || !GetMoviePlayer()) return;
        LoadArt();
        const FLinearColor Cream = FLinearColor::FromSRGBColor(FColor(244,235,209));
        const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(236,177,100));
        FLoadingScreenAttributes Screen;
        Screen.bAutoCompleteWhenLoadingCompletes = true;
        Screen.bMoviesAreSkippable = false;
        Screen.WidgetLoadingScreen =
            SNew(SOverlay)
            + SOverlay::Slot()
            [ SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FLinearColor(0.004f,0.011f,0.012f)) ]
            + SOverlay::Slot()
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)
              [ SNew(SImage).Image(Photograph.Get()) ] ]
            + SOverlay::Slot()
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
              [ SNew(SBox).WidthOverride(1600).HeightOverride(900)
                [ SNew(SOverlay)
                  + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(108,0,0,45)
                  [ SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [ SNew(STextBlock).Text(NSLOCTEXT("Camp","Season","ПИОНЕРСКИЙ ЛАГЕРЬ    /    АВГУСТ 1991"))
                      .Font(FCoreStyle::GetDefaultFontStyle("Bold",14)).ColorAndOpacity(Gold) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,20)
                    [ SNew(STextBlock).Text(NSLOCTEXT("Camp","Name","СОЛНЕЧНЫЙ"))
                      .Font(FCoreStyle::GetDefaultFontStyle("Bold",61)).ColorAndOpacity(Cream) ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
                    [ SNew(SBox).WidthOverride(86).HeightOverride(3)
                      [ SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Gold) ] ]
                  ]
                  + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(108,0,0,70)
                  [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [ SNew(STextBlock).Text(NSLOCTEXT("Camp","Loading","ЗАГРУЗКА"))
                      .Font(FCoreStyle::GetDefaultFontStyle("Bold",15)).ColorAndOpacity(Cream) ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(12,0,0,0).VAlign(VAlign_Center)
                    [ SNew(SThrobber).NumPieces(3) ]
                  ]
                ]
              ]
            ];
        GetMoviePlayer()->SetupLoadingScreen(Screen);
    }

public:
    void StartupModule() override
    {
        FCoreUObjectDelegates::PostLoadMapWithWorld.AddRaw(this,&FSovCempingModule::WorldLoaded);
        if (!IsRunningDedicatedServer() && !IsRunningCommandlet() && IsMoviePlayerEnabled() && GetMoviePlayer())
            PrepareHandle = GetMoviePlayer()->OnPrepareLoadingScreen().AddRaw(this, &FSovCempingModule::PrepareScreen);
    }
    void ShutdownModule() override
    {
        FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
        if (Menu && MenuViewport.IsValid()) MenuViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
        Menu.Reset();
        if (PrepareHandle.IsValid() && GetMoviePlayer())
            GetMoviePlayer()->OnPrepareLoadingScreen().Remove(PrepareHandle);
        Photograph.Reset();
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FSovCempingModule, SovCemping, "SovCemping");
