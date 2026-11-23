#include "TeachProgram.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "HAL/FileManager.h"

bool RoboCell::SaveWaypoints(const FString& Path,const TeachState& Teach) {
    TArray<TSharedPtr<FJsonValue>> Rows;
    for (const auto& Pose:Teach.waypoints) {
        TArray<TSharedPtr<FJsonValue>> Values;
        for (float Joint:Pose) Values.Add(MakeShared<FJsonValueNumber>(Joint));
        Rows.Add(MakeShared<FJsonValueArray>(Values));
    }
    auto Root=MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("version"),1);
    Root->SetArrayField(TEXT("waypoints"),Rows);
    FString Json;
    if (!FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Json))) return false;
    auto& Files=IFileManager::Get();
    if (!Files.MakeDirectory(*FPaths::GetPath(Path),true)) return false;
    FString Temp=Path+FGuid::NewGuid().ToString()+TEXT(".tmp");
    bool Ok=FFileHelper::SaveStringToFile(Json,*Temp) && Files.Move(*Path,*Temp,true);
    if (!Ok) Files.Delete(*Temp);
    return Ok;
}
bool RoboCell::LoadWaypoints(const FString& Path,TeachState& Teach) {
    FString Json;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Json,*Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root)) return false;
    double Version;
    const TArray<TSharedPtr<FJsonValue>>* Rows;
    if (!Root.IsValid() || !Root->TryGetNumberField(TEXT("version"),Version) || Version!=1 ||
        !Root->TryGetArrayField(TEXT("waypoints"),Rows)) return false;
    TeachState Parsed;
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
    Teach=std::move(Parsed);
    return true;
}
