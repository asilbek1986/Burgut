#include "BurgutCharacter.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "BurgutText.h"

#include "AmmoComponent.h"
#include "BurgutDrone.h"
#include "BurgutGreybox.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "BurgutMissionState.h"
#include "BurgutSettings.h"
#include "BurgutSound.h"
#include "Kismet/KismetSystemLibrary.h"
#include "BurgutGrenade.h"
#include "BurgutGuard.h"
#include "BurgutTeamSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ABurgutCharacter::ABurgutCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
	BaseEyeHeight = 70.f;
	CrouchedEyeHeight = 35.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, BaseEyeHeight));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(85.f);

	// Avtomat: 30 o'qli magazin, xaltada 3 ta.
	// Qahramon tanasi (Manny): o'zi ko'rmaydi, lekin dron kamerasidan va soyada ko'rinadi.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> BodyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> BodyAnim(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	if (BodyMesh.Succeeded() && BodyAnim.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(BodyMesh.Object);
		GetMesh()->SetAnimInstanceClass(BodyAnim.Class);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetOwnerNoSee(true);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// Qo'ldagi qurollar: Fab'dagi haqiqiy modellar (topilmasa - oddiy shakllar).
	// O'lchamlar asset'lardan olingan: barcha qurollar +X tomonga qaragan, M1911 esa -X ga.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RifleAsset(TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/KA74U/SM_KA74U_X.SM_KA74U_X"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PistolAsset(TEXT("/Game/M1911/Meshes/NonRigged_M1911.NonRigged_M1911"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SuppressorAsset(TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/Accessories/SM_Suppressor5.SM_Suppressor5"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> KnifeAsset(TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/M9_Knife/SM_M9_Knife_X.SM_M9_Knife_X"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GrenadeAsset(TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67.SM_G67"));
	ViewRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ViewRoot"));
	ViewRoot->SetupAttachment(Camera);
	UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;
	UStaticMesh* Sphere = SphereMesh.Succeeded() ? SphereMesh.Object : nullptr;
	bRealWeaponModels = RifleAsset.Succeeded() && PistolAsset.Succeeded() && KnifeAsset.Succeeded() && GrenadeAsset.Succeeded();
	if (bRealWeaponModels)
	{
		// AK-74U: dastasi kadrning o'ng pastida, stvol oldinga.
		ViewRifle = CreateViewPart(TEXT("ViewRifle"), RifleAsset.Object, RifleViewPos, FVector(1.f));
		ViewRifle->SetRelativeRotation(FRotator(1.f, -4.f, 0.f));
		// Magazin modelning ichida bor; alohida qism kerak emas.
		ViewRifleMag = CreateViewPart(TEXT("ViewRifleMag"), nullptr, FVector::ZeroVector, FVector(1.f));
		// M1911 -X tomonga qaragan, shuning uchun 180 gradus buriladi.
		ViewPistol = CreateViewPart(TEXT("ViewPistol"), PistolAsset.Object, PistolViewPos, FVector(1.f));
		ViewPistol->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
		// Ovoz o'chirgich: stvol uchiga, +X tomonga.
		ViewPistolSuppressor = CreateViewPart(TEXT("ViewPistolSuppressor"), SuppressorAsset.Succeeded() ? SuppressorAsset.Object : nullptr,
			PistolViewPos + FVector(15.3f, 0.f, 3.6f), FVector(1.f));
		// Pichoq: tig'i -Z da, 90 gradus egilib oldinga qaraydi.
		ViewKnife = CreateViewPart(TEXT("ViewKnife"), KnifeAsset.Object, FVector(22.f, 13.f, -13.f), FVector(1.f));
		// Tig'i oldinga va sal yuqoriga, ekran markaziga qarab.
		ViewKnife->SetRelativeRotation(FRotator(120.f, -14.f, 0.f));
		ViewGrenade = CreateViewPart(TEXT("ViewGrenade"), GrenadeAsset.Object, FVector(32.f, 14.f, -12.f), FVector(1.f));
		ViewGrenade->SetRelativeRotation(FRotator(0.f, 0.f, -15.f));
	}
	else
	{
		ViewRifle = CreateViewPart(TEXT("ViewRifle"), Cube, FVector(38.f, 14.f, -16.f), FVector(0.65f, 0.045f, 0.075f));
		ViewRifleMag = CreateViewPart(TEXT("ViewRifleMag"), Cube, FVector(30.f, 14.f, -22.f), FVector(0.06f, 0.035f, 0.14f));
		ViewPistol = CreateViewPart(TEXT("ViewPistol"), Cube, FVector(32.f, 12.f, -13.f), FVector(0.22f, 0.035f, 0.06f));
		ViewPistolSuppressor = CreateViewPart(TEXT("ViewPistolSuppressor"), nullptr, FVector::ZeroVector, FVector(1.f));
		ViewKnife = CreateViewPart(TEXT("ViewKnife"), Cube, FVector(30.f, 16.f, -16.f), FVector(0.22f, 0.015f, 0.035f));
		ViewGrenade = CreateViewPart(TEXT("ViewGrenade"), Sphere, FVector(28.f, 14.f, -16.f), FVector(0.08f));
	}

	MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
	MuzzleFlash->SetupAttachment(ViewRoot);
	MuzzleFlash->SetRelativeLocation(FVector(75.f, 14.f, -14.f));
	MuzzleFlash->SetIntensity(0.f);
	MuzzleFlash->SetAttenuationRadius(600.f);
	MuzzleFlash->SetLightColor(FLinearColor(1.f, 0.75f, 0.4f));
	MuzzleFlash->SetCastShadows(false);

	Ammo = CreateDefaultSubobject<UAmmoComponent>(TEXT("Ammo"));
	Ammo->MagazineSize = 30;
	Ammo->StartingSpareMagazines = 3;
	Ammo->ReloadTime = 2.2f;

	// To'pponcha: 15 o'qli magazin, xaltada 3 ta.
	PistolAmmo = CreateDefaultSubobject<UAmmoComponent>(TEXT("PistolAmmo"));
	PistolAmmo->MagazineSize = 15;
	PistolAmmo->StartingSpareMagazines = 3;
	PistolAmmo->ReloadTime = 1.6f;

	// AK-74: avtomatik, kuchli, ovozi 60 m ga eshitiladi.
	RifleStats.Name = TEXT("AK-74");
	RifleStats.FireInterval = 0.1f;
	RifleStats.bAutomatic = true;
	RifleStats.Damage = 34.f;
	RifleStats.Range = 30000.f;
	RifleStats.BaseSpreadDeg = 0.35f;
	RifleStats.MovingSpreadDeg = 2.5f;
	RifleStats.RecoilPitchDeg = 0.45f;
	RifleStats.HearingRadius = 6000.f;

	// Ovoz o'chirgichli to'pponcha: bittadan otadi, ovozi 12 m ga eshitiladi.
	PistolStats.Name = TEXT("To'pponcha (ovozsiz)");
	PistolStats.FireInterval = 0.25f;
	PistolStats.bAutomatic = false;
	PistolStats.Damage = 28.f;
	PistolStats.Range = 5000.f;
	PistolStats.BaseSpreadDeg = 0.6f;
	PistolStats.MovingSpreadDeg = 2.0f;
	PistolStats.RecoilPitchDeg = 0.9f;
	PistolStats.HearingRadius = 1200.f;

	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxWalkSpeedCrouched = CrouchSpeed;
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->JumpZVelocity = 380.f;      // haqiqiy odam baland sakray olmaydi
	Move->AirControl = 0.1f;
	Move->BrakingDecelerationWalking = 1600.f;
}

void ABurgutCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (Ammo)
	{
		Ammo->OnReloadFinished.AddUniqueDynamic(this, &ABurgutCharacter::HandleReloadFinished);
	}
	if (PistolAmmo)
	{
		PistolAmmo->OnReloadFinished.AddUniqueDynamic(this, &ABurgutCharacter::HandleReloadFinished);
	}

	// Vaqtinchalik shakllar rangi (haqiqiy modellarda o'z materiallari bor).
	const UStaticMeshComponent* Parts[] = { ViewRifle, ViewRifleMag, ViewPistol, ViewKnife, ViewGrenade };
	for (const UStaticMeshComponent* ConstPart : bRealWeaponModels ? TArrayView<const UStaticMeshComponent* const>() : TArrayView<const UStaticMeshComponent* const>(Parts))
	{
		if (UStaticMeshComponent* Part = const_cast<UStaticMeshComponent*>(ConstPart))
		{
			if (UMaterialInstanceDynamic* Mat = Part->CreateAndSetMaterialInstanceDynamic(0))
			{
				const bool bSteel = Part == ViewKnife;
				const bool bGreen = Part == ViewGrenade;
				Mat->SetVectorParameterValue(TEXT("Color"), bSteel ? FLinearColor(0.5f, 0.52f, 0.55f) : (bGreen ? FLinearColor(0.12f, 0.16f, 0.08f) : FLinearColor(0.03f, 0.03f, 0.03f)));
			}
		}
	}

	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (Mission && Mission->bRestorePending && Mission->Checkpoint.bValid)
	{
		ApplyCheckpoint();
		ShowStatus(BTF(TEXT("Saqlangan joydan davom etilmoqda (saqlash qoldi: %d)"), Mission->GetSavesLeft()), 4.f);
	}
	else
	{
		ShowStatus(BT(TEXT("Maqsad: bazaga kirib, server xonasidan kodlarni oling. Xarita - M")), 7.f);
	}

	FBurgutSettings::Load();

	// Klaviatura darhol o'yin oynasiga tegishli bo'lsin (Enter bosish uchun oynani bosish shart emas).
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}

	// Birinchi kirishda bosh menyu, keyin brifing (qisqa kechikish bilan - boshqaruvchi ulanib olsin).
	if (Mission && !Mission->bBriefingShown)
	{
		GetWorldTimerManager().SetTimer(BriefingTimerHandle, this, &ABurgutCharacter::ShowBriefing, 0.2f, false);
	}
}

void ABurgutCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// WASD Tick ichida o'qiladi (UpdateKeyboardMovement) - BindAxisKey faqat o'q tugmalari uchun.
	PlayerInputComponent->BindAxisKey(EKeys::MouseX, this, &ABurgutCharacter::Turn);
	PlayerInputComponent->BindAxisKey(EKeys::MouseY, this, &ABurgutCharacter::LookUp);

	FInputKeyBinding& FireBinding = PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ABurgutCharacter::StartFire);
	FireBinding.bExecuteWhenPaused = true;
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &ABurgutCharacter::StopFire);
	// Bu tugmalar o'yin to'xtatilganda ham ishlaydi (brifing, o'lim, yakun ekranlari).
	FInputKeyBinding& ReloadBinding = PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ABurgutCharacter::Reload);
	ReloadBinding.bExecuteWhenPaused = true;
	FInputKeyBinding& EnterBinding = PlayerInputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ABurgutCharacter::ConfirmPressed);
	EnterBinding.bExecuteWhenPaused = true;
	PlayerInputComponent->BindKey(EKeys::F5, IE_Pressed, this, &ABurgutCharacter::SaveCheckpoint);

	// Menyu tugmalari (o'yin to'xtatilganda ham ishlaydi). Muharrirda Esc o'yinni yopadi - P ishlating.
	const FKey MenuKeys[] = { EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::Escape, EKeys::P };
	void (ABurgutCharacter::*MenuFuncs[])() = { &ABurgutCharacter::MenuUp, &ABurgutCharacter::MenuDown, &ABurgutCharacter::MenuLeft,
		&ABurgutCharacter::MenuRight, &ABurgutCharacter::BackOrPausePressed, &ABurgutCharacter::BackOrPausePressed };
	for (int32 i = 0; i < UE_ARRAY_COUNT(MenuKeys); ++i)
	{
		FInputKeyBinding& Binding = PlayerInputComponent->BindKey(MenuKeys[i], IE_Pressed, this, MenuFuncs[i]);
		Binding.bExecuteWhenPaused = true;
	}
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &ABurgutCharacter::StartSprint);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &ABurgutCharacter::StopSprint);
	PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &ABurgutCharacter::ToggleCrouch);
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &ABurgutCharacter::ToggleCrouch);
	FInputKeyBinding& SpaceBinding = PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ABurgutCharacter::JumpPressed);
	SpaceBinding.bExecuteWhenPaused = true;
	PlayerInputComponent->BindKey(EKeys::M, IE_Pressed, this, &ABurgutCharacter::ToggleMap);
	PlayerInputComponent->BindKey(EKeys::F9, IE_Pressed, this, &ABurgutCharacter::ToggleTestPassive);
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ABurgutCharacter::Interact);

	PlayerInputComponent->BindKey(EKeys::H, IE_Pressed, this, &ABurgutCharacter::UseBandage);
	PlayerInputComponent->BindKey(EKeys::J, IE_Pressed, this, &ABurgutCharacter::UseMedkit);
	PlayerInputComponent->BindKey(EKeys::B, IE_Pressed, this, &ABurgutCharacter::ToggleBinoculars);
	PlayerInputComponent->BindKey(EKeys::T, IE_Pressed, this, &ABurgutCharacter::ToggleDrone);

	PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &ABurgutCharacter::SelectRifle);
	PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ABurgutCharacter::SelectPistol);
	PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ABurgutCharacter::SelectKnife);
	PlayerInputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ABurgutCharacter::SelectGrenade);
	PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ABurgutCharacter::PrevWeapon);
	PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ABurgutCharacter::NextWeapon);
}

void ABurgutCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (StatusTimeLeft > 0.f)
	{
		StatusTimeLeft -= DeltaSeconds;
	}

	UpdateKeyboardMovement();
	UpdateViewModel(DeltaSeconds);

	// Tezlik: yugurish, oyoq jarohati (oqsoqlanish), jasad sudrash.
	float Speed = IsSprinting() ? SprintSpeed : WalkSpeed;
	if (bLegWound)
	{
		Speed *= 0.6f;
	}
	if (DraggedBody.IsValid())
	{
		Speed *= 0.5f;
	}
	GetCharacterMovement()->MaxWalkSpeed = Speed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = bLegWound ? CrouchSpeed * 0.7f : CrouchSpeed;

	if (bDead)
	{
		return;
	}

	// Qon ketishi: bint bilan bog'lanmaguncha sog'liq kamayib boradi.
	if (BleedRate > 0.f)
	{
		Health -= BleedRate * DeltaSeconds;
		if (Health <= 0.f)
		{
			Health = 0.f;
			HandleDeath();
			return;
		}
	}

	// Dron qo'lda turganda batareya sekin zaryadlanadi.
	if (!IsDroneActive() && !bDroneLost)
	{
		DroneBattery = FMath::Min(60.f, DroneBattery + DeltaSeconds / 3.f);
	}

	// Qo'l jarohati: nishon sekin tebranib turadi.
	if (bArmWound && !bBinoculars)
	{
		ArmSwayTime += DeltaSeconds;
		AddLook(FMath::Sin(ArmSwayTime * 1.3f) * 0.03f, FMath::Cos(ArmSwayTime * 1.7f) * 0.03f);
	}

	UpdateDraggedBody();
	UpdateFootsteps(DeltaSeconds);

	// Durbin: markazdagi nuqtagacha masofa.
	BinocularRangeM = -1.f;
	if (bBinoculars && Controller)
	{
		FVector ViewLoc;
		FRotator ViewRot;
		Controller->GetPlayerViewPoint(ViewLoc, ViewRot);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutBinoculars), false, this);
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLoc, ViewLoc + ViewRot.Vector() * 50000.f, ECC_Visibility, Params))
		{
			BinocularRangeM = Hit.Distance / 100.f;
		}
	}
}

// ---------------- Harakat ----------------

void ABurgutCharacter::UpdateKeyboardMovement()
{
	const APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC || bDead)
	{
		return;
	}

	const float Forward = (PC->IsInputKeyDown(EKeys::W) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::S) ? 1.f : 0.f);
	const float Right = (PC->IsInputKeyDown(EKeys::D) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::A) ? 1.f : 0.f);

	// Dron uchayotganda tugmalar dronni boshqaradi, qahramon joyida turadi.
	if (ABurgutDrone* Drone = ActiveDrone.Get())
	{
		const float Up = (PC->IsInputKeyDown(EKeys::SpaceBar) ? 1.f : 0.f)
			- ((PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C)) ? 1.f : 0.f);
		Drone->SetMoveInput(Forward, Right, Up);
		return;
	}

	if (Forward != 0.f)
	{
		AddMovementInput(GetActorForwardVector(), Forward);
	}
	if (Right != 0.f)
	{
		AddMovementInput(GetActorRightVector(), Right);
	}
}

void ABurgutCharacter::Turn(float Value)
{
	if (ABurgutDrone* Drone = ActiveDrone.Get())
	{
		Drone->AddLook(Value * MouseSensitivity * FBurgutSettings::MouseSensitivity, 0.f);
		return;
	}
	if (Value != 0.f)
	{
		AddLook(Value * MouseSensitivity * FBurgutSettings::MouseSensitivity * (bBinoculars ? 0.2f : 1.f), 0.f);
	}
}

