// Fill out your copyright notice in the Description page of Project Settings.


#include "KeinsGameMode.h"

#include "GameFramework/PlayerStart.h"
#include "KeinsTPS/Character/KeinsCharacter.h"
#include "KeinsTPS/GameState/KeinsGameState.h"
#include "KeinsTPS/PlayerState/KeinsPlayerState.h"
#include "Kismet/GameplayStatics.h"

namespace MatchState
{
	const FName Cooldown = FName("Cooldown");
}

AKeinsGameMode::AKeinsGameMode()
{
	bDelayedStart = false; //和MatchState有关
}

void AKeinsGameMode::BeginPlay()
{
	Super::BeginPlay();
	LevelStartingTime = GetWorld()->GetTimeSeconds(); //GM只在服务器存在
}

void AKeinsGameMode::OnMatchStateSet()
{
	Super::OnMatchStateSet();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AKeinsPlayerController* KeinsPlayer = Cast<AKeinsPlayerController>(*It);
		if (KeinsPlayer)
		{
			KeinsPlayer->OnMatchStateSet(MatchState);
		}
	}
}

void AKeinsGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	/*if (MatchState == MatchState::WaitingToStart)
	{
		CountDownTime = WarmupTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if (CountDownTime <= 0.f)
		{
			StartMatch();
		}
	}
	else if (MatchState == MatchState::InProgress)
	{
		CountDownTime = WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if (CountDownTime <= 0.f)
		{
			SetMatchState(MatchState::Cooldown);
		}
	}
	else if (MatchState == MatchState::Cooldown)
	{
		CountDownTime = CooldownTime + WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if (CountDownTime <= 0.f)
		{
			RestartGame(); //只对服务器生效
		}
	}*/
}

void AKeinsGameMode::PlayerEliminated(AKeinsCharacter* ElimmedCharacter, AKeinsPlayerController* VictimController,
                                      AKeinsPlayerController* AttackerController)
{
	AKeinsPlayerState* AttackerPS = AttackerController ? Cast<AKeinsPlayerState>(AttackerController->PlayerState) : nullptr;
	AKeinsPlayerState* VictimPS = VictimController ? Cast<AKeinsPlayerState>(VictimController->PlayerState) : nullptr;
	AKeinsGameState* KeinsGameState = GetGameState<AKeinsGameState>(); //GM专用函数
	if (AttackerPS && AttackerPS != VictimPS && GameState)
	{
		AttackerPS->AddToScore(1.f);
		KeinsGameState->UpdateTopScore(AttackerPS);
	}
	if (VictimPS)
	{
		VictimPS->AddToDefeats(1);
	}
	if (ElimmedCharacter)
	{
		ElimmedCharacter->Elim();
	}
}

void AKeinsGameMode::RequestRespawn(ACharacter* EliminatedCharacter, AController* EliminatedController)
{
	if (EliminatedCharacter)
	{
		EliminatedCharacter->Reset(); //解除和controller的连接？
		EliminatedCharacter->Destroy(); //只毁灭pawn而保存state和controller等
	}
	if (EliminatedController) //随机选择一个出生点
	{
		TArray<AActor*> PlayerStarts;
		UGameplayStatics::GetAllActorsOfClass(this,APlayerStart::StaticClass(),PlayerStarts);
		int32 Selection = FMath::RandRange(0,PlayerStarts.Num()-1); //长度减一为序列号
		RestartPlayerAtPlayerStart(EliminatedController,PlayerStarts[Selection]);
	}
}
