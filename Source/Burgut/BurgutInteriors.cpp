// Burgut - binolar ichini jihozlash ("1-missiya binolari" rejasi bo'yicha).
// Bor modellar (Fab, MOUT, Military_Radio, SecurityCameras) haqiqiy; yo'qlari (kreslo, javon, muzlatgich...)
// vaqtincha rangli bloklar - joylashuvi va yashirinish joylari hozirdan o'ynab sinaladi, keyin modelga almashadi.

#include "BurgutGreybox.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"

namespace
{
	const FLinearColor ColMetal(0.18f, 0.19f, 0.2f);
	const FLinearColor ColDark(0.05f, 0.05f, 0.055f);
	const FLinearColor ColWhite(0.8f, 0.8f, 0.78f);
	const FLinearColor ColWood(0.32f, 0.2f, 0.11f);
	const FLinearColor ColOlive(0.16f, 0.18f, 0.12f);
}

float ABurgutGreybox::InteriorFloorZ(float XM, float YM, float FromZM) const
{
	// Bino ichidagi pol (yoki stol usti) sathi: tom ostidan pastga nur.
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutInteriorFloor), true, this);
	const FVector From = ToWorld(FVector(XM, YM, FromZM));
	const FVector To = ToWorld(FVector(XM, YM, -2.f));
	if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params))
	{
		return ToLocalMeters(Hit.ImpactPoint).Z;
	}
	return 0.f;
}

UStaticMeshComponent* ABurgutGreybox::InteriorBlock(const TCHAR* Name, const FVector& BottomCenterM, const FVector& SizeM, const FLinearColor& Color, float YawDeg, bool bCollide)
{
	static UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(Name)));
	C->SetStaticMesh(CubeMesh);
	C->SetupAttachment(RootComponent);
	C->SetRelativeLocation((BottomCenterM + FVector(0.f, 0.f, SizeM.Z * 0.5f)) * 100.f);
	C->SetRelativeRotation(FRotator(0.f, YawDeg, 0.f));
	C->SetRelativeScale3D(SizeM);
	C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	if (BasicMat)
	{
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BasicMat, C))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
			C->SetMaterial(0, Mat);
		}
	}
	return C;
}

UStaticMeshComponent* ABurgutGreybox::InteriorProp(const TCHAR* MeshPath, const FVector& BottomCenterM, float YawDeg, float HeightM, bool bCollide)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath);
	if (!Mesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("BURGUT_INTERIOR model topilmadi: %s"), MeshPath);
		return nullptr;
	}
	const FBox B = Mesh->GetBoundingBox();
	const float Scale = HeightM > 0.f ? HeightM * 100.f / FMath::Max(B.GetSize().Z, 1.f) : 1.f;
	const FRotator Rot(0.f, YawDeg, 0.f);
	const FVector PivotToBottom = Rot.RotateVector(FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z) * Scale);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(TEXT("Interior_Prop"))));
	C->SetStaticMesh(Mesh);
	C->SetupAttachment(RootComponent);
	C->SetRelativeScale3D(FVector(Scale));
	C->SetRelativeRotation(Rot);
	C->SetRelativeLocation(BottomCenterM * 100.f - PivotToBottom);
	C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	UE_LOG(LogTemp, Display, TEXT("BURGUT_INTERIOR %s o'lcham=%s sm masshtab=%.2f"), *Mesh->GetName(), *(B.GetSize() * Scale).ToString(), Scale);
	return C;
}

void ABurgutGreybox::InteriorText(const FString& Text, const FVector& PosM, float YawDeg, float SizeCm, const FColor& Color)
{
	UTextRenderComponent* T = NewObject<UTextRenderComponent>(this, MakeUniqueObjectName(this, UTextRenderComponent::StaticClass(), FName(TEXT("Interior_Text"))));
	T->SetupAttachment(RootComponent);
	T->SetRelativeLocation(PosM * 100.f);
	T->SetRelativeRotation(FRotator(0.f, YawDeg, 0.f));
	T->SetText(FText::FromString(Text));
	T->SetWorldSize(SizeCm);
	T->SetTextRenderColor(Color);
	T->SetHorizontalAlignment(EHTA_Center);
	T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	T->RegisterComponent();
}