void ABurgutCharacter::LookUp(float Value)
{
	if (ABurgutDrone* Drone = ActiveDrone.Get())
	{
		Drone->AddLook(0.f, Value * (FBurgutSettings::bInvertY ? -1.f : 1.f) * MouseSensitivity * FBurgutSettings::MouseSensitivity);
		return;
	}
	if (Value != 0.f)
	{
		AddLook(0.f, Value * (FBurgutSettings::bInvertY ? -1.f : 1.f) * MouseSensitivity * FBurgutSettings::MouseSensitivity * (bBinoculars ? 0.2f : 1.f));
	}
}

void ABurgutCharacter::AddLook(float YawDelta, float PitchDelta)
{
	if (!Controller || bDead)
	{
		return;
	}

	FRotator Rot = Controller->GetControlRotation();
	Rot.Yaw += YawDelta;
	Rot.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rot.Pitch + PitchDelta), -85.f, 85.f);
	Rot.Roll = 0.f;
	Controller->SetControlRotation(Rot);
}

bool ABurgutCharacter::IsSprinting() const
{
	return bWantsSprint && !bIsCrouched && !bLegWound && !DraggedBody.IsValid() && GetVelocity().Size2D() > 10.f;
}

float ABurgutCharacter::GetFootstepNoiseRadius() const
{
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	if (bDead || bIsCrouched || !Move || Move->IsFalling() || GetVelocity().Size2D() < 50.f)
	{
		return 0.f;
	}
	return IsSprinting() ? 1500.f : 500.f;
}

void ABurgutCharacter::StartSprint()
{
	bWantsSprint = true;
	SetBinoculars(false);
	if (bIsCrouched)
	{
		UnCrouch();
	}
	StopFire();
}

void ABurgutCharacter::StopSprint()
{
	bWantsSprint = false;
}

void ABurgutCharacter::ToggleCrouch()
{
	if (bDead || IsDroneActive())
	{
		return;
	}

	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		bWantsSprint = false;
		Crouch();
	}
}

void ABurgutCharacter::JumpPressed()
{
	// Menyu, brifing va yakun ekranlarida Probel ham "tasdiqlash" bo'lib ishlaydi.
	if (Menu != EBurgutMenu::None || IsInMenu() || bDead)
	{
		ConfirmPressed();
		return;
	}
	if (!bDead && !bIsCrouched && !IsDroneActive())
	{
		Jump();
	}
}

void ABurgutCharacter::ToggleTestPassive()
{
	UBurgutTeamSubsystem::bTestIgnoreHeroes = !UBurgutTeamSubsystem::bTestIgnoreHeroes;
	UE_LOG(LogTemp, Display, TEXT("BURGUT_TESTMODE F9 -> %d"), UBurgutTeamSubsystem::bTestIgnoreHeroes ? 1 : 0);
	if (UBurgutTeamSubsystem::bTestIgnoreHeroes)
	{
		// Trevogadagi soqchilar ham tinchlanadi.
		for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
		{
			It->CalmDownForTest();
		}
	}
	ShowStatus(UBurgutTeamSubsystem::bTestIgnoreHeroes ? BT(TEXT("SINOV REJIMI: dushmanlar sizni ko'rmaydi (F9 - o'chirish)")) : BT(TEXT("Sinov rejimi o'chirildi - dushmanlar yana ko'radi")), 3.f);
}

void ABurgutCharacter::ToggleMap()
{
	bMapOpen = !bMapOpen;
	if (bMapOpen)
	{
		StopFire();
	}
}

// ---------------- E: harakat ----------------

ABurgutGuard* ABurgutCharacter::FindBody(bool bUnlootedOnly) const
{
	ABurgutGuard* Best = nullptr;
	float BestDist = 220.f;
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		if (It->GetGuardState() != EBurgutGuardState::Dead || (bUnlootedOnly && !It->CanBeLooted()))
		{
			continue;
		}
		const float Dist = FVector::Dist2D(It->GetActorLocation(), GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = *It;
		}
	}
	return Best;
}

FString ABurgutCharacter::GetInteractPrompt() const
{
	if (bDead || bHealing)
	{
		return FString();
	}

	TActorIterator<ABurgutGreybox> Base(GetWorld());
	if (Base)
	{
		const FString BasePrompt = Base->GetInteractPrompt(this);
		if (!BasePrompt.IsEmpty())
		{
			return BasePrompt;
		}
	}

	if (DraggedBody.IsValid())
	{
		return BT(TEXT("[E] Jasadni qo'yish"));
	}
	if (FindBody(true))
	{
		return BT(TEXT("[E] Jasadni tintish (magazin, bint)"));
	}
	if (FindBody(false))
	{
		return BT(TEXT("[E] Jasadni sudrash - qorong'i joyga yashiring"));
	}
	return FString();
}

void ABurgutCharacter::Interact()
{
	if (bDead || bHealing)
	{
		return;
	}

	TActorIterator<ABurgutGreybox> Base(GetWorld());
	if (Base && Base->TryInteract(this))
	{
		return;
	}

	// Sudralayotgan jasadni qo'yish.
	if (DraggedBody.IsValid())
	{
		DraggedBody.Reset();
		ShowStatus(BT(TEXT("Jasad qo'yildi")), 1.5f);
		return;
	}

	// Avval tintamiz.
	if (ABurgutGuard* Body = FindBody(true))
	{
		Body->MarkLooted();
		for (int32 i = 0; i < MagazinesPerBody; ++i)
		{
			Ammo->AddMagazine(Ammo->MagazineSize);
		}
		const bool bFoundBandage = FMath::RandBool();
		if (bFoundBandage)
		{
			++Bandages;
		}
		ShowStatus(BTF(TEXT("+%d ta avtomat magazini%s"), MagazinesPerBody, bFoundBandage ? BT(TEXT(", +1 bint")) : TEXT("")), 2.f);
		return;
	}

	// Keyin sudrab, yashirsa bo'ladi.
	if (ABurgutGuard* Body = FindBody(false))
	{
		StopFire();
		SetBinoculars(false);
		DraggedBody = Body;
		ShowStatus(BT(TEXT("Jasadni sudrayapsiz. Qo'yish: E")), 2.f);
	}
}

void ABurgutCharacter::UpdateDraggedBody()
{
	ABurgutGuard* Body = DraggedBody.Get();
	if (!Body)
	{
		return;
	}

	// Jasad orqada, yerda sudraladi.
	const float GroundZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FVector Target = GetActorLocation() - GetActorForwardVector() * 110.f;
	Target.Z = GroundZ + 45.f;   // yelka balandligi - tana yerda sudraladi
	Body->DragTowards(Target);
}

// ---------------- Davolanish ----------------

float ABurgutCharacter::GetHealProgress() const
{
	if (!bHealing || HealDuration <= 0.f)
	{
		return 0.f;
	}
	return FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - HealStartTime) / HealDuration, 0.f, 1.f);
}

void ABurgutCharacter::UseBandage()
{
	if (bDead || bHealing)
	{
		return;
	}
	if (Bandages <= 0)
	{
		ShowStatus(BT(TEXT("Bint qolmadi")), 1.5f);
		return;
	}
	if (BleedRate <= 0.f && !bLegWound && !bArmWound)
	{
		ShowStatus(BT(TEXT("Bog'laydigan jarohat yo'q")), 1.5f);
		return;
	}
	StartHealing(false);
}

void ABurgutCharacter::UseMedkit()
{
	if (bDead || bHealing)
	{
		return;
	}
	if (Medkits <= 0)
	{
		ShowStatus(BT(TEXT("Aptechka qolmadi")), 1.5f);
		return;
	}
	if (Health >= 99.f && BleedRate <= 0.f && !bLegWound && !bArmWound)
	{
		ShowStatus(BT(TEXT("Davolanish shart emas")), 1.5f);
		return;
	}
	StartHealing(true);
}

void ABurgutCharacter::StartHealing(bool bMedkit)
{
	StopFire();
	SetBinoculars(false);
	DraggedBody.Reset();

	bHealing = true;
	bHealingWithMedkit = bMedkit;
	HealDuration = bMedkit ? MedkitTime : BandageTime;
	HealStartTime = GetWorld()->GetTimeSeconds();
	GetWorldTimerManager().SetTimer(HealTimerHandle, this, &ABurgutCharacter::FinishHealing, HealDuration, false);
	ShowStatus(bMedkit ? BT(TEXT("Aptechka ishlatilmoqda...")) : BT(TEXT("Jarohat bog'lanmoqda...")), HealDuration);
}

