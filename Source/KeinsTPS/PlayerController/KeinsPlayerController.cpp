// Fill out your copyright notice in the Description page of Project Settings.


#include "KeinsPlayerController.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/GameMode.h"
#include "KeinsTPS/Character/KeinsCharacter.h"
#include "KeinsTPS/Components/CombatComponent.h"
#include "KeinsTPS/GameMode/KeinsGameMode.h"
#include "KeinsTPS/GameState/KeinsGameState.h"
#include "KeinsTPS/HUD/Announcement.h"
#include "KeinsTPS/HUD/CharacterOverlay.h"
#include "KeinsTPS/HUD/KeinsHUD.h"
#include "KeinsTPS/PlayerState/KeinsPlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Math/UnitConversion.h"
#include "Net/UnrealNetwork.h"

void AKeinsPlayerController::BeginPlay()
{
	Super::BeginPlay();
	KeinsHUD = Cast<AKeinsHUD>(GetHUD()); //初始化HUD放前头
	//ServerCheckMatchState();
}

void AKeinsPlayerController::PollInit()
{
	if (CharacterOverlay == nullptr)
	{
		if (KeinsHUD && KeinsHUD->CharacterOverlay)
		{
			CharacterOverlay = KeinsHUD->CharacterOverlay;
			if (CharacterOverlay)
			{
				if (bInitializeHealth) SetHUDHealth(HUDHealth, HUDMaxHealth);
				if (bInitializeShield) SetHUDShield(HUDShield, HUDMaxShield);
				if (bInitializeScore) SetHUDScore(HUDScore);
				if (bInitializeDefeats) SetHUDDefeats(HUDDefeats);
				if (bInitializeCarriedAmmo) SetHUDCarriedAmmo(HUDCarriedAmmo);
				if (bInitializeWeaponAmmo) SetHUDWeaponAmmo(HUDWeaponAmmo);

				if (bInitializeGrenades)
				{
					AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(GetPawn());
					if (KeinsCharacter && KeinsCharacter->GetCombat())
					{
						SetHUDGrenades(KeinsCharacter->GetCombat()->GetGrenades());
					}
				}
			}
		}
	}
}

void AKeinsPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(InPawn);
	if (KeinsCharacter)
	{
		SetHUDHealth(KeinsCharacter->GetHealth(),KeinsCharacter->GetMaxHealth());
		SetHUDShield(KeinsCharacter->GetShield(),KeinsCharacter->GetMaxShield());
	}
}

void AKeinsPlayerController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AKeinsPlayerController,MatchState);
}

void AKeinsPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SetHUDTime();
	CheckTimeSync(DeltaTime);
	PollInit();
}

void AKeinsPlayerController::CheckTimeSync(float DeltaTime) //定期同步
{
	TimeSyncRunningTime += DeltaTime;
	if (IsLocalController() && TimeSyncRunningTime >= TimeSyncFrequency)
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
		TimeSyncRunningTime = 0.f;
	}
}

void AKeinsPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();
	if (IsLocalController())
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds()); //首次同步
	}
}

void AKeinsPlayerController::SetHUDHealth(float Health, float MaxHealth)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->CharacterOverlay && KeinsHUD->CharacterOverlay->HealthBar && KeinsHUD->CharacterOverlay->HealthText;
	if (bHUDValid)
	{
		const float HealthPercent = Health / MaxHealth;
		KeinsHUD->CharacterOverlay->HealthBar->SetPercent(HealthPercent);
		FString HealthText = FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(Health), FMath::CeilToInt(MaxHealth));
		KeinsHUD->CharacterOverlay->HealthText->SetText(FText::FromString(HealthText));
	}
	else
	{
		bInitializeHealth = true;
		HUDHealth = Health;
		HUDMaxHealth = MaxHealth;
	}
}

