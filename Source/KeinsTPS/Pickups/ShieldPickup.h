// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Pickup.h"
#include "ShieldPickup.generated.h"

/**
 * 
 */
UCLASS()
class KEINSTPS_API AShieldPickup : public APickup
{
	GENERATED_BODY()
public:
	AShieldPickup();
	virtual void Destroyed() override;

protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere)
	float RecoverAmount = 50.f;

	UPROPERTY(EditAnywhere)
	float RecoveringTime = 2.f;
};
