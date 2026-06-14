
#include "HealthPickup.h"
#include "KeinsTPS/Character/KeinsCharacter.h"
#include "KeinsTPS/Components/BuffComponent.h"

AHealthPickup::AHealthPickup()
{
	bReplicates = true;
}

void AHealthPickup::Destroyed()
{
	Super::Destroyed();
}

void AHealthPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(OtherActor);
	if (KeinsCharacter)
	{
		UBuffComponent* BuffComponent = KeinsCharacter->GetBuffComponent();
		if (BuffComponent)
		{
			BuffComponent->Heal(HealAmount,HealingTime);	
		}
	}
	Destroy();
}
