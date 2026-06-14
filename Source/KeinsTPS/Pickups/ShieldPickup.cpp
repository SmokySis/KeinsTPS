// Fill out your copyright notice in the Description page of Project Settings.


#include "ShieldPickup.h"
#include "KeinsTPS/Character/KeinsCharacter.h"
#include "KeinsTPS/Components/BuffComponent.h"

AShieldPickup::AShieldPickup()
{
	bReplicates = true;
}

void AShieldPickup::Destroyed()
{
	Super::Destroyed();
}

void AShieldPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(OtherActor);
	if (KeinsCharacter)
	{
		UBuffComponent* BuffComponent = KeinsCharacter->GetBuffComponent();
		if (BuffComponent)
		{
			BuffComponent->RecoverShield(RecoverAmount,RecoveringTime);
		}
	}
	Destroy();
}
