#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "BurgutAgentMind.generated.h"

class ABurgutAgent;
class USoundBase;

UENUM(BlueprintType)
enum class EBurgutAgentMood : uint8
{
	Calm,
	Alert,
	Distressed
};

UENUM(BlueprintType)
enum class EBurgutAgentPolicy : uint8
{
	Manual,
	FollowLeader,
	InvestigateThreat
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBurgutAgentMoodChanged, EBurgutAgentMood, Mood);

UCLASS(ClassGroup = (Burgut))
class BURGUTAI_API UBurgutAgentMind : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Burgut|Decision")
	EBurgutAgentPolicy Policy = EBurgutAgentPolicy::Manual;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burgut|Decision")
	bool bAutonomyEnabled = false;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Burgut|Decision")
	TObjectPtr<AActor> Leader;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Burgut|Perception", meta = (ClampMin = "0"))
	float SightRange = 2200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Burgut|Perception", meta = (ClampMin = "1", ClampMax = "180"))
	float SightHalfAngle = 65.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Burgut|Memory", meta = (ClampMin = "0.5"))
	float MemorySeconds = 8.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Burgut|Speech")
	TMap<EBurgutAgentMood, TObjectPtr<USoundBase>> MoodLines;

	UPROPERTY(BlueprintAssignable, Category = "Burgut|Emotion")
	FBurgutAgentMoodChanged OnMoodChanged;

	UFUNCTION(BlueprintPure, Category = "Burgut|Emotion")
	EBurgutAgentMood GetMood() const { return Mood; }

	UFUNCTION(BlueprintPure, Category = "Burgut|Learning")
	float GetMovementConfidence() const { return MovementConfidence; }

	UFUNCTION(BlueprintPure, Category = "Burgut|Learning")
	int32 GetMoveSamples() const { return MoveSamples; }

	UFUNCTION(BlueprintPure, Category = "Burgut|Memory")
	bool GetLastThreat(FVector& Location, float& SecondsAgo) const;

	UFUNCTION(BlueprintCallable, Category = "Burgut|Team")
	bool ShareThreatWith(ABurgutAgent* Other);

	UFUNCTION(BlueprintCallable, Category = "Burgut|Speech")
	bool PlayMoodLine();

	void RecordMoveOutcome(bool bSucceeded);

	/** Tashqaridan kelgan xavf (shovqin, ratsiya): xotiraga yoziladi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|Memory")
	void ReportThreat(FVector Location);

	/** Oxirgi ko'rilgan dushman (o'yinchi, eski dushman yoki agent). */
	UFUNCTION(BlueprintPure, Category = "Burgut|Perception")
	AActor* GetLastSeenTarget() const { return LastSeenTarget.Get(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void UpdateMind();
	void ScanForThreat(const ABurgutAgent& Agent);
	void UpdateDecision(ABurgutAgent& Agent, double Now);

	FTimerHandle MindTimer;
	TWeakObjectPtr<AActor> LastSeenTarget;
	FVector LastThreatLocation = FVector::ZeroVector;
	double LastThreatTime = -1.0;
	double LastSpeechTime = -10.0;
	double NextDecisionTime = 0.0;
	float MovementConfidence = 0.5f;
	int32 MoveSamples = 0;
	EBurgutAgentMood Mood = EBurgutAgentMood::Calm;
};
