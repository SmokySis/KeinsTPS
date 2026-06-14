
#include "PickupSpawnPoint.h"

#include "Pickup.h"

APickupSpawnPoint::APickupSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
}

void APickupSpawnPoint::BeginPlay()
{
	Super::BeginPlay();
	StartSpawnTimer((AActor*)nullptr); //特殊时间特殊用法
}

void APickupSpawnPoint::SpawnPickup()
{
	int32 NumOfPickups = PickupClasses.Num();
	if (NumOfPickups > 0)
	{
		int32 Selection = FMath::RandRange(0,NumOfPickups-1);
		SpawnedPickup = GetWorld()->SpawnActor<APickup>(PickupClasses[Selection],GetActorTransform());

		if (HasAuthority() && SpawnedPickup)
		{
			SpawnedPickup->OnDestroyed.AddDynamic(this,&ThisClass::StartSpawnTimer);
		}
	}
}

void APickupSpawnPoint::SpawnTimerFinished()
{
	if (HasAuthority())
	{
		SpawnPickup();
	}
}

void APickupSpawnPoint::StartSpawnTimer(AActor* DestroyedActor)
{
	const float SpawnTime = FMath::RandRange(SpawnTimeMin,SpawnTimeMax);
	GetWorldTimerManager().SetTimer(SpawnTimer,this,&ThisClass::SpawnTimerFinished,SpawnTime);
}

void APickupSpawnPoint::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

