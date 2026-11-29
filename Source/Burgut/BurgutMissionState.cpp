#include "BurgutMissionState.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

UBurgutMissionState* UBurgutMissionState::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UBurgutMissionState>() : nullptr;
}

void UBurgutMissionState::ResetForFreshStart()
{
	Checkpoint = FBurgutCheckpoint();
	Stats = FBurgutMissionStats();
	FailReason.Reset();
	bRestorePending = false;
	Phase = EBurgutMissionPhase::Playing;
}
