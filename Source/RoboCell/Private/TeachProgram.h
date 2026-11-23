#pragma once
#include "RoboCell/App.h"
#include "Containers/UnrealString.h"
namespace RoboCell {
bool SaveWaypoints(const FString& Path,const TeachState& Teach);
bool LoadWaypoints(const FString& Path,TeachState& Teach);
}
