// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "KeinsPlayerController.generated.h"

class AKeinsGameMode;
class UCharacterOverlay;
class AKeinsHUD;
/**
 * 
 */
UCLASS()
class KEINSTPS_API AKeinsPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	void SetHUDHealth(float Health,float MaxHealth);
	void SetHUDShield(float Shield,float MaxShield);
	void SetHUDScore(float Score);
	void SetHUDDefeats(int32 Defeats);
	void SetHUDWeaponAmmo(int32 Ammo);
	void SetHUDCarriedAmmo(int32 CarriedAmmo);
	void SetHUDTimeCount(float CountTime);
	void SetHUDAnnouncementTimeCount(float AnnouncementCountTime);
	void SetHUDGrenades(int32 Grenades);
	virtual void OnPossess(APawn* InPawn) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	void CheckTimeSync(float DeltaTime);
	virtual void Tick(float DeltaTime) override;
	virtual void ReceivedPlayer() override; //尽早和服务器同步时间
	virtual float GetServerTime();
	void ShowMatchHUD();
	void OnMatchStateSet(FName State);
	
protected:
	virtual void BeginPlay() override;
	void SetHUDTime();
	void PollInit();

	/* 同步CS时间 */
	UFUNCTION(Server, Reliable)
	void ServerRequestServerTime(float TimeOfClientRequest); //客户端向服务器请求时间
	UFUNCTION(Client, Reliable)
	void ClientReportServerTime(float TimeOfClientRequest, float TimeServerReceivedRequest); //服务器返回时间，并将两者时间差减去获得传输时间
	float ClientServerDelta;
	UPROPERTY(EditAnywhere,Category = "Time")
	float TimeSyncFrequency = 5.f;
	float TimeSyncRunningTime = 0.f;
	
	UFUNCTION(Server, Reliable)
	void ServerCheckMatchState();
	UFUNCTION(Client, Reliable)
	void ClientJoinMidgame(FName StateOfGame,float Warmup,float Match,float StartingTime,float Cooldown);
	
private:
	UPROPERTY()
	AKeinsHUD* KeinsHUD;
	UPROPERTY()
	AKeinsGameMode* KeinsGameMode;
	UPROPERTY()
	TObjectPtr<UCharacterOverlay> CharacterOverlay;

	float MatchTime = 0.f; //从服务器的GM那里拿到
	float WarmupTime = 0.f; //从服务器的GM那里拿到
	float LevelStartingTime = 0.f; //从服务器的GM那里拿到
	float CooldownTime = 0.f; //从服务器的GM那里拿到
	uint32 CountDownInt = 0;

	UPROPERTY(ReplicatedUsing=OnRep_MatchState)
	FName MatchState;
	UFUNCTION()
	void OnRep_MatchState();

	/* Cached Overlay Data */ //这部分写的很屎
	float HUDHealth;
	float HUDMaxHealth;
	bool bInitializeHealth = false;
	float HUDShield;
	float HUDMaxShield;
	bool bInitializeShield = false;
	float HUDScore;
	bool bInitializeScore = false;
	int32 HUDDefeats;
	bool bInitializeDefeats = false;
	int32 HUDGrenades;
	bool bInitializeGrenades = false;
	int32 HUDCarriedAmmo;
	bool bInitializeCarriedAmmo = false;
	int32 HUDWeaponAmmo;
	bool bInitializeWeaponAmmo = false;
};
