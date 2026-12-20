#include "VRMenuBootstrapSubsystem.h"
#include "VisionMenuActor.h"
#include "VRSettingsSubsystem.h"
#include "MainMenuGameMode.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

bool UVRMenuBootstrapSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UVRMenuBootstrapSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_DedicatedServer) return;
	if (Cast<AMainMenuGameMode>(InWorld.GetAuthGameMode())) return;

	TActorIterator<AVisionMenuActor> Existing(&InWorld);
	if (!Existing)
	{
		InWorld.SpawnActor<AVisionMenuActor>(AVisionMenuActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	}

	// Applica le impostazioni salvate al tick successivo, quando Pawn e attori sono gia' pronti.
	TWeakObjectPtr<UWorld> WeakWorld(&InWorld);
	InWorld.GetTimerManager().SetTimerForNextTick([WeakWorld]()
		{
			if (!WeakWorld.IsValid()) return;
			if (UGameInstance* GI = WeakWorld->GetGameInstance())
			{
				if (UVRSettingsSubsystem* Settings = GI->GetSubsystem<UVRSettingsSubsystem>())
				{
					Settings->ApplySettingsToWorld(WeakWorld.Get());
				}
			}
		});
}