void ABurgutCharacter::FinishHealing()
{
	if (!bHealing || bDead)
	{
		return;
	}
	bHealing = false;

	BleedRate = 0.f;
	bLegWound = false;
	bArmWound = false;

	if (bHealingWithMedkit)
	{
		--Medkits;
		Health = FMath::Min(100.f, Health + MedkitHeal);
		ShowStatus(BT(TEXT("Aptechka ishlatildi: qon to'xtadi, sog'liq tiklandi")), 2.f);
	}
	else
	{
		--Bandages;
		Health = FMath::Min(100.f, Health + 5.f);
		ShowStatus(BT(TEXT("Jarohat bog'landi: qon to'xtadi")), 2.f);
	}
}

void ABurgutCharacter::CancelHealing()
{
	if (bHealing)
	{
		bHealing = false;
		GetWorldTimerManager().ClearTimer(HealTimerHandle);
		ShowStatus(BT(TEXT("Davolanish to'xtatildi!")), 1.5f);
	}
}

// ---------------- Durbin ----------------

void ABurgutCharacter::ToggleBinoculars()
{
	if (bDead || bHealing || DraggedBody.IsValid())
	{
		return;
	}
	SetBinoculars(!bBinoculars);
}

void ABurgutCharacter::SetBinoculars(bool bOn)
{
	if (bBinoculars == bOn)
	{
		return;
	}
	bBinoculars = bOn;
	if (bOn)
	{
		StopFire();
		bWantsSprint = false;
	}
	if (Camera)
	{
		Camera->SetFieldOfView(bOn ? 14.f : 85.f);   // ~6 barobar yaqinlashtirish
	}
}

// ---------------- Qurol almashtirish ----------------

FString ABurgutCharacter::GetWeaponName(EBurgutWeapon Weapon) const
{
	switch (Weapon)
	{
	case EBurgutWeapon::Rifle:   return BT(*RifleStats.Name);
	case EBurgutWeapon::Pistol:  return BT(*PistolStats.Name);
	case EBurgutWeapon::Knife:   return BT(TEXT("Pichoq"));
	case EBurgutWeapon::Grenade: return BT(TEXT("Granata"));
	default:                     return FString();
	}
}

UAmmoComponent* ABurgutCharacter::GetAmmo() const
{
	if (CurrentWeapon == EBurgutWeapon::Rifle)
	{
		return Ammo;
	}
	if (CurrentWeapon == EBurgutWeapon::Pistol)
	{
		return PistolAmmo;
	}
	return nullptr;
}

const FBurgutGunStats* ABurgutCharacter::GetCurrentGunStats() const
{
	if (CurrentWeapon == EBurgutWeapon::Rifle)
	{
		return &RifleStats;
	}
	if (CurrentWeapon == EBurgutWeapon::Pistol)
	{
		return &PistolStats;
	}
	return nullptr;
}

void ABurgutCharacter::SelectWeapon(EBurgutWeapon Weapon)
{
	if (bDead)
	{
		return;
	}
	if (bHealing)
	{
		return;
	}
	if (Weapon == CurrentWeapon && !bSwitchingWeapon)
	{
		return;
	}
	SetBinoculars(false);
	if (Weapon == EBurgutWeapon::Grenade && Grenades <= 0)
	{
		ShowStatus(BT(TEXT("Granata qolmadi")), 1.5f);
		return;
	}

	StopFire();
	if (Ammo)
	{
		Ammo->CancelReload();
	}
	if (PistolAmmo)
	{
		PistolAmmo->CancelReload();
	}

	// Qurolni qo'yib, boshqasini olish vaqt oladi.
	PendingWeapon = Weapon;
	bSwitchingWeapon = true;
	const float SwitchTime = (Weapon == EBurgutWeapon::Knife) ? WeaponSwitchTime * 0.6f : WeaponSwitchTime;
	GetWorldTimerManager().SetTimer(SwitchTimerHandle, this, &ABurgutCharacter::FinishWeaponSwitch, SwitchTime, false);
}

void ABurgutCharacter::FinishWeaponSwitch()
{
	CurrentWeapon = PendingWeapon;
	bSwitchingWeapon = false;
}

void ABurgutCharacter::SelectRifle()   { SelectWeapon(EBurgutWeapon::Rifle); }
void ABurgutCharacter::SelectPistol()  { SelectWeapon(EBurgutWeapon::Pistol); }
void ABurgutCharacter::SelectKnife()   { SelectWeapon(EBurgutWeapon::Knife); }
void ABurgutCharacter::SelectGrenade() { SelectWeapon(EBurgutWeapon::Grenade); }
void ABurgutCharacter::NextWeapon()    { CycleWeapon(1); }
void ABurgutCharacter::PrevWeapon()    { CycleWeapon(-1); }

void ABurgutCharacter::CycleWeapon(int32 Direction)
{
	const EBurgutWeapon From = bSwitchingWeapon ? PendingWeapon : CurrentWeapon;
	int32 Index = static_cast<int32>(From);
	for (int32 Step = 0; Step < 4; ++Step)
	{
		Index = (Index + Direction + 4) % 4;
		const EBurgutWeapon Candidate = static_cast<EBurgutWeapon>(Index);
		if (Candidate != EBurgutWeapon::Grenade || Grenades > 0)
		{
			SelectWeapon(Candidate);
			return;
		}
	}
}

// ---------------- Hujum ----------------

void ABurgutCharacter::StartFire()
{
	// Menyu, brifing va yakun ekranlarida sichqoncha chap tugmasi ham "tasdiqlash".
	if (Menu != EBurgutMenu::None || IsInMenu() || bDead)
	{
		ConfirmPressed();
		return;
	}
	if (bMapOpen)
	{
		return;
	}

	if (bSwitchingWeapon || bHealing || bBinoculars || IsDroneActive())
	{
		return;
	}

	if (DraggedBody.IsValid())
	{
		ShowStatus(BT(TEXT("Avval jasadni qo'ying (E)")), 1.5f);
		return;
	}

	if (IsSprinting())
	{
		ShowStatus(BT(TEXT("Yugurib turib hujum qilib bo'lmaydi")), 1.f);
		return;
	}

	if (CurrentWeapon == EBurgutWeapon::Knife)
	{
		KnifeAttack();
		return;
	}
	if (CurrentWeapon == EBurgutWeapon::Grenade)
	{
		ThrowGrenade();
		return;
	}

	const FBurgutGunStats* Gun = GetCurrentGunStats();
	if (!Gun)
	{
		return;
	}

	bFiring = true;

	const double Now = GetWorld()->GetTimeSeconds();
	float FirstDelay = static_cast<float>(LastShotTime + Gun->FireInterval - Now);
	if (FirstDelay <= 0.f)
	{
		FireShot();
		if (!bFiring || !Gun->bAutomatic)
		{
			bFiring = Gun->bAutomatic && bFiring;
			return;
		}
		FirstDelay = Gun->FireInterval;
	}
	else if (!Gun->bAutomatic)
	{
		// To'pponcha: hali tayyor emas - bosish e'tiborsiz qoladi.
		bFiring = false;
		return;
	}

	GetWorldTimerManager().SetTimer(FireTimerHandle, this, &ABurgutCharacter::FireShot, Gun->FireInterval, true, FirstDelay);
}

void ABurgutCharacter::StopFire()
{
	bFiring = false;
	GetWorldTimerManager().ClearTimer(FireTimerHandle);
}

