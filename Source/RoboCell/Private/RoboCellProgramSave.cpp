#include "RoboCellProgramSave.h"
#include "TeachProgram.h"
#include "Kismet/GameplayStatics.h"

bool RoboCell::SaveProgramSlot(const FString& Slot,const TeachState& Program) {
    auto* Save=Cast<URoboCellProgramSave>(UGameplayStatics::CreateSaveGameObject(URoboCellProgramSave::StaticClass()));
    return Save && EncodeProgram(Program,Save->ProgramJson) && UGameplayStatics::SaveGameToSlot(Save,Slot,0);
}

bool RoboCell::LoadProgramSlot(const FString& Slot,TeachState& Program) {
    if (!UGameplayStatics::DoesSaveGameExist(Slot,0)) return false;
    auto* Save=Cast<URoboCellProgramSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
    return Save && DecodeProgram(Save->ProgramJson,Program);
}
