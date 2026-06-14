// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "KeinsGameState.generated.h"

class AKeinsPlayerState;
/**
 * 
 */
UCLASS()
class KEINSTPS_API AKeinsGameState : public AGameState //使用GS而不是GSBase，对齐GM那边
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void UpdateTopScore(AKeinsPlayerState* ScoringPlayer);

	UPROPERTY(Replicated)
	TArray<AKeinsPlayerState*> TopScoringPlayers; //注意有*

private:
	float TopScore = 0.f;
};
