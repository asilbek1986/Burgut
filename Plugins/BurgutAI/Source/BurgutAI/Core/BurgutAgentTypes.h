// BurgutAI - barcha agentlar (qahramon va dushman) uchun umumiy turlar.

#pragma once

#include "CoreMinimal.h"
#include "BurgutAgentTypes.generated.h"

/** Dushmanning ogohlik darajasi. IGI 2 dagidan farqli: hammasi birdan bilib qolmaydi,
 *  har bir askar o'zi ko'radi/eshitadi yoki ratsiya orqali xabar oladi. */
UENUM(BlueprintType)
enum class EBurgutAwareness : uint8
{
	Calm		UMETA(DisplayName = "Tinch"),
	Suspicious	UMETA(DisplayName = "Shubha"),
	Alert		UMETA(DisplayName = "Trevoga"),
	Searching	UMETA(DisplayName = "Qidiruv"),
	Dead		UMETA(DisplayName = "O'lik")
};

UENUM(BlueprintType)
enum class EBurgutTeam : uint8
{
	Neutral		UMETA(DisplayName = "Betaraf"),
	Heroes		UMETA(DisplayName = "Qahramonlar"),
	Enemies		UMETA(DisplayName = "Dushmanlar")
};

UENUM(BlueprintType)
enum class EBurgutNoiseType : uint8
{
	Footstep	UMETA(DisplayName = "Qadam tovushi"),
	Gunshot		UMETA(DisplayName = "O'q ovozi"),
	Explosion	UMETA(DisplayName = "Portlash"),
	Body		UMETA(DisplayName = "Jasad topildi")
};
