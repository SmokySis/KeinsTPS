#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KeinsTPS/Weapon/WeaponTypes.h"
#include "Pickup.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class USphereComponent;
class USoundCue;

UCLASS()
class KEINSTPS_API APickup : public AActor
{
	GENERATED_BODY()
	
public:	
	APickup();
	virtual void Tick(float DeltaTime) override;
	virtual void Destroyed() override;

protected:
	virtual void BeginPlay() override;
	UFUNCTION()
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(EditAnywhere)
	float BaseTurnRate = 45.f;
	
private:
	UPROPERTY(EditAnywhere)
	TObjectPtr<USphereComponent> OverlapSphere;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UStaticMeshComponent> PickupMesh;

	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundCue> PickupSound;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UNiagaraComponent> PickupEffectComponent;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UNiagaraSystem> PickupEffect;

	/* 解决生成后立刻被获取然后消失的情况 */
	FTimerHandle BindOverlapTimer;
	float BindOverlapTime = 0.1f;
	void BindOverlapTimerFinished();
	
public:
	

};
