
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PickupSpawnPoint.generated.h"

class APickup;

UCLASS()
class KEINSTPS_API APickupSpawnPoint : public AActor
{
	GENERATED_BODY()
	
public:	
	APickupSpawnPoint();
	virtual void Tick(float DeltaTime) override;
	
protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere)
	TArray<TSubclassOf<APickup>> PickupClasses;

	UPROPERTY()
	TObjectPtr<APickup> SpawnedPickup;

	void SpawnPickup();
	void SpawnTimerFinished();
	UFUNCTION()
	void StartSpawnTimer(AActor* DestroyedActor); //用于绑定生成物的销毁事件，所以需要参数和宏标记

private:
	FTimerHandle SpawnTimer;
	UPROPERTY(EditAnywhere)
	float SpawnTimeMin = 1.0;
	UPROPERTY(EditAnywhere)
	float SpawnTimeMax = 5.0;
	
public:	
};
