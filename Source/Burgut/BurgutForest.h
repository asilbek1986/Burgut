// Burgut - tog' va vodiyni qoraqarag'ayzor qiladigan o'rmon (qishki Project Nature archalari).
// Daraxtlar muharrirda (OnConstruction) yer bo'ylab nur bilan ekiladi va HISM ichida saqlanadi:
//  - tik qiyaliklarda, fyord suvida, yo'l, qoya va binolar ustida daraxt bo'lmaydi;
//  - tog'da balandlashgan sari siyraklashadi (daraxt chizig'i);
//  - baza atrofida ochiq joy (soqchilar ko'radi), evakuatsiya yo'li bo'ylab esa zich o'rmon (yashirinish uchun);
//  - uzoqdagi daraxtlar o'zining LOD lari bilan soddalashadi, oxirgi LOD - yassi rasm (impostor),
//    chegaradan nari umuman chizilmaydi (cull distance).
// Hamma o'lchamlar dunyo metrlarida (1 m = 100 Unreal birligi).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BurgutForest.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;

UCLASS()
class BURGUT_API ABurgutForest : public AActor
{
	GENERATED_BODY()

public:
	ABurgutForest();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** O'rmonni qayta ekish uchun tasodif urug'i (boshqa son - boshqacha o'rmon). */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	int32 Seed = 2026;

	/** O'chirilsa daraxtlar ekilmaydi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	bool bGenerate = true;

	/** Ekish maydonining markazi va yarim o'lchami (dunyo, metr). */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	FVector2D AreaCenterM = FVector2D(0.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	FVector2D AreaHalfSizeM = FVector2D(985.f, 985.f);

	/** Daraxtlar orasidagi o'rtacha masofa, metr. Kichikroq - zichroq o'rmon. */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon", meta = (ClampMin = "3.0"))
	float SpacingM = 7.f;

	/** Bundan tikroq qiyalikda daraxt o'smaydi (gradus). */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	float MaxSlopeDeg = 34.f;

	/** Bundan past joyda (fyord suvi va qirg'oq) daraxt yo'q, metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	float MinHeightM = 9.f;

	/** Daraxt chizig'i: shu balandlikdan siyraklasha boshlaydi ... */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	float TreelineStartM = 150.f;

	/** ... va shu balandlikda butunlay yo'qoladi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	float TreelineEndM = 230.f;

	/** O'rmon to'dalari: shovqin shu chegaradan yuqori joylarda o'rmon (-1..1). Kattaroq - kamroq o'rmon. */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	float PatchThreshold = 0.f;

	/** Evakuatsiya yo'li bo'ylab chegara (pastroq - zichroq). */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	float RouteThreshold = -0.3f;

	/** Evakuatsiya nuqtasi atrofida chegara. */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	float EvacThreshold = -0.45f;

	/** O'rmondan tashqaridagi yakka daraxtlar ehtimoli. */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	float LoneTreeChance = 0.04f;

	/** Baza perimetridan shu masofagacha daraxt yo'q (soqchilar ko'radigan ochiq joy), metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Ochiq joylar")
	float BaseClearM = 35.f;

	/** Undan keyin shu masofagacha siyrak (30 %). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Ochiq joylar")
	float BaseSparseM = 70.f;

	/** Evakuatsiya maydonchasi (vertolyot qo'nadigan joy) radiusi, metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Ochiq joylar")
	float EvacClearM = 30.f;

	/** Evakuatsiya yo'li (dunyo metrlari): bazadan evakuatsiyagacha siniq chiziq. Atrofida o'rmon zich. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Ochiq joylar")
	TArray<FVector2D> RouteM;

	UPROPERTY(EditAnywhere, Category = "Burgut|Ochiq joylar")
	float RouteWidthM = 50.f;

	/** Soqchilar patrul yo'laklari (juft-juft nuqtalar, dunyo metrlari): ustida daraxt bo'lmaydi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Ochiq joylar")
	TArray<FVector2D> ClearLanesM;

	UPROPERTY(EditAnywhere, Category = "Burgut|Ochiq joylar")
	float LaneClearM = 4.f;

	/** Yer aktori (Norway_Terrain). Daraxt faqat shu aktor ustiga ekiladi; bo'sh bo'lsa - har qanday sirtga. */
	UPROPERTY(EditAnywhere, Category = "Burgut|O'rmon")
	TObjectPtr<AActor> TerrainActor;

	/** Katta daraxtlar shu masofadan so'na boshlaydi va shu masofadan keyin chizilmaydi, metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Unumdorlik")
	float BigCullStartM = 450.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Unumdorlik")
	float BigCullEndM = 550.f;

	/** O'rta archalar. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Unumdorlik")
	float MidCullEndM = 250.f;

	/** Kichik nihollar. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Unumdorlik")
	float SmallCullEndM = 90.f;

	/** Shamolda tebranish shu masofadan keyin o'chadi (videokartani yengillatadi), metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Unumdorlik")
	float WindSwayDistanceM = 60.f;

	/** Oxirgi ekishda nechta daraxt qo'yildi (faqat ko'rish uchun). */
	UPROPERTY(VisibleAnywhere, Category = "Burgut|Natija")
	int32 PlacedBig = 0;

	UPROPERTY(VisibleAnywhere, Category = "Burgut|Natija")
	int32 PlacedMid = 0;

	UPROPERTY(VisibleAnywhere, Category = "Burgut|Natija")
	int32 PlacedSmall = 0;

private:
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> BigMeshes;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> MidMeshes;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> SmallMeshes;

	UHierarchicalInstancedStaticMeshComponent* MakeHism(UStaticMesh* Mesh, int32 Kind);
	float Noise(float X, float Y) const;
	float RouteDistance(const FVector2D& P) const;
	float LaneDistance(const FVector2D& P) const;
	bool TraceGround(const FVector2D& PM, FHitResult& OutHit) const;
};
