#include "BurgutAmmoSubsystem.h"

#include "AmmoComponent.h"
#include "BurgutCharacter.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"

namespace BurgutAmmoKeys
{
	constexpr int32 AmmoLine = 1001;
	constexpr int32 StatusLine = 1002;
}

bool UBurgutAmmoSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBurgutAmmoSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(CheckTimerHandle, this, &UBurgutAmmoSubsystem::CheckPlayer, 0.5f, true, 0.1f);
}

void UBurgutAmmoSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CheckTimerHandle);
	}
	Super::Deinitialize();
}

void UBurgutAmmoSubsystem::CheckPlayer()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn || Pawn == SetupPawn.Get())
	{
		return;
	}

	// Bizning qahramonimiz qurolni o'zi boshqaradi - bu tizim faqat eski shablon qahramoni uchun.
	if (Pawn->IsA(ABurgutCharacter::StaticClass()))
	{
		return;
	}

	// Qahramonda komponent bo'lmasa, o'zimiz qo'shamiz.
	UAmmoComponent* AmmoComp = Pawn->FindComponentByClass<UAmmoComponent>();
	if (!AmmoComp)
	{
		AmmoComp = NewObject<UAmmoComponent>(Pawn, UAmmoComponent::StaticClass(), TEXT("AmmoComponent"));
		Pawn->AddInstanceComponent(AmmoComp);
		AmmoComp->RegisterComponent();
	}

	AmmoComp->OnAmmoChanged.AddUniqueDynamic(this, &UBurgutAmmoSubsystem::HandleAmmoChanged);
	AmmoComp->OnReloadFinished.AddUniqueDynamic(this, &UBurgutAmmoSubsystem::HandleReloadFinished);

	SetupPawn = Pawn;
	Ammo = AmmoComp;

	// Tugmalar. bConsumeInput = false: shablonning o'z otish mantiqi ham ishlayveradi.
	if (!AmmoInput)
	{
		AmmoInput = NewObject<UInputComponent>(PC, UInputComponent::StaticClass(), TEXT("BurgutAmmoInput"));
		AmmoInput->Priority = 10;

		FInputKeyBinding& Fire = AmmoInput->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &UBurgutAmmoSubsystem::OnFirePressed);
		Fire.bConsumeInput = false;

		FInputKeyBinding& Reload = AmmoInput->BindKey(EKeys::R, IE_Pressed, this, &UBurgutAmmoSubsystem::OnReloadPressed);
		Reload.bConsumeInput = false;

		PC->PushInputComponent(AmmoInput);
	}

	HandleAmmoChanged(AmmoComp->GetAmmoInMagazine(), AmmoComp->GetReserveAmmo(), AmmoComp->GetSpareMagazineCount());
}

void UBurgutAmmoSubsystem::OnFirePressed()
{
	UAmmoComponent* AmmoComp = Ammo.Get();
	if (!AmmoComp)
	{
		return;
	}

	if (!AmmoComp->TryConsumeRound())
	{
		if (AmmoComp->IsReloading())
		{
			ShowMessage(BurgutAmmoKeys::StatusLine, TEXT("Qayta o'qlanyapti..."), FColor::Yellow, 1.5f);
		}
		else
		{
			ShowMessage(BurgutAmmoKeys::StatusLine, TEXT("Chiq! Magazin bo'sh - R bosing"), FColor::Red, 2.0f);
		}
	}
}

void UBurgutAmmoSubsystem::OnReloadPressed()
{
	UAmmoComponent* AmmoComp = Ammo.Get();
	if (!AmmoComp)
	{
		return;
	}

	if (AmmoComp->StartReload())
	{
		ShowMessage(BurgutAmmoKeys::StatusLine, TEXT("Qayta o'qlanyapti..."), FColor::Yellow, AmmoComp->ReloadTime);
	}
	else if (!AmmoComp->IsReloading())
	{
		ShowMessage(BurgutAmmoKeys::StatusLine, TEXT("Xaltada to'laroq magazin yo'q"), FColor::Orange, 2.0f);
	}
}

void UBurgutAmmoSubsystem::HandleAmmoChanged(int32 AmmoInMagazine, int32 ReserveAmmo, int32 SpareMagazineCount)
{
	const FString Text = FString::Printf(TEXT("O'q: %d  |  Zaxira: %d  (%d ta magazin)"), AmmoInMagazine, ReserveAmmo, SpareMagazineCount);
	const FColor Color = AmmoInMagazine > 0 ? FColor::White : FColor::Red;
	ShowMessage(BurgutAmmoKeys::AmmoLine, Text, Color, 100000.0f);
}

void UBurgutAmmoSubsystem::HandleReloadFinished()
{
	ShowMessage(BurgutAmmoKeys::StatusLine, TEXT("Magazin almashtirildi"), FColor::Green, 1.5f);
}

void UBurgutAmmoSubsystem::ShowMessage(int32 Key, const FString& Text, const FColor& Color, float Seconds) const
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(Key, Seconds, Color, Text);
	}
}