void AKeinsPlayerController::SetHUDShield(float Shield, float MaxShield)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->CharacterOverlay && KeinsHUD->CharacterOverlay->ShieldBar && KeinsHUD->CharacterOverlay->ShieldText;
	if (bHUDValid)
	{
		const float ShieldPercent = Shield / MaxShield;
		KeinsHUD->CharacterOverlay->ShieldBar->SetPercent(ShieldPercent);
		FString ShieldText = FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(Shield), FMath::CeilToInt(MaxShield));
		KeinsHUD->CharacterOverlay->ShieldText->SetText(FText::FromString(ShieldText));
	}
	else
	{
		bInitializeShield = true;
		HUDShield = Shield;
		HUDMaxShield = MaxShield;
	}
}

void AKeinsPlayerController::SetHUDScore(float Score)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->CharacterOverlay && KeinsHUD->CharacterOverlay->ScoreAmount;
	if (bHUDValid)
	{
		FString ScoreText = FString::Printf(TEXT("%d"), FMath::FloorToInt(Score));
		KeinsHUD->CharacterOverlay->ScoreAmount->SetText(FText::FromString(ScoreText));
	}
	else
	{
		bInitializeScore = true;
		HUDScore = Score;
	}
}

void AKeinsPlayerController::SetHUDDefeats(int32 Defeats)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->CharacterOverlay && KeinsHUD->CharacterOverlay->DefeatsAmount;
	if (bHUDValid)
	{
		FString DefeatsText = FString::Printf(TEXT("%d"), Defeats);
		KeinsHUD->CharacterOverlay->DefeatsAmount->SetText(FText::FromString(DefeatsText));
	}
	else
	{
		bInitializeDefeats = true;
		HUDDefeats = Defeats;
	}
}

void AKeinsPlayerController::SetHUDWeaponAmmo(int32 Ammo)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->CharacterOverlay && KeinsHUD->CharacterOverlay->AmmoAmount;
	if (bHUDValid)
	{
		FString AmmoText = FString::Printf(TEXT("%d"), Ammo);
		KeinsHUD->CharacterOverlay->AmmoAmount->SetText(FText::FromString(AmmoText));
	}
	else
	{
		bInitializeWeaponAmmo = true;
		HUDWeaponAmmo = Ammo;
	}
}

void AKeinsPlayerController::SetHUDCarriedAmmo(int32 CarriedAmmo)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->CharacterOverlay && KeinsHUD->CharacterOverlay->CarriedAmmoAmount;
	if (bHUDValid)
	{
		FString CarriedAmmoText = FString::Printf(TEXT("%d"), CarriedAmmo);
		KeinsHUD->CharacterOverlay->CarriedAmmoAmount->SetText(FText::FromString(CarriedAmmoText));
	}
	else
	{
		bInitializeCarriedAmmo = true;
		HUDCarriedAmmo = CarriedAmmo;
	}
}

void AKeinsPlayerController::SetHUDTimeCount(float CountTime)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->CharacterOverlay && KeinsHUD->CharacterOverlay->TimeCountText;
	if (bHUDValid)
	{
		if (CountTime < 0.f)
		{
			KeinsHUD->CharacterOverlay->TimeCountText->SetText(FText());
			return;
		}
		int32 Minutes = FMath::FloorToInt(CountTime / 60.f);
		int32 Seconds = CountTime - Minutes * 60;
		FString CountTimeText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
		KeinsHUD->CharacterOverlay->TimeCountText->SetText(FText::FromString(CountTimeText));
	}
}

void AKeinsPlayerController::SetHUDAnnouncementTimeCount(float AnnouncementCountTime)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->Announcement && KeinsHUD->Announcement->WarmupTime;
	if (bHUDValid)
	{
		if (AnnouncementCountTime < 0.f)
		{
			KeinsHUD->Announcement->WarmupTime->SetText(FText());
			return;
		}
		int32 Minutes = FMath::FloorToInt(AnnouncementCountTime / 60.f);
		int32 Seconds = AnnouncementCountTime - Minutes * 60;
		FString WarmupTimeText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
		KeinsHUD->Announcement->WarmupTime->SetText(FText::FromString(WarmupTimeText));
	}
}