// Oddiy aylanma kreslo (vaqtinchalik): taglik, ustun, o'rindiq, suyanchiq. Yaw - o'tirgan odam qaraydigan tomon.
void ABurgutGreybox::InteriorChair(const FVector& BottomM, float YawDeg)
{
	const FRotator R(0.f, YawDeg, 0.f);
	InteriorBlock(TEXT("Interior_ChairBase"), BottomM, FVector(0.6f, 0.6f, 0.05f), ColDark, YawDeg, false);
	InteriorBlock(TEXT("Interior_ChairPole"), BottomM + FVector(0.f, 0.f, 0.05f), FVector(0.06f, 0.06f, 0.4f), ColMetal, YawDeg, false);
	InteriorBlock(TEXT("Interior_ChairSeat"), BottomM + FVector(0.f, 0.f, 0.45f), FVector(0.5f, 0.5f, 0.08f), ColDark, YawDeg, false);
	InteriorBlock(TEXT("Interior_ChairBack"), BottomM + R.RotateVector(FVector(-0.24f, 0.f, 0.f)) + FVector(0.f, 0.f, 0.53f), FVector(0.07f, 0.48f, 0.6f), ColDark, YawDeg, false);
}

// Metall javon: 4 ustun + 5 tokcha, ustida papkalar (rangli bloklar). Yaw = javonning old tomoni qaraydigan yo'nalish.
void ABurgutGreybox::InteriorShelf(const FVector& BottomM, float YawDeg, int32 Seed)
{
	const FRotator R(0.f, YawDeg, 0.f);
	const float W = 1.f, D = 0.45f, H = 2.f;
	for (const float SX : { -1.f, 1.f })
	{
		for (const float SY : { -1.f, 1.f })
		{
			InteriorBlock(TEXT("Interior_ShelfPost"), BottomM + R.RotateVector(FVector(SX * (D * 0.5f - 0.02f), SY * (W * 0.5f - 0.02f), 0.f)), FVector(0.04f, 0.04f, H), ColMetal, YawDeg, false);
		}
	}
	FRandomStream Rng(Seed);
	for (int32 i = 0; i < 5; ++i)
	{
		const float Z = 0.08f + i * 0.46f;
		InteriorBlock(TEXT("Interior_ShelfBoard"), BottomM + FVector(0.f, 0.f, Z), FVector(D, W, 0.03f), ColMetal, YawDeg, true);
		if (i < 4)
		{
			// Papkalar va qutilar.
			float Y = -W * 0.5f + 0.06f;
			while (Y < W * 0.5f - 0.12f)
			{
				const float FW = Rng.FRandRange(0.06f, 0.09f);
				const bool bBox = Rng.FRand() < 0.2f;
				const FVector Sz = bBox ? FVector(0.36f, 0.3f, 0.26f) : FVector(0.3f, FW, Rng.FRandRange(0.28f, 0.33f));
				const FLinearColor Cl = bBox ? FLinearColor(0.42f, 0.33f, 0.2f) : (Rng.FRand() < 0.5f ? FLinearColor(0.08f, 0.12f, 0.3f) : FLinearColor(0.45f, 0.42f, 0.36f));
				InteriorBlock(TEXT("Interior_Folder"), BottomM + R.RotateVector(FVector(0.f, Y + Sz.Y * 0.5f, 0.f)) + FVector(0.f, 0.f, Z + 0.015f), Sz, Cl, YawDeg, false);
				Y += Sz.Y + (Rng.FRand() < 0.15f ? 0.12f : 0.005f);
			}
		}
	}
}

