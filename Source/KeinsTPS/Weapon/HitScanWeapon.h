// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WeaponBase.h"
#include "HitScanWeapon.generated.h"

class UParticleSystem;
class USoundCue;
/**
 * 
 */
UCLASS()
class KEINSTPS_API AHitScanWeapon : public AWeaponBase
{
	GENERATED_BODY()
public:
	virtual void Fire(const FVector& HitTarget) override;
	
protected:
	FVector TraceEndWithScatter(const FVector& TraceStart,const FVector& HitTarget);
	void WeaponTraceHit(const FVector& TraceStart,const FVector& HitTarget, FHitResult& OutHit);

	UPROPERTY(EditAnywhere)
	float Damage = 20.f;
	
	UPROPERTY(EditAnywhere)
	UParticleSystem* ImpactParticles;

	UPROPERTY(EditAnywhere)
	UParticleSystem* BeamParticles;

	UPROPERTY(EditAnywhere)
	UParticleSystem* MuzzleFlash;

	UPROPERTY(EditAnywhere)
	USoundCue* ImpactSound;

	UPROPERTY(EditAnywhere)
	USoundCue* FireSound;
	
private:
	/* 散射武器 */
	UPROPERTY(EditAnywhere,Category="Weapon Scatter")
	float DistanceToSphere = 800.f;

	UPROPERTY(EditAnywhere,Category="Weapon Scatter")
	float SphereRadius = 75.f;

	UPROPERTY(EditAnywhere,Category="Weapon Scatter")
	bool bUseScatter = false;
};
