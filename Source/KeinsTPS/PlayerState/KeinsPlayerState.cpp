// Fill out your copyright notice in the Description page of Project Settings.


#include "KeinsPlayerState.h"
#include "KeinsTPS/Character/KeinsCharacter.h"
#include "KeinsTPS/PlayerController/KeinsPlayerController.h"
#include "Net/UnrealNetwork.h"

void AKeinsPlayerState::UpdateScore()
{
	Character = Character == nullptr ? Cast<AKeinsCharacter>(GetPawn()) : Character;
	if (Character)
	{
		PlayerController = PlayerController == nullptr ? Cast<AKeinsPlayerController>(Character->Controller) : PlayerController;
		if (PlayerController)
		{
			PlayerController->SetHUDScore(GetScore());
		}
	}
}

void AKeinsPlayerState::UpdateDefeats()
{
	Character = Character == nullptr ? Cast<AKeinsCharacter>(GetPawn()) : Character;
	if (Character)
	{
		PlayerController = PlayerController == nullptr ? Cast<AKeinsPlayerController>(Character->Controller) : PlayerController;
		if (PlayerController)
		{
			PlayerController->SetHUDDefeats(Defeats);
		}
	}
}

void AKeinsPlayerState::AddToScore(float ScoreAmount) //实际上是服务端的分数同步函数
{
	SetScore(GetScore() + ScoreAmount);
	UpdateScore();
}

void AKeinsPlayerState::AddToDefeats(int32 DefeatsAmount)
{
	Defeats += DefeatsAmount;
	UpdateDefeats();
}

void AKeinsPlayerState::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AKeinsPlayerState,Defeats); //Score自带复制
}

void AKeinsPlayerState::OnRep_Score() //客户端函数
{
	Super::OnRep_Score();
	UpdateScore();
}

void AKeinsPlayerState::OnRep_Defeats()
{
	UpdateDefeats();
}


