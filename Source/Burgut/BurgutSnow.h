// Burgut - yog'ayotgan qor. Kamera atrofidagi kubda minglab mayda zarralar shamol bilan qiyshiq tushadi.
// Niagara effekt fayli talab qilinmaydi: oddiy "instanced" sharchalar har kadrda siljitiladi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BurgutSnow.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class BURGUT_API ABurgutSnow : public AActor
{
	GENERATED_BODY()

public:
	ABurgutSnow();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Burgut|Snow")
	int32 FlakeCount = 1200;

	/** Zarralar yoyiladigan kub yarim kengligi, sm. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Snow")
	float AreaHalfSize = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Snow")
	float FallSpeed = 180.f;

	/** Shamol (bo'ron): sm/s. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Snow")
	FVector Wind = FVector(120.f, 260.f, 0.f);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UInstancedStaticMeshComponent> Flakes;

	/** Har bir zarraning kameraga nisbatan joyi. */
	TArray<FVector> Offsets;
	TArray<float> Speeds;
	TArray<FTransform> Transforms;
	FVector LastCenter = FVector::ZeroVector;
	float Time = 0.f;
};
