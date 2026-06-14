// Fill out your copyright notice in the Description page of Project Settings.


#include "AmmoPickup.h"

#include "KeinsTPS/Character/KeinsCharacter.h"
#include "KeinsTPS/Components/CombatComponent.h"

void AAmmoPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(OtherActor);
	if (KeinsCharacter)
	{
		UCombatComponent* Combat = KeinsCharacter->GetCombat();
		if (Combat)
		{
			Combat->PickupAmmo(WeaponType, AmmoAmount);
		}
	}
	Destroy();
}