void AKeinsPlayerController::SetHUDGrenades(int32 Grenades)
{
	KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
	bool bHUDValid = KeinsHUD && KeinsHUD->CharacterOverlay && KeinsHUD->CharacterOverlay->GrenadeText;
	if (bHUDValid)
	{
		FString GrenadeText = FString::Printf(TEXT("%d"), Grenades);
		KeinsHUD->CharacterOverlay->GrenadeText->SetText(FText::FromString(GrenadeText));
	}
	else
	{
		bInitializeGrenades = true;
		HUDGrenades = Grenades;
	}
}

void AKeinsPlayerController::SetHUDTime()
{
	/*float TimeLeft = 0.f;
	if (MatchState == MatchState::WaitingToStart) TimeLeft = WarmupTime - GetServerTime() + LevelStartingTime;
	else if (MatchState == MatchState::InProgress) TimeLeft = WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;
	else if (MatchState == MatchState::Cooldown) TimeLeft = CooldownTime + WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;
	uint32 SecondsLeft = FMath::CeilToInt(TimeLeft);
	if (HasAuthority())
	{
		KeinsGameMode = KeinsGameMode == nullptr ? Cast<AKeinsGameMode>(UGameplayStatics::GetGameMode(this)) : KeinsGameMode;
		if (KeinsGameMode)
		{
			SecondsLeft = FMath::CeilToInt(KeinsGameMode->GetCountDownTime() + LevelStartingTime);
		}
	}*/
	uint32 SecondsLeft = FMath::CeilToInt(MatchTime - GetServerTime());
	if (CountDownInt != SecondsLeft) //也就是类似上一帧与下一帧，发现秒数变化就改变HUD
	{
		/*if (MatchState == MatchState::WaitingToStart || MatchState == MatchState::Cooldown)
		{
			SetHUDAnnouncementTimeCount(TimeLeft);
		}
		if (MatchState == MatchState::InProgress)
		{
			SetHUDTimeCount(TimeLeft);
		}*/
		SetHUDTimeCount(MatchTime - GetServerTime());
	}
	CountDownInt = SecondsLeft;
}

void AKeinsPlayerController::ServerCheckMatchState_Implementation()
{
	AKeinsGameMode* GameMode = Cast<AKeinsGameMode>(UGameplayStatics::GetGameMode(this));
	if (GameMode)
	{
		WarmupTime = GameMode->WarmupTime;
		LevelStartingTime = GameMode->LevelStartingTime;
		MatchTime = GameMode->MatchTime;
		CooldownTime = GameMode->CooldownTime;
		MatchState = GameMode->GetMatchState();
		ClientJoinMidgame(MatchState,WarmupTime,MatchTime,LevelStartingTime,CooldownTime);
		if (KeinsHUD && MatchState == MatchState::WaitingToStart)
		{
			KeinsHUD->AddAnnouncement();
		}
	}
}

void AKeinsPlayerController::ClientJoinMidgame_Implementation(FName StateOfGame,float Warmup,float Match,float StartingTime,float Cooldown)
{
	WarmupTime = Warmup;
	LevelStartingTime = StartingTime;
	MatchTime = Match;
	CooldownTime = Cooldown;
	MatchState = StateOfGame;
	OnMatchStateSet(MatchState); //让复制最后发生
	if (KeinsHUD && MatchState == MatchState::WaitingToStart)
	{
		KeinsHUD->AddAnnouncement();
	}
}

void AKeinsPlayerController::ServerRequestServerTime_Implementation(float TimeOfClientRequest) //注意，这是在服务器端进行执行的函数内容
{
	float ServerTimeOfReceipt = GetWorld()->GetTimeSeconds();
	ClientReportServerTime(TimeOfClientRequest, ServerTimeOfReceipt);
}

