// BurgutAI - jamoa a'zosi interfeysi.
// Eski dushmanlar (ABurgutEnemyBase) va yangi agentlar (ABurgutAgent) bir xil yo'l bilan
// jamoa ro'yxatiga yoziladi, shovqin va ratsiya xabarlarini oladi, bir-birining jamoasini taniydi.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BurgutAgentTypes.h"
#include "BurgutTeamMember.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBurgutTeamMember : public UInterface
{
	GENERATED_BODY()
};

class BURGUTAI_API IBurgutTeamMember
{
	GENERATED_BODY()

public:
	/** Qaysi jamoada. */
	virtual EBurgutTeam GetBurgutTeam() const { return EBurgutTeam::Neutral; }

	/** Tirikmi (o'liklar xabar olmaydi va nishon bo'lmaydi). */
	virtual bool IsTeamMemberAlive() const { return true; }

	/** Ratsiyasi bormi (BroadcastAlert faqat ratsiyalilarga yetadi). */
	virtual bool HasTeamRadio() const { return true; }

	/** Shovqin eshitildi. */
	virtual void OnTeamNoise(const FVector& Location, EBurgutNoiseType Type) {}

	/** Ratsiya orqali trevoga keldi. */
	virtual void OnTeamAlert(const FVector& Location) {}

	/** Oxirgi ko'rgan dushman joyi (otishma ovozida sheriklar shu joyga yuguradi). Bilmasa - false. */
	virtual bool GetLastThreatLocation(FVector& OutLocation) const { return false; }
};
