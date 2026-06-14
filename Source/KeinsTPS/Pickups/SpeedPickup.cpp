// Fill out your copyright notice in the Description page of Project Settings.


#include "SpeedPickup.h"
#include "KeinsTPS/Character/KeinsCharacter.h"
#include "KeinsTPS/Components/BuffComponent.h"

void ASpeedPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
	
	AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(OtherActor);
	if (KeinsCharacter)
	{
		UBuffComponent* BuffComponent = KeinsCharacter->GetBuffComponent();
		if (BuffComponent)
		{
			BuffComponent->SpeedUp(BaseSpeedBuff,CrouchSpeedBuff,SpeedBuffTime);
		}
	}
	Destroy();
}