void AKeinsPlayerController::ClientReportServerTime_Implementation(float TimeOfClientRequest,
	float TimeServerReceivedRequest)
{
	float RoundTripTime = GetWorld()->GetTimeSeconds() - TimeOfClientRequest; //来回时间
	float CurrentServerTime = RoundTripTime * 0.5f + TimeServerReceivedRequest; //忽略来回时间的微小差异，视去程和回程所需时间相等，加上服务器时间
	ClientServerDelta = CurrentServerTime - GetWorld()->GetTimeSeconds(); //算出时间差
}

float AKeinsPlayerController::GetServerTime()
{
	if (HasAuthority()) return GetWorld()->GetTimeSeconds();
	else return ClientServerDelta + GetWorld()->GetTimeSeconds();
}

void AKeinsPlayerController::OnMatchStateSet(FName State)
{
	MatchState = State;
	ShowMatchHUD();
}

void AKeinsPlayerController::OnRep_MatchState()
{
	ShowMatchHUD();
}

void AKeinsPlayerController::ShowMatchHUD()
{
	if (MatchState == MatchState::InProgress)
	{
		KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
		if (KeinsHUD)
		{
			KeinsHUD->AddCharacterOverlay();
			if (KeinsHUD->Announcement)
			{
				KeinsHUD->Announcement->SetVisibility(ESlateVisibility::Hidden); //不移除是因为以后还要用
			}
		}
	}
	else if (MatchState == MatchState::Cooldown)
	{
		KeinsHUD = KeinsHUD == nullptr ? Cast<AKeinsHUD>(GetHUD()) : KeinsHUD;
		if (KeinsHUD)
		{
			KeinsHUD->CharacterOverlay->RemoveFromParent();
			bool bHUDValid = KeinsHUD->Announcement && KeinsHUD->Announcement->AnnouncementText && KeinsHUD->Announcement->InfoText;
			if (bHUDValid)
			{
				KeinsHUD->Announcement->SetVisibility(ESlateVisibility::Visible); //是时候重新出现了
				FString AnnouncementText("New Match Starts In:");
				KeinsHUD->Announcement->AnnouncementText->SetText(FText::FromString(AnnouncementText));
				//获胜宣言
				AKeinsGameState* KeinsGameState = Cast<AKeinsGameState>(UGameplayStatics::GetGameState(this));
				AKeinsPlayerState* KeinsPlayerState = GetPlayerState<AKeinsPlayerState>();
				if (KeinsPlayerState && KeinsGameState)
				{
					TArray<AKeinsPlayerState*> TopScorers = KeinsGameState->TopScoringPlayers;
					FString InfoTextString;
					if (TopScorers.Num() == 0)
					{
						InfoTextString = FString("Fuck No Winners!");
					}
					else if (TopScorers.Num() == 1 && TopScorers[0] == KeinsPlayerState)
					{
						InfoTextString = FString("You Win!");
					}
					else if (TopScorers.Num() == 1)
					{
						InfoTextString = FString::Printf(TEXT("Winner: \n%s"),*TopScorers[0]->GetPlayerName());
					}
					else if (TopScorers.Num() > 1)
					{
						InfoTextString = FString("Fuck Two Winners!\n");
						for (auto TiedPlayer : TopScorers)
						{
							InfoTextString.Append(FString::Printf(TEXT("%s\n"), *TiedPlayer->GetPlayerName()));
						}
					}
				}
				KeinsHUD->Announcement->InfoText->SetText(FText());
			}
		}
		AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(GetPawn());
		if (KeinsCharacter && KeinsCharacter->GetCombat())
		{
			KeinsCharacter->bDisableGameplay = true; //禁止角色行动
			KeinsCharacter->GetCombat()->FireButtonPressed(false);
		}
	}
}