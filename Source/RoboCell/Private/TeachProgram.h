#pragma once
#include "RoboCell/App.h"
#include "Containers/UnrealString.h"
namespace RoboCell {
// JSON form of a teach program. Version 2 adds name, loops and speed; version 1 files still load
// (they take the Classic defaults). Decoding is all-or-nothing: on failure Program is unchanged.
bool EncodeProgram(const TeachState& Program,FString& Json);
bool DecodeProgram(const FString& Json,TeachState& Program);
bool SaveWaypoints(const FString& Path,const TeachState& Teach);
bool LoadWaypoints(const FString& Path,TeachState& Teach);
// SaveGame copy of the same JSON (slot per program name).
FString ProgramSlotName(const TeachState& Program);
bool SaveProgramSlot(const FString& Slot,const TeachState& Program);
bool LoadProgramSlot(const FString& Slot,TeachState& Program);
}
