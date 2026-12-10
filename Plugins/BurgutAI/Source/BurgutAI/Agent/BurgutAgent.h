#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "BurgutAgentTypes.h"
#include "BurgutTeamMember.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "BurgutAgent.generated.h"

class UBurgutHealthComponent;
class UBurgutAgentMind;

UENUM(BlueprintType)
enum class EBurgutAgentOrder : uint8
{
	Idle,
	Follow,
	MoveToPoint,
	Hold,
	MoveFailed,
	Disabled
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBurgutAgentOrderChanged, EBurgutAgentOrder, Order);

UCLASS()
class BURGUTAI_API ABurgutAgentController : public AAIController
{
	GENERATED_BODY()

public:
	bool Follow(AActor* Leader, float Distance);
	bool GoTo(const FVector& Destination, float AcceptanceRadius);
	bool Hold();
	void DisableAgent();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

private:
	bool CanAcceptOrder() const;
	void CancelOrder();
	void UpdateFollow();
	void SetOrder(EBurgutAgentOrder NewOrder);

	TWeakObjectPtr<AActor> FollowTarget;
	FTimerHandle FollowTimer;
	FAIRequestID ActiveMove = FAIRequestID::InvalidRequest;
	float FollowRadius = 250.f;
	EBurgutAgentOrder Order = EBurgutAgentOrder::Idle;
};

UCLASS(Blueprintable)
class BURGUTAI_API ABurgutAgent : public ACharacter, public IBurgutTeamMember
{
	GENERATED_BODY()

public:
	ABurgutAgent();

	// IBurgutTeamMember: yangi agentlar jamoa ro'yxatida, shovqin va ratsiyani eshitadi.
	virtual EBurgutTeam GetBurgutTeam() const override { return Team; }
	virtual bool IsTeamMemberAlive() const override { return IsAgentAlive(); }
	virtual void OnTeamNoise(const FVector& Location, EBurgutNoiseType Type) override;
	virtual void OnTeamAlert(const FVector& Location) override;
	virtual bool GetLastThreatLocation(FVector& OutLocation) const override;

	UFUNCTION(BlueprintCallable, Category = "Burgut|Agent")
	bool FollowActor(AActor* Leader, float Distance = 250.f);

	UFUNCTION(BlueprintCallable, Category = "Burgut|Agent")
	bool MoveToPoint(FVector Destination, float AcceptanceRadius = 80.f);

	UFUNCTION(BlueprintCallable, Category = "Burgut|Agent")
	bool HoldPosition();

	UFUNCTION(BlueprintPure, Category = "Burgut|Agent")
	EBurgutAgentOrder GetOrder() const { return CurrentOrder; }

	UPROPERTY(BlueprintAssignable, Category = "Burgut|Agent")
	FBurgutAgentOrderChanged OnOrderChanged;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Burgut|Agent")
	TObjectPtr<UBurgutHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Burgut|Agent")
	TObjectPtr<UBurgutAgentMind> Mind;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Burgut|Agent")
	EBurgutTeam Team = EBurgutTeam::Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burgut|Agent")
	FName Squad;

	UFUNCTION(BlueprintPure, Category = "Burgut|Animation")
	float GetGroundSpeed() const;

	UFUNCTION(BlueprintPure, Category = "Burgut|Animation")
	bool IsAgentAlive() const;

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Burgut|Agent", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

private:
	friend class ABurgutAgentController;
	void RecordMoveOutcome(bool bSucceeded);
	void UpdateOrder(EBurgutAgentOrder NewOrder);

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	EBurgutAgentOrder CurrentOrder = EBurgutAgentOrder::Idle;
};
