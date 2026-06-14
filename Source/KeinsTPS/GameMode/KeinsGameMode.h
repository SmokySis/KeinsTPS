// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "KeinsTPS/PlayerController/KeinsPlayerController.h"
#include "KeinsGameMode.generated.h"

class AKeinsCharacter;
class AKeinsPlayerController;
class ACharacter;
class AController;

namespace MatchState
{
	extern KEINSTPS_API const FName Cooldown; //结算阶段
}

UCLASS()
class KEINSTPS_API AKeinsGameMode : public AGameMode
{
	GENERATED_BODY()
public:
	AKeinsGameMode();
	virtual void Tick(float DeltaTime) override;
	virtual void PlayerEliminated(AKeinsCharacter* ElimmedCharacter,AKeinsPlayerController* VictimController,AKeinsPlayerController* AttackerController);
	virtual void RequestRespawn(ACharacter* EliminatedCharacter,AController* EliminatedController);
	FORCEINLINE float GetCountDownTime() const { return CountDownTime; };

	UPROPERTY(EditDefaultsOnly)
	float WarmupTime = 5.f;
	UPROPERTY(EditDefaultsOnly)
	float MatchTime = 600.f;
	UPROPERTY(EditDefaultsOnly)
    float CooldownTime = 5.f;
	float LevelStartingTime = 0.f;
	
protected:
	virtual void BeginPlay() override;
	virtual void OnMatchStateSet() override;
	
private:
	float CountDownTime = 0.f;
};