// ---------------- Kamera xonasi (x -6,3..8,15; y 28,5..58,5; eshik janubda, y 43,5) ----------------
void ABurgutGreybox::DressCameraRoom()
{
	const float Floor = InteriorFloorZ(1.f, 43.5f, 2.6f);
	const float DeskTop = InteriorFloorZ(4.8f, 48.1f, 2.6f);
	UE_LOG(LogTemp, Display, TEXT("BURGUT_INTERIOR kamera xonasi: pol z=%.2f, pult stoli z=%.2f"), Floor, DeskTop);

	// 1. Navbatchi pulti: kreslo (monitorlarga qaragan), kompyuter, telefon, ratsiya, quloqchinlar, smena jurnali, krujka.
	InteriorChair(FVector(3.4f, 47.6f, Floor), 0.f);
	// Navbatchining ish stoli (0,74 m - pult 1 m baland, o'tirgan odam qo'li yetmaydi): monitor, klaviatura, sichqoncha.
	InteriorBlock(TEXT("Interior_WorkDesk"), FVector(4.05f, 47.6f, Floor), FVector(0.7f, 1.6f, 0.74f), FLinearColor(0.12f, 0.13f, 0.14f), 0.f, true);
	InteriorProp(TEXT("/Game/SecurityCameras/Meshes/SM_Computer.SM_Computer"), FVector(4.25f, 47.6f, Floor + 0.74f), 180.f, 0.42f);
	InteriorBlock(TEXT("Interior_Keyboard"), FVector(3.86f, 47.6f, Floor + 0.74f), FVector(0.16f, 0.45f, 0.025f), ColDark, 0.f, false);
	InteriorBlock(TEXT("Interior_Mouse"), FVector(3.88f, 47.98f, Floor + 0.74f), FVector(0.1f, 0.06f, 0.035f), ColDark, 0.f, false);
	InteriorProp(TEXT("/Game/SecurityCameras/Meshes/SM_Computer.SM_Computer"), FVector(5.1f, 49.6f, DeskTop), 180.f, 0.45f);
	InteriorProp(TEXT("/Game/Military_Radio/StaticMesh/SM_Telephone.SM_Telephone"), FVector(4.6f, 51.f, DeskTop), 200.f, 0.12f);
	InteriorProp(TEXT("/Game/Military_Radio/StaticMesh/SM_Radio.SM_Radio"), FVector(4.95f, 45.f, DeskTop), 180.f, 0.13f);
	InteriorProp(TEXT("/Game/Military_Radio/StaticMesh/SM_HeadphonesHolder.SM_HeadphonesHolder"), FVector(4.55f, 44.4f, DeskTop), 160.f, 0.3f);
	InteriorBlock(TEXT("Interior_Logbook"), FVector(4.4f, 48.5f, DeskTop), FVector(0.3f, 0.22f, 0.02f), ColOlive, 12.f, false);
	InteriorBlock(TEXT("Interior_Paper"), FVector(4.5f, 47.6f, DeskTop), FVector(0.3f, 0.21f, 0.005f), ColWhite, -8.f, false);
	InteriorBlock(TEXT("Interior_Mug"), FVector(4.3f, 46.6f, DeskTop), FVector(0.08f, 0.08f, 0.1f), FLinearColor(0.5f, 0.08f, 0.05f), 0.f, false);
	// Stol ustidagi iliq chiroq: pult atrofi yorug', xonaning qolgan qismi soyaroq.
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this, TEXT("Interior_DeskLight"));
		L->SetupAttachment(RootComponent);
		L->SetRelativeLocation(FVector(4.6f, 47.5f, DeskTop + 0.6f) * 100.f);
		L->SetIntensity(1200.f);
		L->SetAttenuationRadius(450.f);
		L->SetLightColor(FLinearColor(1.f, 0.82f, 0.6f));
		L->RegisterComponent();
	}
	// Monitorlar ustida shior (norvegcha: "har bir g'ayrioddiy holatni xabar qiling").
	InteriorText(TEXT("RAPPORTER ALT UVANLIG"), FVector(7.85f, 43.5f, Floor + 3.1f), 180.f, 26.f, FColor(170, 30, 25));

	// 2. Videoyozuv (DVR) burchagi: ikki server tokchasi va kabel novi.
	InteriorProp(TEXT("/Game/Fab/Server_Rack/server_rack/StaticMeshes/server_rack.server_rack"), FVector(0.9f, 57.6f, Floor), -90.f, 2.f, true);
	InteriorProp(TEXT("/Game/Fab/Server_Rack/server_rack/StaticMeshes/server_rack.server_rack"), FVector(2.2f, 57.6f, Floor), -90.f, 2.f, true);
	InteriorBlock(TEXT("Interior_CableTray"), FVector(1.5f, 57.95f, Floor + 2.5f), FVector(3.4f, 0.3f, 0.08f), ColMetal, 0.f, false);
	InteriorText(TEXT("DVR / NETT"), FVector(1.5f, 58.1f, Floor + 2.35f), -90.f, 14.f, FColor(220, 220, 220));

	// 3. Arxiv: sharqiy devor bo'ylab 4 ta metall javon + o'rtada ikki tomonlama javon (yashirinish joyi).
	for (int32 i = 0; i < 4; ++i)
	{
		InteriorShelf(FVector(-5.4f + i * 1.05f, 57.9f, Floor), -90.f, 11 + i);
	}
	InteriorShelf(FVector(-3.8f, 54.2f, Floor), 90.f, 21);
	InteriorShelf(FVector(-2.75f, 54.2f, Floor), 90.f, 22);
	InteriorText(TEXT("KONFIDENSIELT"), FVector(-3.8f, 58.15f, Floor + 2.25f), -90.f, 16.f, FColor(190, 40, 30));

	// 4. Dam olish burchagi: muzlatgich, shkaf ustida mikroto'lqinli pech va choynak, stol va ikki stul, devor soati, surat.
	InteriorBlock(TEXT("Interior_Fridge"), FVector(-5.6f, 29.3f, Floor), FVector(0.7f, 0.7f, 1.8f), ColWhite, 0.f, true);
	InteriorBlock(TEXT("Interior_Counter"), FVector(-4.2f, 29.2f, Floor), FVector(0.6f, 1.8f, 0.9f), ColWood, 90.f, true);
	InteriorBlock(TEXT("Interior_Microwave"), FVector(-4.6f, 29.2f, Floor + 0.9f), FVector(0.4f, 0.5f, 0.3f), ColDark, 0.f, false);
	InteriorBlock(TEXT("Interior_Kettle"), FVector(-3.7f, 29.2f, Floor + 0.9f), FVector(0.16f, 0.16f, 0.22f), ColWhite, 0.f, false);
	InteriorBlock(TEXT("Interior_RestTable"), FVector(-3.f, 33.f, Floor), FVector(0.8f, 0.8f, 0.74f), ColWood, 0.f, true);
	InteriorChair(FVector(-3.f, 32.2f, Floor), 90.f);
	InteriorChair(FVector(-3.f, 33.8f, Floor), -90.f);
	InteriorBlock(TEXT("Interior_ClockRim"), FVector(-1.f, 28.82f, Floor + 2.3f), FVector(0.32f, 0.04f, 0.32f), ColDark, 0.f, false);
	InteriorBlock(TEXT("Interior_ClockFace"), FVector(-1.f, 28.85f, Floor + 2.32f), FVector(0.27f, 0.02f, 0.27f), ColWhite, 0.f, false);
	InteriorBlock(TEXT("Interior_PhotoFrame"), FVector(1.5f, 28.82f, Floor + 1.4f), FVector(0.9f, 0.03f, 0.65f), ColWood, 0.f, false);
	InteriorBlock(TEXT("Interior_PhotoSnow"), FVector(1.5f, 28.85f, Floor + 1.45f), FVector(0.8f, 0.02f, 0.55f), FLinearColor(0.55f, 0.62f, 0.7f), 0.f, false);
	InteriorText(TEXT("Baza, 2019"), FVector(1.5f, 28.9f, Floor + 1.32f), 90.f, 6.f, FColor(40, 40, 40));
	InteriorProp(TEXT("/Game/MOUT_Fabrication/Meshes/Barracks/SM_ACUnit/SM_ACUnit_01.SM_ACUnit_01"), FVector(4.f, 28.95f, Floor + 2.4f), 90.f, 0.35f);

	// 5. Xona o'rtasida past hujjat shkaflari (1,1 m): cho'kib yashirinish uchun pana.
	InteriorBlock(TEXT("Interior_CabinetBank"), FVector(-0.7f, 38.5f, Floor), FVector(0.6f, 3.2f, 1.1f), ColMetal, 0.f, true);
	InteriorBlock(TEXT("Interior_CabinetBank"), FVector(-0.7f, 48.5f, Floor), FVector(0.6f, 2.4f, 1.1f), ColMetal, 0.f, true);
	InteriorProp(TEXT("/Game/Military_Radio/StaticMesh/SM_WalkieTalkie_LongAntenna.SM_WalkieTalkie_LongAntenna"), FVector(-0.7f, 37.6f, Floor + 1.1f), 30.f, 0.3f);
	InteriorBlock(TEXT("Interior_Binder"), FVector(-0.7f, 39.4f, Floor + 1.1f), FVector(0.3f, 0.24f, 0.05f), FLinearColor(0.08f, 0.12f, 0.3f), 20.f, false);
}
