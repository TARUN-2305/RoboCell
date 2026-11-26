#pragma once
#include "GameFramework/Actor.h"
#include "RoboCellSky.generated.h"

namespace RoboCell { struct Workshop; }

// The sky over Order No. 1's 24-hour clock (play-test 5, stage 2; docs/12 §23). A sun that rises and sets with Core's
// clock, a cool moon that keeps the tuned night look (play-test 3), and fills and fog blended between the Night and
// Day themes by how much daylight there is. Presentation only: it reads the clock and never writes Core state.
// -SkyAt=<hour> pins the hour the presentation shows (sky, wall clock, HUD) for review shots.
UCLASS()
class ARoboCellSky : public AActor {
    GENERATED_BODY()
public:
    ARoboCellSky();
    void Setup(class UEnvironmentThemeAsset* Night,class UEnvironmentThemeAsset* Day,float NightFillScale);
    virtual void Tick(float Dt) override;
    // The hour the presentation shows: Core's clock, or -SkyAt for review shots.
    static float ShownHour(const RoboCell::Workshop& W);
    // Degrees above the horizon: a sine over the day from sunrise to sunset, below the horizon at night.
    static float SunHeight(float Hour,float Sunrise,float Sunset);
    // 0 at night, 1 in full day (from 6 degrees below the horizon to 8 above).
    static float DaylightAt(float Height);
    static FString ClockText(float Hour);   // "21:40"
    float Daylight=0;
private:
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Moon;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Fill;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> BackFill;
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<UEnvironmentThemeAsset> NightTheme;
    UPROPERTY() TObjectPtr<UEnvironmentThemeAsset> DayTheme;
    float NightFill=1, Applied=-100;
    bool SunShadows=false, ShadowsSet=false;
    void Apply(float Hour,float Sunrise,float Sunset);
};
