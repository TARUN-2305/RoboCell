#include "RoboCellGameMode.h"
#include "RoboCellSimSubsystem.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "RHIResources.h"
#include "Misc/Crc.h"

void ARoboCellHUD::DrawLab(const RoboCell::App& State) {
    const float Now=GetWorld()->GetTimeSeconds();
    if (!MapTexture || Now>=NextMapTime) {
        NextMapTime=Now+1.f/30;
        MapCounts=RoboCell::drawMiniMap(State,MapPixels);
        constexpr int Size=RoboCell::MapSize;
        uint32 Hash=FCrc::MemCrc32(MapPixels.data(),Size*Size*3);
        if (!MapTexture || Hash!=MapHash) {
            if (!MapTexture) {
                MapTexture=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8);
                MapTexture->Filter=TF_Nearest;
                MapTexture->SRGB=true;
                MapTexture->UpdateResource();
            }
            auto* Bytes=new uint8[Size*Size*4];
            for (int Y=0;Y<Size;++Y) for (int X=0;X<Size;++X) {
                auto Pixel=MapPixels.get(X,Size-1-Y);
                int Index=4*(Y*Size+X);
                Bytes[Index]=Pixel.b; Bytes[Index+1]=Pixel.g; Bytes[Index+2]=Pixel.r; Bytes[Index+3]=255;
            }
            static const FUpdateTextureRegion2D Region(0,0,0,0,Size,Size);
            MapTexture->UpdateTextureRegions(0,1,&Region,Size*4,4,Bytes,
                [](uint8* Data,const FUpdateTextureRegion2D*) { delete[] Data; });
            MapHash=Hash;
        }
    }
    float Width=FMath::Min(260.f,Canvas->ClipY*.36f);
    float X=Canvas->ClipX-Width-20, Y=Canvas->ClipY-Width-113;
    auto Panel=FLinearColor(.016f,.031f,.036f,.95f);
    DrawRect(Panel,X-6,Y-27,Width+12,Width+60);
    DrawText(FString::Printf(TEXT("%s   /   %s"), State.set.lineAlgo?TEXT("DDA"):TEXT("Bresenham"),
        State.set.clipAlgo?TEXT("Liang-Barsky"):TEXT("Cohen-Sutherland")),FLinearColor::White,X,Y-21);
    DrawTexture(MapTexture,X,Y,Width,Width,0,0,1,1);
    DrawText(FString::Printf(TEXT("In %d     Cut %d     Out %d"),MapCounts.accepted,MapCounts.cut,MapCounts.rejected),
        FLinearColor::White,X,Y+Width+6);
    const int J=State.arm.selectedJoint;
    const auto& Local=State.pose.local[J];
    const auto& World=State.pose.frame[J];
    DrawRect(Panel,20,110,272,281);
    auto DrawMatrix = [&](const TCHAR* Title, const auto& Matrix, float Top) {
        DrawText(Title,FLinearColor::White,32,Top);
        for (int Row=0; Row<4; ++Row)
            DrawText(FString::Printf(TEXT("% .3f      % .3f      % .3f      % .3f"),
                Matrix.at(Row,0),Matrix.at(Row,1),Matrix.at(Row,2),Matrix.at(Row,3)),
                FLinearColor::White,32,Top+18+Row*15);
    };
    DrawMatrix(TEXT("Local joint transform"),Local,115);
    DrawMatrix(TEXT("Composite world transform"),World,210);
    const float Angle=FMath::DegreesToRadians(State.arm.theta[RoboCell::J_BASE]);
    const float C=FMath::Cos(Angle), S=FMath::Sin(Angle);
    DrawText(TEXT("Top view base rotation"),FLinearColor::White,32,305);
    DrawText(FString::Printf(TEXT("% .3f      % .3f       0.000"),C,-S),FLinearColor::White,32,325);
    DrawText(FString::Printf(TEXT("% .3f      % .3f       0.000"),S,C),FLinearColor::White,32,340);
    DrawText(TEXT(" 0.000       0.000       1.000"),FLinearColor::White,32,355);
}
