#pragma once
#include "GameFramework/SaveGame.h"
#include "RoboCellProgramSave.generated.h"

UCLASS()
class URoboCellProgramSave : public USaveGame {
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) FString ProgramJson;
};
