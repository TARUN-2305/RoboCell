#include "RoboCellSky.h"
#include "RoboCellEnvironment.h"
#include "RoboCellSimSubsystem.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "RoboCell/game/Workshop.h"

ARoboCellSky::ARoboCellSky() {
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Sky")));
    auto Light=[&](const TCHAR* Name) {
        auto* L=CreateDefaultSubobject<UDirectionalLightComponent>(Name);
        L->SetupAttachment(GetRootComponent());
        L->SetMobility(EComponentMobility::Movable);
        L->SetCastShadows(false);
        return L;
    };
    Sun=Light(TEXT("Sun"));
    Moon=Light(TEXT("Moon"));
    Fill=Light(TEXT("Fill"));
    BackFill=Light(TEXT("BackFill"));
    Fog=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
    Fog->SetupAttachment(GetRootComponent());
}

void ARoboCellSky::Setup(UEnvironmentThemeAsset* Night,UEnvironmentThemeAsset* Day,float NightFillScale) {
    NightTheme=Night;
    DayTheme=Day?Day:Night;
    NightFill=NightFillScale;
    // The sun and the moon both light the sky atmosphere; the moon is its second light.
    Sun->SetAtmosphereSunLight(true);
    Sun->SetAtmosphereSunLightIndex(0);
    Moon->SetAtmosphereSunLight(true);
    Moon->SetAtmosphereSunLightIndex(1);
    Moon->SetRelativeRotation(FRotator(Night->SunPitch,-35,0));   // where the play-test 3 night look was tuned
    Moon->SetLightColor(Night->SunColor);
    Fill->SetRelativeRotation(FRotator(-24,155,0));
    BackFill->SetRelativeRotation(FRotator(-24,-25,0));
    BackFill->SetLightColor(Night->FillColor);
    Applied=-100;
    ShadowsSet=false;
}

float ARoboCellSky::ShownHour(const RoboCell::Workshop& W) {
    float Pinned;
    return FParse::Value(FCommandLine::Get(),TEXT("SkyAt="),Pinned)?FMath::Fmod(FMath::Max(0.f,Pinned),24.f):RoboCell::clockHour(W);
}

float ARoboCellSky::SunHeight(float Hour,float Sunrise,float Sunset) {
    const float Day=Sunset-Sunrise;
    if (Hour>=Sunrise && Hour<=Sunset) return 55.f*FMath::Sin(PI*(Hour-Sunrise)/Day);
    const float Night=24.f-Day;
    const float Since=FMath::Fmod(Hour-Sunset+24.f,24.f);
    return -40.f*FMath::Sin(PI*Since/Night);
}

FString ARoboCellSky::ClockText(float Hour) {
    const int Minutes=int(FMath::Fmod(Hour,24.f)*60.f);
    return FString::Printf(TEXT("%02d:%02d"),Minutes/60,Minutes%60);
}

float ARoboCellSky::DaylightAt(float Height) {
    return FMath::SmoothStep(-6.f,8.f,Height);
}

void ARoboCellSky::Tick(float Dt) {
    Super::Tick(Dt);
    const auto* Sim=GetWorld()->GetSubsystem<URoboCellSimSubsystem>();
    if (!Sim || !NightTheme) return;
    const auto& W=Sim->State().workshop;
    const float Hour=ShownHour(W);
    // The clock moves 1.2 minutes a second: relight about every 36 clock seconds, not every frame.
    if (FMath::Abs(Hour-Applied)<.01f) return;
    Applied=Hour;
    Apply(Hour,W.data.clock.sunrise,W.data.clock.sunset);
}

void ARoboCellSky::Apply(float Hour,float Sunrise,float Sunset) {
    const float Height=SunHeight(Hour,Sunrise,Sunset);
    const float D=DaylightAt(Height);
    Daylight=D;
    // The sun rises in the east (+X), crosses the south (-Y) at noon and sets in the west; below the horizon it keeps
    // turning, so twilight comes from the right side of the sky.
    const float DayLength=Sunset-Sunrise;
    const float Turn=(Hour>=Sunrise && Hour<=Sunset)?(Hour-Sunrise)/DayLength:1.f+FMath::Fmod(Hour-Sunset+24.f,24.f)/(24.f-DayLength);
    const float Toward=-180.f*Turn;   // the sun's direction from the ground, as a yaw
    Sun->SetRelativeRotation(FRotator(-Height,Toward+180.f,0));
    Sun->SetIntensity(DayTheme->SunIntensity*D);
    const FLinearColor Low(FColor(255,168,112));   // a warm low sun at either end of the day
    Sun->SetLightColor(FLinearColor::LerpUsingHSV(Low,DayTheme->SunColor,FMath::Clamp(Height/25.f,0.f,1.f)));
    Moon->SetIntensity(NightTheme->SunIntensity*(1.f-D));
    Fill->SetIntensity(FMath::Lerp(NightTheme->FillIntensity*NightFill,DayTheme->FillIntensity,D));
    Fill->SetLightColor(FMath::Lerp(NightTheme->FillColor,DayTheme->FillColor,D));
    BackFill->SetIntensity(NightTheme->FillIntensity*NightFill*(1.f-D));
    Fog->SetFogDensity(FMath::Lerp(NightTheme->FogDensity,DayTheme->FogDensity,D));
    Fog->SetFogInscatteringColor(FMath::Lerp(NightTheme->FogColor,DayTheme->FogColor,D));
    // One shadowing light at a time, and it wins forward shading: the sun by day, the moon by night.
    const bool Day=D>.5f;
    if (Day!=SunShadows || !ShadowsSet) {
        SunShadows=Day;
        ShadowsSet=true;
        Sun->SetCastShadows(Day);
        Moon->SetCastShadows(!Day);
        Sun->SetForwardShadingPriority(Day?1:0);
        Moon->SetForwardShadingPriority(Day?0:1);
    }
}
