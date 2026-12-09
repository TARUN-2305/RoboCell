#include "GameDataAssets.h"

const TCHAR* const UOrderNo1Data::Path=TEXT("/Game/RoboCell/Data/Game/DA_OrderNo1.DA_OrderNo1");

namespace {
std::string Utf8(const FText& Text) { return std::string(TCHAR_TO_UTF8(*Text.ToString())); }
bool Fail(FString& Error,const FString& Why) { Error=Why; return false; }
}

bool UOrderNo1Data::Build(RoboCell::GameData& Out,FString& Error) const {
    using namespace RoboCell;
    GameData D;
    if (Toys.Num()!=TOY_KINDS) return Fail(Error,FString::Printf(TEXT("%d toys, expected %d"),Toys.Num(),TOY_KINDS));
    for (int K=0;K<TOY_KINDS;++K) {
        const UToyDefinition* T=Toys[K];
        ToySpec& S=D.catalog.toys[K];
        if (!T || T->Id!=FName(UTF8_TO_TCHAR(S.id.c_str())))
            return Fail(Error,FString::Printf(TEXT("toy %d must be '%s'"),K,UTF8_TO_TCHAR(S.id.c_str())));
        if (T->DisplayName.IsEmpty() || T->HalfWidth<=0 || T->HalfWidth>.18f || T->Height<=0 || T->MassKg<=0 ||
            T->Softness<0 || T->Softness>1 || T->CentreTolerance<=0 || T->YawPeriod<0 || T->YawTolerance<0 ||
            T->Coins<0 || T->FromDay<1 || T->HalfLength<=0 || T->HalfLength>.3f)
            return Fail(Error,FString::Printf(TEXT("toy '%s' has a value out of range"),*T->Id.ToString()));
        S.name=Utf8(T->DisplayName);
        S.halfWidth=T->HalfWidth; S.height=T->Height; S.massKg=T->MassKg; S.softness=T->Softness;
        S.centreTolerance=T->CentreTolerance; S.yawPeriod=T->YawPeriod; S.yawTolerance=T->YawTolerance;
        S.coins=T->Coins; S.fromDay=T->FromDay; S.halfLength=T->HalfLength;
    }
    if (Tools.Num()!=TOOL_KINDS) return Fail(Error,FString::Printf(TEXT("%d tools, expected %d"),Tools.Num(),TOOL_KINDS));
    for (int I=0;I<TOOL_KINDS;++I) {
        const UToolDefinition* T=Tools[I];
        ToolSpec& S=D.catalog.tools[I];
        if (!T || T->Id!=FName(UTF8_TO_TCHAR(S.id.c_str())))
            return Fail(Error,FString::Printf(TEXT("tool %d must be '%s'"),I,UTF8_TO_TCHAR(S.id.c_str())));
        if (T->DisplayName.IsEmpty()) return Fail(Error,FString::Printf(TEXT("tool '%s' has no name"),*T->Id.ToString()));
        S.name=Utf8(T->DisplayName);
        S.takesPads=T->bTakesPads;
        for (int K=0;K<TOY_KINDS;++K) {
            const float* Fit=T->Fit.Find(FName(UTF8_TO_TCHAR(D.catalog.toys[K].id.c_str())));
            if (!Fit || *Fit<0 || *Fit>1)
                return Fail(Error,FString::Printf(TEXT("tool '%s' needs a 0..1 fit for '%s'"),*T->Id.ToString(),UTF8_TO_TCHAR(D.catalog.toys[K].id.c_str())));
            S.fit[K]=*Fit;
        }
    }
    const UEconomyAsset* E=Economy;
    if (!E) return Fail(Error,TEXT("no economy asset"));
    if (E->Upgrades.Num()!=int(Upgrade::Count)) return Fail(Error,TEXT("wrong number of upgrades"));
    for (int I=0;I<int(Upgrade::Count);++I) {
        const FUpgradeRow& R=E->Upgrades[I];
        UpgradeSpec& U=D.upgrades[I];
        if (R.Id!=FName(UTF8_TO_TCHAR(U.id.c_str())) || R.DisplayName.IsEmpty() || R.Cost<=0 || R.FromDay<1)
            return Fail(Error,FString::Printf(TEXT("upgrade %d must be '%s' with a name, a cost and a day"),I,UTF8_TO_TCHAR(U.id.c_str())));
        U.name=Utf8(R.DisplayName); U.cost=R.Cost; U.fromDay=R.FromDay;
    }
    if (E->MinItems<1 || E->MaxItems<E->MinItems || E->HopperToys<4 || E->HopperToys>20 || E->ElectricityPerUnit<0 ||
        E->ElectricityShare<0 || E->ElectricityShare>1 || E->Shops.Num()<1 || E->SecureQuality<=E->WobblyQuality ||
        E->WobblyQuality<=0 || E->PadFitBonus<0 || E->TransitBase<0 || E->TransitGain<0 || E->SoftnessTransitLoss<0 || E->SoftnessTransitLoss>1)
        return Fail(Error,TEXT("economy value out of range"));
    D.catalog.padFitBonus=E->PadFitBonus; D.catalog.secureQuality=E->SecureQuality; D.catalog.wobblyQuality=E->WobblyQuality;
    D.catalog.transitBase=E->TransitBase; D.catalog.transitGain=E->TransitGain; D.catalog.softnessTransitLoss=E->SoftnessTransitLoss;
    D.minItems=E->MinItems; D.maxItems=E->MaxItems; D.hopperToys=E->HopperToys;
    D.electricityPerUnit=E->ElectricityPerUnit; D.electricityShare=E->ElectricityShare; D.shops=E->Shops.Num();
    RoboCell::ClockPlan& K=D.clock;
    K.dayRealMinutes=E->DayRealMinutes; K.wake=E->WakeHour; K.shiftStart=E->ShiftStartHour; K.shiftEnd=E->ShiftEndHour;
    K.sunrise=E->SunriseHour; K.sunset=E->SunsetHour; K.lorry=E->LorryHour; K.lorryWait=E->LorryWaitMinutes;
    auto Hour=[](float H) { return H>=0 && H<24; };
    // The shift starts after waking and ends before the next wake; the sun rises before it sets.
    if (K.dayRealMinutes<1 || K.dayRealMinutes>240 || !Hour(K.wake) || !Hour(K.shiftStart) || !Hour(K.shiftEnd) ||
        !Hour(K.sunrise) || !Hour(K.sunset) || K.sunrise>=K.sunset || K.sinceWake(K.shiftStart)>=K.sinceWake(K.shiftEnd) ||
        K.sinceWake(K.shiftEnd)<=0)
        return Fail(Error,TEXT("clock hours out of order"));
    // The lorry brings the night's orders, so it comes after waking and before the shift.
    if (!Hour(K.lorry) || K.sinceWake(K.lorry)<=0 || K.sinceWake(K.lorry)>=K.sinceWake(K.shiftStart) || K.lorryWait<=0 || K.lorryWait>120)
        return Fail(Error,TEXT("the lorry must come between waking and the shift"));
    const UClawAsset* C=Claw;
    if (!C) return Fail(Error,TEXT("no claw asset"));
    if (!(C->GentleSpeed>0 && C->GentleSpeed<C->Speed && C->GentleAccel>0 && C->GentleAccel<C->Accel && C->RollSpeed>0 &&
          C->MinReach>0 && C->MinReach<C->MaxReach && C->MaxReach<=4 && C->MinHeight>0 && C->MinHeight<C->CarryHeight &&
          C->CarryHeight<C->MaxHeight && C->MaxHeight<=3 && C->CaptureRadius>0 && C->CaptureRadius<=1))
        return Fail(Error,TEXT("claw value out of range"));
    if (!(C->PendantFromDay>=1 && C->PendantLoopsFromDay>=C->PendantFromDay && C->PendantMaxPoints>=2 &&
          C->PendantMaxPoints<=32 && C->PendantSettleSeconds>0 && C->PendantSettleSeconds<=2))
        return Fail(Error,TEXT("pendant value out of range"));
    for (const FText* Name:{&C->SuggestedKeeperName,&C->SuggestedArmName})
        if (RoboCell::cleanName(Utf8(*Name)).empty()) return Fail(Error,TEXT("a suggested name is not a valid name"));
    RoboCell::ClawPlan& Feel=D.claw;
    Feel.speed=C->Speed; Feel.gentleSpeed=C->GentleSpeed; Feel.accel=C->Accel; Feel.gentleAccel=C->GentleAccel; Feel.rollSpeed=C->RollSpeed;
    Feel.minReach=C->MinReach; Feel.maxReach=C->MaxReach; Feel.minHeight=C->MinHeight; Feel.maxHeight=C->MaxHeight;
    Feel.carryHeight=C->CarryHeight; Feel.captureRadius=C->CaptureRadius;
    D.pendant.fromDay=C->PendantFromDay; D.pendant.loopsFromDay=C->PendantLoopsFromDay;
    D.pendant.maxPoints=C->PendantMaxPoints; D.pendant.settleSeconds=C->PendantSettleSeconds;
    D.days.clear();
    for (const UDayDefinition* Day:Days) {
        if (!Day || Day->Day<1 || Day->Orders<1 || Day->RitualSeconds<0 || Day->Act<1) return Fail(Error,TEXT("a day row is missing or out of range"));
        for (const DayPlan& P:D.days) if (P.day==Day->Day) return Fail(Error,FString::Printf(TEXT("day %d appears twice"),Day->Day));
        D.days.push_back({Day->Day,Day->Act,Day->Orders,Day->RitualSeconds});
    }
    if (D.days.empty()) return Fail(Error,TEXT("no days"));
    D.beats.clear();
    for (const UStoryBeatAsset* B:Beats) {
        if (!B || B->Id.IsNone() || B->Body.IsEmpty() || B->Day<0 || B->Count<0) return Fail(Error,TEXT("a beat is missing its id or text"));
        for (const StoryBeat& Other:D.beats)
            if (Other.id==TCHAR_TO_UTF8(*B->Id.ToString())) return Fail(Error,FString::Printf(TEXT("beat '%s' appears twice"),*B->Id.ToString()));
        StoryBeat S;
        S.id=TCHAR_TO_UTF8(*B->Id.ToString());
        S.day=B->Day;
        S.when=BeatWhen(uint8(B->When));
        S.count=B->Count;
        S.kind=BeatKind(uint8(B->Kind));
        S.world=B->World.IsNone()?std::string():std::string(TCHAR_TO_UTF8(*B->World.ToString()));
        D.beats.push_back(S);
    }
    Out=D;
    return true;
}

FText UOrderNo1Data::DayTitle(int Day) const {
    for (const UDayDefinition* Row:Days) if (Row && Row->Day==Day && !Row->Title.IsEmpty()) return Row->Title;
    return FText::Format(NSLOCTEXT("OrderNo1","NightNumber","Night {0}"),FText::AsNumber(Day));
}

FText UOrderNo1Data::SuggestedName(bool bArm) const {
    if (Claw) { const FText& Name=bArm?Claw->SuggestedArmName:Claw->SuggestedKeeperName; if (!Name.IsEmpty()) return Name; }
    return bArm?NSLOCTEXT("OrderNo1","ArmName","Moth"):NSLOCTEXT("OrderNo1","KeeperName","Keeper");
}

FText UOrderNo1Data::ShopName(int Shop) const {
    return Economy && Economy->Shops.IsValidIndex(Shop)?Economy->Shops[Shop]:FText::GetEmpty();
}
