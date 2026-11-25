#include "TeachProgram.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "HAL/FileManager.h"

bool RoboCell::EncodeProgram(const TeachState& Program,FString& Json) {
    TArray<TSharedPtr<FJsonValue>> Rows;
    for (const auto& Pose:Program.waypoints) {
        TArray<TSharedPtr<FJsonValue>> Values;
        for (float Joint:Pose) Values.Add(MakeShared<FJsonValueNumber>(Joint));
        Rows.Add(MakeShared<FJsonValueArray>(Values));
    }
    auto Root=MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("version"),2);
    Root->SetStringField(TEXT("name"),UTF8_TO_TCHAR(Program.name.c_str()));
    Root->SetNumberField(TEXT("loops"),Program.loops);
    Root->SetNumberField(TEXT("speed"),Program.speed);
    Root->SetArrayField(TEXT("waypoints"),Rows);
    Json.Reset();
    return FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Json));
}

bool RoboCell::DecodeProgram(const FString& Json,TeachState& Program) {
    TSharedPtr<FJsonObject> Root;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root) || !Root.IsValid()) return false;
    double Version;
    const TArray<TSharedPtr<FJsonValue>>* Rows;
    if (!Root->TryGetNumberField(TEXT("version"),Version) || (Version!=1 && Version!=2) ||
        !Root->TryGetArrayField(TEXT("waypoints"),Rows)) return false;
    TeachState Parsed;
    if (Version==2) {
        FString Name;
        double Loops,Speed;
        if (!Root->TryGetStringField(TEXT("name"),Name) || !Parsed.rename(TCHAR_TO_UTF8(*Name)) ||
            !Root->TryGetNumberField(TEXT("loops"),Loops) || Loops!=FMath::RoundToDouble(Loops) || !Parsed.setLoops(int(Loops)) ||
            !Root->TryGetNumberField(TEXT("speed"),Speed) || !Parsed.setSpeed(float(Speed))) return false;
    } else Parsed.name=Program.name;
    for (const auto& Row:*Rows) {
        const TArray<TSharedPtr<FJsonValue>>* Values;
        if (!Row->TryGetArray(Values) || Values->Num()!=J_COUNT) return false;
        std::vector<float> Pose;
        for (const auto& V:*Values) {
            double Angle;
            if (V->Type!=EJson::Number || !V->TryGetNumber(Angle) || !FMath::IsFinite(Angle)) return false;
            Pose.push_back(float(Angle));
        }
        if (!withinLimits(Pose.data())) return false;
        Parsed.waypoints.push_back(std::move(Pose));
    }
    Parsed.preview=Program.preview;
    Parsed.selected=Parsed.waypoints.empty()?0:int(Parsed.waypoints.size())-1;
    Program=std::move(Parsed);
    return true;
}

bool RoboCell::SaveWaypoints(const FString& Path,const TeachState& Teach) {
    FString Json;
    if (!EncodeProgram(Teach,Json)) return false;
    auto& Files=IFileManager::Get();
    if (!Files.MakeDirectory(*FPaths::GetPath(Path),true)) return false;
    FString Temp=Path+FGuid::NewGuid().ToString()+TEXT(".tmp");
    bool Ok=FFileHelper::SaveStringToFile(Json,*Temp) && Files.Move(*Path,*Temp,true);
    if (!Ok) Files.Delete(*Temp);
    return Ok;
}

bool RoboCell::LoadWaypoints(const FString& Path,TeachState& Teach) {
    FString Json;
    return FFileHelper::LoadFileToString(Json,*Path) && DecodeProgram(Json,Teach);
}

FString RoboCell::ProgramSlotName(const TeachState& Program) {
    FString Name=UTF8_TO_TCHAR(Program.name.c_str());
    Name.ReplaceCharInline(TEXT(' '),TEXT('_'));
    return TEXT("RoboCellProgram_")+Name;
}
