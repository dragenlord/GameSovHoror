#include "CampPlay.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"

namespace
{
// Поверхность вращения с эллиптическим сечением.
struct FCampShape
{
    TArray<FVector> P,N;
    TArray<int32> I;
    TArray<FLinearColor> C;
    TArray<FVector2D> UV;
    void Form(FVector A,FVector B,double X,double Y,uint32 RGB,bool Round=false)
    {
        const FVector Z=(B-A).GetSafeNormal();
        const FVector R=(FMath::Abs(Z.Z)>.95?FVector::RightVector:FVector::UpVector).Cross(Z).GetSafeNormal();
        const FVector S=Z.Cross(R);
        const int32 Count=16,Rows=Round?10:3;
        const FLinearColor Color=FLinearColor::FromSRGBColor(FColor(RGB>>16,(RGB>>8)&255,RGB&255));
        for(int32 j=0;j<=Rows;j++)
        {
            double F=double(j)/Rows,T=PI*F;
            double H=Round?(1-FMath::Cos(T))*.5:(j<2?0.:1.);
            double W=Round?FMath::Sin(T):(j==0||j==Rows?0.:1.);
            for(int32 k=0;k<Count;k++)
            {
                double U=double(k)/Count,V=2*PI*U;
                FVector D=R*FMath::Cos(V),E=S*FMath::Sin(V);
                int32 a=P.Add(A+(B-A)*H+(D*X+E*Y)*W);
                FVector Normal=(D/X+E/Y)*W-Z*(Round?2*FMath::Cos(T)/(B-A).Size():(W?0:(H? -1:1)));
                N.Add(Normal.GetSafeNormal());C.Add(Color);UV.Add({U,F});
                if(j){int32 b=k==Count-1?a-k:a+1;I.Append({a-Count,a,b,a-Count,b,b-Count});}
            }
        }
    }
    void Oval(double X,double Y,double Z,double A,double B,double H,uint32 Color)
    {Form({X,Y,Z-H},{X,Y,Z+H},A,B,Color,true);}
    void Rod(FVector A,FVector B,double Radius,uint32 Color){Form(A,B,Radius,Radius,Color);}
};
}