void ABurgutCharacter::FireShot()
{
	const FBurgutGunStats* Gun = GetCurrentGunStats();
	UAmmoComponent* GunAmmo = GetAmmo();
	if (!bFiring || bDead || !Controller || !Gun || !GunAmmo || bSwitchingWeapon)
	{
		StopFire();
		return;
	}

	if (!GunAmmo->TryConsumeRound())
	{
		StopFire();
		FBurgutSound::Play(this, EBurgutSfx::DryFire, GetActorLocation(), 0.8f, true);
		ShowStatus(GunAmmo->IsReloading() ? BT(TEXT("Qayta o'qlanyapti...")) : BT(TEXT("Chiq! Magazin bo'sh - R bosing")), 1.5f);
		return;
	}

	UWorld* World = GetWorld();
	LastShotTime = World->GetTimeSeconds();

	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (Mission)
	{
		++Mission->Stats.ShotsFired;
	}

	FVector ViewLoc;
	FRotator ViewRot;
	Controller->GetPlayerViewPoint(ViewLoc, ViewRot);

	// Tarqalish: harakatda, havoda kattaroq; cho'kkanda kichikroq.
	float Spread = Gun->BaseSpreadDeg + Gun->MovingSpreadDeg * FMath::Clamp(GetVelocity().Size2D() / SprintSpeed, 0.f, 1.f);
	if (GetCharacterMovement()->IsFalling())
	{
		Spread += Gun->MovingSpreadDeg * 2.f;
	}
	if (bIsCrouched)
	{
		Spread *= 0.6f;
	}
	if (bArmWound)
	{
		Spread += 1.5f;   // yaralangan qo'l qurolni yaxshi ushlay olmaydi
	}

	const FVector Dir = FMath::VRandCone(ViewRot.Vector(), FMath::DegreesToRadians(Spread));
	const FVector Start = ViewLoc;
	const FVector End = Start + Dir * Gun->Range;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutShot), true, this);
	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	const FVector ImpactPoint = bHit ? FVector(Hit.ImpactPoint) : End;

	// O'q izi (trasser) - vaqtinchalik, keyin haqiqiy effekt bilan almashtiriladi.
	const FVector Muzzle = Start + ViewRot.RotateVector(FVector(40.f, 12.f, -12.f));
	DrawDebugLine(World, Muzzle, ImpactPoint, FColor(255, 210, 120), false, 0.05f, 0, 0.6f);

	if (bHit)
	{
		DrawDebugPoint(World, ImpactPoint, 7.f, FColor(255, 140, 0), false, 5.f);

		if (AActor* HitActor = Hit.GetActor())
		{
			if (Mission && HitActor->IsA(ABurgutGuard::StaticClass()))
			{
				++Mission->Stats.ShotsHit;
			}
			UGameplayStatics::ApplyPointDamage(HitActor, Gun->Damage, Dir, Hit, Controller, this, UDamageType::StaticClass());
		}

		UPrimitiveComponent* HitComp = Hit.GetComponent();
		if (HitComp && HitComp->IsSimulatingPhysics())
		{
			HitComp->AddImpulseAtLocation(Dir * 25000.f, ImpactPoint);
		}
	}

	FBurgutSound::Play(this, CurrentWeapon == EBurgutWeapon::Pistol ? EBurgutSfx::PistolShot : EBurgutSfx::RifleShot, GetActorLocation(), 1.f, true);

	// Chaqnash (ovozsiz to'pponchada deyarli yo'q) va qurol tepkisi.
	MuzzleFlashTime = CurrentWeapon == EBurgutWeapon::Pistol ? 0.02f : 0.05f;
	if (MuzzleFlash)
	{
		MuzzleFlash->SetIntensity(CurrentWeapon == EBurgutWeapon::Pistol ? 300.f : 4000.f);
	}
	RecoilKick = 1.f;

	// Tepki.
	AddLook(FMath::FRandRange(-0.15f, 0.15f), Gun->RecoilPitchDeg * FMath::FRandRange(0.8f, 1.2f));

	// O'q ovozi - atrofdagi soqchilar eshitadi.
	ABurgutGuard::ReportNoise(World, GetActorLocation(), Gun->HearingRadius, true, this);
}

void ABurgutCharacter::KnifeAttack()
{
	UWorld* World = GetWorld();
	const double Now = World->GetTimeSeconds();
	if (Now - LastMeleeTime < 0.8 || !Controller)
	{
		return;
	}
	LastMeleeTime = Now;

	// Oldindan qaraymiz: oldimizda bizni sezmagan soqchi orqasi bilan turibdimi - sanchish, aks holda silash.
	bKnifeStab = false;
	FVector ViewLoc;
	FRotator ViewRot;
	Controller->GetPlayerViewPoint(ViewLoc, ViewRot);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutKnifePre), false, this);
	FHitResult Hit;
	if (World->SweepSingleByChannel(Hit, ViewLoc, ViewLoc + ViewRot.Vector() * KnifeRange, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(15.f), Params))
	{
		if (const ABurgutGuard* Guard = Cast<ABurgutGuard>(Hit.GetActor()))
		{
			FVector ToGuard = Guard->GetActorLocation() - GetActorLocation();
			ToGuard.Z = 0.f;
			bKnifeStab = Guard->GetGuardState() != EBurgutGuardState::Dead && Guard->GetGuardState() != EBurgutGuardState::Alert
				&& FVector::DotProduct(Guard->GetActorForwardVector(), ToGuard.GetSafeNormal()) > 0.4f;
		}
	}

	// Qo'l harakati boshlanadi; tig' nishonga harakat o'rtasida yetadi.
	KnifeSwingTime = 0.f;
	const float StrikeDelay = bKnifeStab ? 0.22f : 0.14f;
	World->GetTimerManager().SetTimer(KnifeStrikeTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { KnifeStrike(); }), StrikeDelay, false);
}

void ABurgutCharacter::KnifeStrike()
{
	UWorld* World = GetWorld();
	if (!World || !Controller || bDead)
	{
		return;
	}
	FBurgutSound::Play(this, EBurgutSfx::Knife, GetActorLocation(), 0.6f, true);
	RecoilKick = -1.2f;   // butun qo'l oldinga intiladi

	FVector ViewLoc;
	FRotator ViewRot;
	Controller->GetPlayerViewPoint(ViewLoc, ViewRot);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutKnife), false, this);
	FHitResult Hit;
	if (!World->SweepSingleByChannel(Hit, ViewLoc, ViewLoc + ViewRot.Vector() * KnifeRange, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(15.f), Params))
	{
		return;
	}

	ABurgutGuard* Guard = Cast<ABurgutGuard>(Hit.GetActor());
	if (!Guard || Guard->GetGuardState() == EBurgutGuardState::Dead)
	{
		return;
	}

	// Orqadan va sezdirmay yaqinlashsa - ovozsiz zararsizlantirish.
	FVector ToGuard = Guard->GetActorLocation() - GetActorLocation();
	ToGuard.Z = 0.f;
	const bool bFromBehind = FVector::DotProduct(Guard->GetActorForwardVector(), ToGuard.GetSafeNormal()) > 0.4f;

	if (bFromBehind && Guard->GetGuardState() != EBurgutGuardState::Alert)
	{
		Guard->SilentTakedown();
		ShowStatus(BT(TEXT("Ovozsiz zararsizlantirildi")), 1.5f);
	}
	else
	{
		UGameplayStatics::ApplyPointDamage(Guard, KnifeDamage, ViewRot.Vector(), Hit, Controller, this, UDamageType::StaticClass());
	}
}

void ABurgutCharacter::UpdateKnifeSwing(float DeltaSeconds)
{
	if (!ViewKnife)
	{
		return;
	}
	if (!bKnifeBaseSet)
	{
		KnifeBasePos = ViewKnife->GetRelativeLocation();
		KnifeBaseRot = ViewKnife->GetRelativeRotation();
		bKnifeBaseSet = true;
	}
	if (KnifeSwingTime < 0.f)
	{
		return;
	}

	KnifeSwingTime += DeltaSeconds;
	const float Duration = bKnifeStab ? 0.65f : 0.45f;
	const float T = FMath::Clamp(KnifeSwingTime / Duration, 0.f, 1.f);

	// Kalit holatlar: tayyor -> orqaga tortish -> zarba -> qaytish (siljish sm, burilish gradus).
	// Silash: o'ngdan-yuqoridan chapga-pastga kesib o'tadi. Sanchish: orqaga tortib, to'g'ri oldinga suqadi va bir zum ushlab turadi.
	struct FKey { float T; FVector Pos; FRotator Rot; };
	static const FKey Slash[] = {
		{ 0.00f, FVector(0.f, 0.f, 0.f),      FRotator(0.f, 0.f, 0.f) },
		{ 0.25f, FVector(-6.f, 9.f, 7.f),     FRotator(15.f, 30.f, 20.f) },
		{ 0.50f, FVector(24.f, -18.f, -6.f),  FRotator(-10.f, -45.f, -35.f) },
		{ 0.65f, FVector(18.f, -20.f, -9.f),  FRotator(-12.f, -50.f, -40.f) },
		{ 1.00f, FVector(0.f, 0.f, 0.f),      FRotator(0.f, 0.f, 0.f) } };
	static const FKey Stab[] = {
		{ 0.00f, FVector(0.f, 0.f, 0.f),      FRotator(0.f, 0.f, 0.f) },
		{ 0.30f, FVector(-9.f, -2.f, 5.f),    FRotator(-25.f, 5.f, 0.f) },
		{ 0.42f, FVector(30.f, -7.f, -3.f),   FRotator(-40.f, -8.f, 0.f) },
		{ 0.70f, FVector(28.f, -7.f, -6.f),   FRotator(-42.f, -8.f, 10.f) },
		{ 1.00f, FVector(0.f, 0.f, 0.f),      FRotator(0.f, 0.f, 0.f) } };
	const FKey* Keys = bKnifeStab ? Stab : Slash;

	int32 I = 0;
	while (I < 3 && T > Keys[I + 1].T)
	{
		++I;
	}
	const float Seg = (T - Keys[I].T) / FMath::Max(Keys[I + 1].T - Keys[I].T, KINDA_SMALL_NUMBER);
	const float A = FMath::SmoothStep(0.f, 1.f, Seg);
	const FVector Pos = FMath::Lerp(Keys[I].Pos, Keys[I + 1].Pos, A);
	const FRotator Rot(FMath::Lerp(Keys[I].Rot.Pitch, Keys[I + 1].Rot.Pitch, A),
		FMath::Lerp(Keys[I].Rot.Yaw, Keys[I + 1].Rot.Yaw, A),
		FMath::Lerp(Keys[I].Rot.Roll, Keys[I + 1].Rot.Roll, A));

	ViewKnife->SetRelativeLocation(KnifeBasePos + Pos);
	ViewKnife->SetRelativeRotation((FQuat(KnifeBaseRot) * FQuat(Rot)).Rotator());

	if (T >= 1.f)
	{
		KnifeSwingTime = -1.f;
		ViewKnife->SetRelativeLocation(KnifeBasePos);
		ViewKnife->SetRelativeRotation(KnifeBaseRot);
	}
}

