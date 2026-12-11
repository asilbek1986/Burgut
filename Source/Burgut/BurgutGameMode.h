// Burgut - o'yin rejimi: bizning qahramon va HUD'dan foydalanadi.
// Darajada BurgutGreybox bo'lmasa, uni o'zi 2 km uzoqlikda quradi va o'yinchini o'sha yerga qo'yadi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BurgutGameMode.generated.h"

class ABurgutGreybox;

UCLASS()
class BURGUT_API ABurgutGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABurgutGameMode();

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** Darajada greybox bo'lmasa, avtomatik qurilsinmi. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	bool bAutoSpawnGreybox = true;

private:
	ABurgutGreybox* FindOrSpawnGreybox();
	void EnsureSunlight();

	UPROPERTY()
	TObjectPtr<ABurgutGreybox> Greybox;

	UPROPERTY()
	TObjectPtr<AActor> GreyboxStart;

	/** Saqlangan joydan davom etishdagi boshlang'ich nuqta (qayta ishlatiladi). */
	UPROPERTY()
	TObjectPtr<AActor> RestoreStart;
};