void ACampCharacter::BuildBody()
{
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SovCamp/SolnechnyHall/M_Hall_Smalt.M_Hall_Smalt"));
    if(!Mat)Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineDebugMaterials/VertexColorViewMode_ColorOnly.VertexColorViewMode_ColorOnly"));
    FCampShape B;
    auto Finish=[&](FVector Offset,bool First=false,bool Camera=false)
    {
        auto* M=NewObject<UProceduralMeshComponent>(this);
        M->SetupAttachment(Camera?static_cast<USceneComponent*>(Eyes.Get()):GetRootComponent());
        M->SetRelativeLocation(Offset);
        M->SetOnlyOwnerSee(First);M->SetOwnerNoSee(!First);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);M->SetCastShadow(!First);
        M->CreateMeshSection_LinearColor(0,B.P,B.I,B.N,B.UV,B.C,{},false,false);
        M->SetMaterial(0,Mat);M->RegisterComponent();Limbs.Add(M);
        B=FCampShape();
    };
    const bool Med=IsMedic();
    const uint32 Cloth=Med?0xe3e5da:0xd59939,Trim=Med?0x772d37:0x254942,Skin=0xda9871,
        Hair=Med?0x70382a:0x452a21,Black=0x251e1d,Pack=0x525942,Steel=0xc5c8bb;
    auto Flask=[&](double X,double Y,double Z)
    {
        B.Form({X,Y,Z-12},{X,Y,Z+10},4,4,0x245654);
        for(double h:{-12.,8.,10.})B.Rod({X,Y,Z+h},{X,Y,Z+h+1},4.2,Steel);
        B.Rod({X,Y,Z+11},{X,Y,Z+15},3.8,Black);
    };
    for(int s:{-1,1})
    {
        B.Oval(0,0,-20,9,9,26,0x35414a);
        B.Form({0,0,-80},{0,0,-36},6,7,0x35414a);
        B.Oval(5,0,-81,14,7,6,Black);
        B.Form({5,0,-86},{5,0,-83},14,7,0x514433);
        Finish({0,s*9.,-4});
    }
    for(int s:{-1,1})
    {
        B.Oval(0,0,-10,8,7,18,Cloth);
        B.Rod({0,0,-21},{0,0,-33},5.6,Med?Cloth:Skin);
        FVector Hand(Med&&s>0?24:7,0,Med&&s>0?-39:-59);
        B.Rod({0,0,-32},Hand,4.7,Med?Cloth:Skin);
        B.Oval(Hand.X,0,Hand.Z,5,4,7,Skin);
        if(Med&&s>0)Flask(29,0,-38);
        Finish({0,22.*s,48});
    }
    for(int s:{-1,1})
    {
        double y=s*3.;
        B.Rod({-8,0,-7},{15,y,-14},6.6,Cloth);
        B.Rod({14,y,-14},{39,-y,-3},4.7,Med?Cloth:Skin);
        B.Rod({36,-y,-4},{39,-y,-3},4.9,Trim);
        B.Oval(42,-y,-2,6,4,4,Skin);
        for(int k=0;k<4;k++)B.Oval(45,-y+s*1.6,-5+2*k,3.8,2,1.2,Skin);
        B.Oval(41,-y-s*3.,1,4,1.8,2,Skin);
        if(Med&&s>0)Flask(45,-y-3,0);
        Finish({0,s*22.,-18},true,true);
    }
    for(bool First:{true,false})
    {
        B.Form({0,0,Med?-29.:0.},{0,0,43},12,18,Cloth);
        B.Oval(0,0,42,12,22,12,Cloth);
        B.Oval(8,0,47,5,9,7,Trim);
        for(int s:{-1,1})
        {
            B.Rod({5,15.*s,52},{11,12.*s,22},2.4,Med?Cloth:Pack);
            B.Rod({12,8.*s,49},{13,0,25},Med?2.:.55,Med?0xf9f8ed:Black);
        }
        if(Med)
        {
            for(int k=0;k<5;k++)B.Oval(12,0,21-9*k,1,1,1,Steel);
            B.Rod({10,-13,50},{12,17,-2},1.7,Pack);
            B.Oval(5,20,-7,14,6,11,Pack);
            B.Rod({5,26,-13},{5,26,-1},1.6,0xc53327);
            B.Rod({-1,26,-7},{11,26,-7},1.6,0xc53327);
        }
        else
        {
            B.Oval(-15,0,24,10,17,26,Pack);B.Oval(-23,0,15,6,13,11,Trim);
            B.Rod({14,0,20},{14,0,26},1.5,Steel);B.Oval(14,0,20,2,2,2,Steel);
            B.Oval(11,-10,37,2,3,3,Trim);
        }
        if(!First)
        {
            B.Rod({0,0,49},{0,0,65},7,Skin);
            B.Oval(1,0,69,11,10,15,Skin);B.Oval(-3,0,75,12,11,12,Hair);
            B.Oval(6,0,80,7,10,5,Hair);
            if(Med)B.Oval(-14,0,77,8,8,8,Hair);
            for(int s:{-1,1})
            {
                B.Oval(0,10*s,68,2,2,3,Skin);
                B.Oval(11,4*s,70,1,2.1,1.2,0xf4e8d8);B.Oval(12,4*s,70,.6,.9,1,Black);
                B.Oval(11,4*s,73,1,2.7,.6,Hair);
            }
            B.Oval(12,0,67,2,1.6,3,Skin);B.Oval(11,0,62,1,3,.6,0x92483b);
        }
        Finish(FVector::ZeroVector,First);
    }
}

void ACampCharacter::Animate(float Delta)
{
    if(Limbs.Num()<8)return;
    const float Speed=GetVelocity().Size2D();
    Phase+=Delta*(Speed*.018f+3);
    const float Stride=GetCharacterMovement()->IsFalling()?16:FMath::Sin(Phase)*FMath::Min(34.f,Speed*.06f);
    for(int i=0;i<2;++i)
    {
        float A=i?Stride:-Stride;
        Limbs[i]->SetRelativeRotation(FRotator(A,0,0));
        Limbs[i+2]->SetRelativeRotation(FRotator(-A*.75f,0,0));
        Limbs[i+4]->SetRelativeRotation(FRotator(A*.09f,0,0));
    }
}