void ABurgutCharacter::ThrowGrenade()
{
	if (Grenades <= 0 || !Controller)
	{
		return;
	}

	UWorld* World = GetWorld();
	const double Now = World->GetTimeSeconds();
	if (Now - LastMeleeTime < 1.0)
	{
		return;
	}
	LastMeleeTime = Now;

	FVector ViewLoc;
	FRotator ViewRot;
	Controller->GetPlayerViewPoint(ViewLoc, ViewRot);

	// Biroz yuqoriga qaratib otiladi.
	const FVector Dir = (ViewRot.Vector() + FVector(0.f, 0.f, 0.25f)).GetSafeNormal();
	const FVector SpawnLoc = ViewLoc + ViewRot.Vector() * 60.f;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ABurgutGrenade* Grenade = World->SpawnActor<ABurgutGrenade>(ABurgutGrenade::StaticClass(), SpawnLoc, ViewRot, SpawnParams))
	{
		Grenade->Throw(Dir * GrenadeThrowSpeed + GetVelocity());
		--Grenades;
		ShowStatus(BTF(TEXT("Granata otildi! Qoldi: %d"), Grenades), 1.5f);

		if (Grenades <= 0)
		{
			SelectWeapon(EBurgutWeapon::Rifle);
		}
	}
}

void ABurgutCharacter::Reload()
{
	// O'lim yoki missiya yakuni ekranida R - missiyani boshidan boshlash.
	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (bDead || (Mission && (Mission->Phase == EBurgutMissionPhase::Failed || Mission->Phase == EBurgutMissionPhase::Complete)))
	{
		RestartMissionFresh();
		return;
	}
	if (IsInMenu())
	{
		return;
	}

	UAmmoComponent* GunAmmo = GetAmmo();
	if (bDead || !GunAmmo || bSwitchingWeapon || bHealing)
	{
		return;
	}
	SetBinoculars(false);

	if (GunAmmo->StartReload())
	{
		FBurgutSound::Play(this, EBurgutSfx::Reload, GetActorLocation(), 0.7f, true);
		StopFire();
		ShowStatus(BT(TEXT("Qayta o'qlanyapti...")), GunAmmo->ReloadTime);
	}
	else if (!GunAmmo->IsReloading())
	{
		ShowStatus(BT(TEXT("Xaltada to'laroq magazin yo'q")), 1.5f);
	}
}

void ABurgutCharacter::HandleReloadFinished()
{
	ShowStatus(BT(TEXT("Magazin almashtirildi")), 1.f);
}

// ---------------- Jarohat ----------------

float ABurgutCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead)
	{
		return 0.f;
	}

	float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Actual <= 0.f)
	{
		return 0.f;
	}

	ApplyWound(Actual, DamageEvent);
	if (IsDroneActive())
	{
		RecallDrone();   // o'q tekkanda dronni tashlab, o'ziga qaytadi
	}
	FBurgutSound::Play(this, EBurgutSfx::Hurt, GetActorLocation(), 0.9f, true);
	CancelHealing();
	Health = FMath::Max(0.f, Health - Actual);

	if (Health <= 0.f)
	{
		HandleDeath();
	}

	return Actual;
}

void ABurgutCharacter::ApplyWound(float& InOutDamage, FDamageEvent const& DamageEvent)
{
	// Jarohat joyi: o'q tekkan balandlikdan, aks holda tasodifiy (soqchi o'qi, portlash).
	enum class EZone : uint8 { Head, Torso, Arm, Leg };
	EZone Zone = EZone::Torso;

	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(DamageEvent);
		const float RelZ = Point.HitInfo.ImpactPoint.Z - GetActorLocation().Z;
		if (RelZ > 60.f)
		{
			Zone = EZone::Head;
		}
		else if (RelZ < -30.f)
		{
			Zone = EZone::Leg;
		}
		else
		{
			Zone = FMath::FRand() < 0.35f ? EZone::Arm : EZone::Torso;
		}
	}
	else if (!DamageEvent.IsOfType(FRadialDamageEvent::ClassID))
	{
		const float Roll = FMath::FRand();
		Zone = Roll < 0.05f ? EZone::Head : (Roll < 0.35f ? EZone::Leg : (Roll < 0.6f ? EZone::Arm : EZone::Torso));
	}

	switch (Zone)
	{
	case EZone::Head:
		InOutDamage *= 2.f;
		BleedRate += 0.5f;
		ShowStatus(BT(TEXT("Boshga tegdi! Qon ketyapti - H (bint)")), 2.f);
		break;
	case EZone::Leg:
		bLegWound = true;
		BleedRate += 0.3f;
		ShowStatus(BT(TEXT("Oyog'ingiz yaralandi - oqsoqlanyapsiz. H (bint)")), 2.f);
		break;
	case EZone::Arm:
		bArmWound = true;
		BleedRate += 0.2f;
		ShowStatus(BT(TEXT("Qo'lingiz yaralandi - nishon titraydi. H (bint)")), 2.f);
		break;
	default:
		BleedRate += 0.4f;
		ShowStatus(BT(TEXT("Yaralandingiz! Qon ketyapti - H (bint)")), 2.f);
		break;
	}
}

void ABurgutCharacter::HandleDeath()
{
	if (bDead)
	{
		return;
	}
	if (IsDroneActive())
	{
		RecallDrone();
	}
	bDead = true;
	bHealing = false;
	BleedRate = 0.f;
	DraggedBody.Reset();
	SetBinoculars(false);
	StopFire();
	GetWorldTimerManager().ClearTimer(HealTimerHandle);
	GetCharacterMovement()->DisableMovement();
	StatusTimeLeft = 0.f;
	GetWorldTimerManager().SetTimer(RestartTimerHandle, this, &ABurgutCharacter::PauseGame, 1.5f, false);
}

void ABurgutCharacter::RestartLevel()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

void ABurgutCharacter::ShowStatus(const FString& Text, float Seconds)
{
	StatusText = Text;
	StatusTimeLeft = Seconds;
}

// ---------------- Missiya oqimi ----------------

bool ABurgutCharacter::IsInMenu() const
{
	const UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	return Mission && Mission->Phase != EBurgutMissionPhase::Playing;
}

void ABurgutCharacter::PauseGame()
{
	if (Cast<APlayerController>(Controller))
	{
		UGameplayStatics::SetGamePaused(this, true);
	}
}

void ABurgutCharacter::ShowBriefing()
{
	if (UBurgutMissionState* Mission = UBurgutMissionState::Get(this))
	{
		// O'z-o'zini tekshirish rejimida (-BurgutShot) menyu va brifingsiz to'g'ridan-to'g'ri o'yin.
		if (FParse::Param(FCommandLine::Get(), TEXT("BurgutShot")))
		{
			Mission->bMainMenuShown = true;
			Mission->bBriefingShown = true;
			Mission->Phase = EBurgutMissionPhase::Playing;
			return;
		}
		Mission->Phase = EBurgutMissionPhase::Briefing;
		PauseGame();
		if (!Mission->bMainMenuShown)
		{
			OpenMenu(EBurgutMenu::Main);
		}
	}
}

void ABurgutCharacter::ConfirmPressed()
{
	if (Menu != EBurgutMenu::None)
	{
		MenuSelect();
		return;
	}

	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (!Mission)
	{
		return;
	}

	switch (Mission->Phase)
	{
	case EBurgutMissionPhase::Briefing:
		Mission->bBriefingShown = true;
		Mission->Phase = EBurgutMissionPhase::Playing;
		UGameplayStatics::SetGamePaused(this, false);
		ShowStatus(BT(TEXT("Maqsad: bazaga kirib, server xonasidan kodlarni oling. Xarita - M")), 6.f);
		break;

	case EBurgutMissionPhase::Failed:
		ContinueFromCheckpoint();
		break;

	case EBurgutMissionPhase::Complete:
		RestartMissionFresh();
		break;

	default:
		if (bDead)
		{
			ContinueFromCheckpoint();
		}
		break;
	}
}

