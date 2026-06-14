// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "KeinsPlayerState.generated.h"

/* 存储玩家数据 */
class AKeinsPlayerController;
class AKeinsCharacter;

UCLASS()
class KEINSTPS_API AKeinsPlayerState : public APlayerState
{
	GENERATED_BODY()
public:
	void UpdateScore();
	void UpdateDefeats();
	virtual void OnRep_Score() override;
	UFUNCTION() //Rep函数必带，score的是继承了才不用标记
	void OnRep_Defeats();
	void AddToScore(float ScoreAmount);
	void AddToDefeats(int32 DefeatsAmount);
	
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
private:
	UPROPERTY() //即使不初始化指针也能让其自动为空，而不是神秘指针
	AKeinsPlayerController* PlayerController;
	UPROPERTY()
	AKeinsCharacter* Character;

	UPROPERTY(ReplicatedUsing=OnRep_Defeats)
	int32 Defeats;

};