void ABurgutCharacter::SaveCheckpoint()
{
	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (!Mission || bDead || IsInMenu())
	{
		return;
	}
	if (Mission->GetSavesLeft() <= 0)
	{
		ShowStatus(BT(TEXT("Saqlash imkoniyati tugagan")), 2.f);
		return;
	}
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		if (It->GetGuardState() == EBurgutGuardState::Alert)
		{
			ShowStatus(BT(TEXT("Trevoga paytida saqlab bo'lmaydi")), 2.f);
			return;
		}
	}

	FBurgutCheckpoint& CP = Mission->Checkpoint;
	CP = FBurgutCheckpoint();
	CP.bValid = true;
	CP.PlayerTransform = GetActorTransform();
	CP.Health = Health;
	CP.bLegWound = bLegWound;
	CP.bArmWound = bArmWound;
	CP.BleedRate = BleedRate;
	CP.Bandages = Bandages;
	CP.Medkits = Medkits;
	CP.Grenades = Grenades;
	CP.Weapon = static_cast<uint8>(bSwitchingWeapon ? PendingWeapon : CurrentWeapon);
	Ammo->GetState(CP.RifleMag, CP.RifleSpares);
	PistolAmmo->GetState(CP.PistolMag, CP.PistolSpares);

	TActorIterator<ABurgutGreybox> Base(GetWorld());
	if (Base)
	{
		Base->CaptureCheckpoint(CP);
	}

	++Mission->Stats.SavesUsed;
	ShowStatus(BTF(TEXT("O'yin saqlandi (qoldi: %d)"), Mission->GetSavesLeft()), 2.f);
}

void ABurgutCharacter::ApplyCheckpoint()
{
	const UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (!Mission)
	{
		return;
	}
	const FBurgutCheckpoint& CP = Mission->Checkpoint;

	Health = CP.Health;
	bLegWound = CP.bLegWound;
	bArmWound = CP.bArmWound;
	BleedRate = CP.BleedRate;
	Bandages = CP.Bandages;
	Medkits = CP.Medkits;
	Grenades = CP.Grenades;
	CurrentWeapon = static_cast<EBurgutWeapon>(CP.Weapon);
	PendingWeapon = CurrentWeapon;
	Ammo->SetState(CP.RifleMag, CP.RifleSpares);
	PistolAmmo->SetState(CP.PistolMag, CP.PistolSpares);
}

void ABurgutCharacter::ContinueFromCheckpoint()
{
	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (!Mission)
	{
		RestartLevel();
		return;
	}

	if (!Mission->Checkpoint.bValid)
	{
		RestartMissionFresh();
		return;
	}

	Mission->bRestorePending = true;
	Mission->Phase = EBurgutMissionPhase::Playing;
	Mission->FailReason.Reset();
	RestartLevel();
}

void ABurgutCharacter::RestartMissionFresh()
{
	if (UBurgutMissionState* Mission = UBurgutMissionState::Get(this))
	{
		Mission->ResetForFreshStart();
	}
	RestartLevel();
}

void ABurgutCharacter::OnMissionEnded()
{
	StopFire();
	SetBinoculars(false);
	bMapOpen = false;
	PauseGame();
}

// ---------------- Menyu ----------------

void ABurgutCharacter::UpdateFootsteps(float DeltaSeconds)
{
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const float Speed = GetVelocity().Size2D();
	if (!Move || !Move->IsMovingOnGround() || Speed < 50.f)
	{
		StepDistance = 0.f;
		return;
	}

	StepDistance += Speed * DeltaSeconds;
	const float Stride = IsSprinting() ? 110.f : 75.f;
	if (StepDistance >= Stride)
	{
		StepDistance = 0.f;
		const float Volume = bIsCrouched ? 0.12f : (IsSprinting() ? 0.6f : 0.3f);
		FBurgutSound::Play(this, EBurgutSfx::Footstep, GetActorLocation(), Volume, true);
	}
}

FString ABurgutCharacter::GetMenuTitle() const
{
	switch (Menu)
	{
	case EBurgutMenu::Main:     return BT(TEXT("KOD NOMI: BURGUT"));
	case EBurgutMenu::Pause:    return BT(TEXT("PAUZA"));
	case EBurgutMenu::Settings: return BT(TEXT("SOZLAMALAR"));
	default:                    return FString();
	}
}

TArray<FString> ABurgutCharacter::GetMenuItems() const
{
	TArray<FString> Items;
	switch (Menu)
	{
	case EBurgutMenu::Main:
		Items = { BT(TEXT("Yangi o'yin")), BT(TEXT("Sozlamalar")), BT(TEXT("Chiqish")) };
		break;

	case EBurgutMenu::Pause:
	{
		const UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
		const bool bHasSave = Mission && Mission->Checkpoint.bValid;
		Items = { BT(TEXT("Davom etish")), BT(TEXT("Sozlamalar")),
			bHasSave ? BT(TEXT("Saqlangan joydan davom etish")) : BT(TEXT("Saqlangan joydan davom etish (saqlash yo'q)")),
			BT(TEXT("Missiyani boshidan boshlash")), BT(TEXT("O'yindan chiqish")) };
		break;
	}

	case EBurgutMenu::Settings:
		Items.Add(BTF(TEXT("Sichqoncha sezgirligi:   < %.1f >"), FBurgutSettings::MouseSensitivity));
		Items.Add(BTF(TEXT("Ovoz balandligi:   < %d%% >"), FMath::RoundToInt(FBurgutSettings::Volume * 100.f)));
		Items.Add(BTF(TEXT("Sichqoncha Y teskari:   %s"), FBurgutSettings::bInvertY ? BT(TEXT("Ha")) : BT(TEXT("Yo'q"))));
		Items.Add(BTF(TEXT("Qiyinlik:   < %s >"), *FBurgutSettings::GetDifficultyName()));
		Items.Add(BTF(TEXT("Til / Язык / Language:   < %s >"), *BurgutText::GetLanguageName(BurgutText::GetLanguage())));
		Items.Add(BT(TEXT("Orqaga")));
		break;

	default:
		break;
	}
	return Items;
}

void ABurgutCharacter::OpenMenu(EBurgutMenu NewMenu)
{
	if (NewMenu == EBurgutMenu::Settings)
	{
		MenuBeforeSettings = Menu;
	}
	Menu = NewMenu;
	MenuIndex = 0;
	StopFire();
	SetBinoculars(false);
	PauseGame();
}

void ABurgutCharacter::CloseMenu()
{
	Menu = EBurgutMenu::None;
	const UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	// Brifing hali ochiq bo'lsa, o'yin to'xtab turaveradi.
	if (!Mission || Mission->Phase == EBurgutMissionPhase::Playing)
	{
		UGameplayStatics::SetGamePaused(this, false);
	}
}

void ABurgutCharacter::MenuUp()
{
	const int32 Count = GetMenuItems().Num();
	if (Menu != EBurgutMenu::None && Count > 0)
	{
		MenuIndex = (MenuIndex - 1 + Count) % Count;
	}
}

void ABurgutCharacter::MenuDown()
{
	const int32 Count = GetMenuItems().Num();
	if (Menu != EBurgutMenu::None && Count > 0)
	{
		MenuIndex = (MenuIndex + 1) % Count;
	}
}

void ABurgutCharacter::MenuLeft()
{
	if (Menu == EBurgutMenu::Settings)
	{
		AdjustSetting(-1);
	}
}

void ABurgutCharacter::MenuRight()
{
	if (Menu == EBurgutMenu::Settings)
	{
		AdjustSetting(1);
	}
}

void ABurgutCharacter::AdjustSetting(int32 Direction)
{
	switch (MenuIndex)
	{
	case 0:
		FBurgutSettings::MouseSensitivity = FMath::Clamp(FBurgutSettings::MouseSensitivity + 0.1f * Direction, 0.2f, 3.f);
		break;
	case 1:
		FBurgutSettings::Volume = FMath::Clamp(FBurgutSettings::Volume + 0.1f * Direction, 0.f, 1.f);
		FBurgutSound::Play(this, EBurgutSfx::DryFire, GetActorLocation(), 1.f, true);
		break;
	case 2:
		FBurgutSettings::bInvertY = !FBurgutSettings::bInvertY;
		break;
	case 3:
		FBurgutSettings::Difficulty = (FBurgutSettings::Difficulty + Direction + 3) % 3;
		break;
	case 4:
		FBurgutSettings::Language = (FBurgutSettings::Language + Direction + 3) % 3;
		BurgutText::SetLanguage(FBurgutSettings::Language);
		break;
	default:
		break;
	}
	FBurgutSettings::Save();
}

void ABurgutCharacter::MenuSelect()
{
	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);

	switch (Menu)
	{
	case EBurgutMenu::Main:
		if (MenuIndex == 0)
		{
			// Yangi o'yin -> brifing.
			if (Mission)
			{
				Mission->bMainMenuShown = true;
				Mission->Phase = EBurgutMissionPhase::Briefing;
			}
			Menu = EBurgutMenu::None;
		}
		else if (MenuIndex == 1)
		{
			OpenMenu(EBurgutMenu::Settings);
		}
		else
		{
			QuitGame();
		}
		break;

	case EBurgutMenu::Pause:
		switch (MenuIndex)
		{
		case 0:
			CloseMenu();
			break;
		case 1:
			OpenMenu(EBurgutMenu::Settings);
			break;
		case 2:
			if (Mission && Mission->Checkpoint.bValid)
			{
				Menu = EBurgutMenu::None;
				ContinueFromCheckpoint();
			}
			break;
		case 3:
			Menu = EBurgutMenu::None;
			RestartMissionFresh();
			break;
		default:
			QuitGame();
			break;
		}
		break;

	case EBurgutMenu::Settings:
		if (MenuIndex == 5)
		{
			// Orqaga.
			const EBurgutMenu Back = MenuBeforeSettings;
			Menu = Back;
			MenuIndex = 0;
			if (Back == EBurgutMenu::None)
			{
				CloseMenu();
			}
		}
		else
		{
			AdjustSetting(1);
		}
		break;

	default:
		break;
	}
}

void ABurgutCharacter::BackOrPausePressed()
{
	if (Menu == EBurgutMenu::Settings)
	{
		Menu = MenuBeforeSettings;
		MenuIndex = 0;
		if (Menu == EBurgutMenu::None)
		{
			CloseMenu();
		}
		return;
	}
	if (Menu == EBurgutMenu::Pause)
	{
		CloseMenu();
		return;
	}
	if (Menu == EBurgutMenu::None && !bDead && !IsInMenu())
	{
		OpenMenu(EBurgutMenu::Pause);
	}
}

void ABurgutCharacter::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, Cast<APlayerController>(Controller), EQuitPreference::Quit, false);
}

// ---------------- Qo'ldagi qurol ko'rinishi ----------------

UStaticMeshComponent* ABurgutCharacter::CreateViewPart(const TCHAR* Name, UStaticMesh* InMesh, const FVector& Location, const FVector& Scale)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(ViewRoot);
	if (InMesh)
	{
		Part->SetStaticMesh(InMesh);
	}
	Part->SetRelativeLocation(Location);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(false);
	Part->SetOnlyOwnerSee(true);
	return Part;
}

void ABurgutCharacter::UpdateViewModel(float DeltaSeconds)
{
	if (!ViewRoot)
	{
		return;
	}

	// Faqat tanlangan qurol ko'rinadi; durbin, sudrash va davolanishda qo'l bo'sh.
	const bool bHandsBusy = bDead || bBinoculars || bHealing || DraggedBody.IsValid() || bMapOpen || IsDroneActive();
	const EBurgutWeapon Shown = bSwitchingWeapon ? PendingWeapon : CurrentWeapon;
	if (ViewRifle)
	{
		ViewRifle->SetVisibility(!bHandsBusy && Shown == EBurgutWeapon::Rifle);
	}
	if (ViewRifleMag)
	{
		ViewRifleMag->SetVisibility(!bHandsBusy && Shown == EBurgutWeapon::Rifle);
	}
	if (ViewPistol)
	{
		ViewPistol->SetVisibility(!bHandsBusy && Shown == EBurgutWeapon::Pistol);
	}
	if (ViewPistolSuppressor)
	{
		ViewPistolSuppressor->SetVisibility(!bHandsBusy && Shown == EBurgutWeapon::Pistol);
	}
	if (MuzzleFlash)
	{
		// Chaqnash stvol uchida: avtomatda 64 sm, to'pponchada ovoz o'chirgich oxirida.
		MuzzleFlash->SetRelativeLocation(Shown == EBurgutWeapon::Pistol
			? PistolViewPos + FVector(33.f, 0.f, 3.6f)
			: RifleViewPos + FVector(47.f, -3.3f, 8.5f));
	}
	if (ViewKnife)
	{
		ViewKnife->SetVisibility(!bHandsBusy && Shown == EBurgutWeapon::Knife);
	}
	UpdateKnifeSwing(DeltaSeconds);
	if (ViewGrenade)
	{
		ViewGrenade->SetVisibility(!bHandsBusy && Shown == EBurgutWeapon::Grenade && Grenades > 0);
	}

	// Yurganda chayqalish, qurol almashtirilganda pastga tushadi, otganda orqaga tepadi.
	const float Speed = GetVelocity().Size2D();
	BobTime += DeltaSeconds * (IsSprinting() ? 14.f : 9.f) * FMath::Clamp(Speed / WalkSpeed, 0.f, 1.5f);
	const float BobAmount = FMath::Clamp(Speed / WalkSpeed, 0.f, 1.5f);
	RecoilKick = FMath::FInterpTo(RecoilKick, 0.f, DeltaSeconds, 18.f);

	FVector Offset(0.f, 0.f, 0.f);
	Offset.Y = FMath::Sin(BobTime) * 0.6f * BobAmount;
	Offset.Z = -FMath::Abs(FMath::Cos(BobTime)) * 0.8f * BobAmount;
	Offset.X = -RecoilKick * 3.f;
	if (bSwitchingWeapon)
	{
		Offset.Z -= 12.f;
	}
	if (IsSprinting())
	{
		Offset.Z -= 4.f;
		Offset.Y += 3.f;
	}
	ViewRoot->SetRelativeLocation(FMath::VInterpTo(ViewRoot->GetRelativeLocation(), Offset, DeltaSeconds, 14.f));

	// Chaqnash yorug'ligi tez so'nadi.
	if (MuzzleFlashTime > 0.f)
	{
		MuzzleFlashTime -= DeltaSeconds;
		if (MuzzleFlashTime <= 0.f && MuzzleFlash)
		{
			MuzzleFlash->SetIntensity(0.f);
		}
	}
}

// ---------------- Dron ----------------

void ABurgutCharacter::ToggleDrone()
{
	if (IsDroneActive())
	{
		RecallDrone();
		return;
	}
	if (bDead || bHealing || DraggedBody.IsValid() || IsInMenu())
	{
		return;
	}
	if (bDroneLost)
	{
		ShowStatus(BT(TEXT("Dron yo'qotilgan")), 1.5f);
		return;
	}
	if (DroneBattery < 5.f)
	{
		ShowStatus(BT(TEXT("Dron batareyasi zaryadlanmoqda...")), 1.5f);
		return;
	}

	APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector SpawnLoc = GetActorLocation() + FVector(0.f, 0.f, 160.f) + GetActorForwardVector() * 40.f;
	ABurgutDrone* Drone = GetWorld()->SpawnActor<ABurgutDrone>(ABurgutDrone::StaticClass(), SpawnLoc, FRotator(0.f, GetActorRotation().Yaw, 0.f), Params);
	if (!Drone)
	{
		return;
	}

	StopFire();
	SetBinoculars(false);
	bWantsSprint = false;
	Drone->Launch(this, DroneBattery, GetControlRotation().Yaw);
	ActiveDrone = Drone;

	GetMesh()->SetOwnerNoSee(false);   // dron kamerasidan o'zingizni ko'rasiz
	PC->SetViewTargetWithBlend(Drone, 0.4f);
	ShowStatus(BT(TEXT("Dron uchirildi: WASD, Probel/Ctrl - balandlik. T - qaytarish")), 3.f);
}

void ABurgutCharacter::RecallDrone()
{
	ABurgutDrone* Drone = ActiveDrone.Get();
	if (!Drone)
	{
		return;
	}

	DroneBattery = Drone->GetBattery();
	ActiveDrone.Reset();
	Drone->Destroy();

	GetMesh()->SetOwnerNoSee(true);
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		PC->SetViewTargetWithBlend(this, 0.3f);
	}
}

void ABurgutCharacter::OnDroneLost(bool bShotDown)
{
	RecallDrone();
	bDroneLost = true;
	DroneBattery = 0.f;
	ShowStatus(bShotDown ? BT(TEXT("Dron otib tushirildi! Soqchilar nimadir borligini sezdi")) : BT(TEXT("Dron yo'qotildi")), 3.f);
}
