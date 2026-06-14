#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BuffComponent.generated.h"

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class KEINSTPS_API UBuffComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UBuffComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	friend class AKeinsCharacter;

	/* Buff On */
	void Heal(float HealAmount,float HealingTime);
	void RecoverShield(float RecoverAmount,float RecoveringTime);
	void SpeedUp(float BuffBaseSpeed, float BuffCrouchSpeed, float BuffTime);
	void JumpHigher(float BuffJumpVelocity, float BuffTime);
	void InitializeMovementParams(float BaseSpeed, float CrouchSpeed, float JumpZVelocity);

protected:
	virtual void BeginPlay() override;
	void HealRampUp(float DeltaTime);
	void ShieldRampUp(float DeltaTime);

private:
	UPROPERTY()
	TObjectPtr<AKeinsCharacter> Character;

	/* Heal */
	bool bHealing = false;
	float HealingRate = 0;
	float AmountToHeal = 0;

	/* Shield */
	bool bRecovering = false;
	float RecoveringRate = 0;
	float AmountToRecover = 0;

	/* Speed */
	FTimerHandle SpeedBuffTimer;
	void ResetSpeed();
	float InitialBaseSpeed = 0;
	float InitialCrouchSpeed = 0;
	UFUNCTION(NetMulticast,Reliable)
	void MulticastSpeedUp(float BaseSpeed, float CrouchSpeed);

	/* Jump */
	FTimerHandle JumpBuffTimer;
	void ResetJump();
	float InitialJumpZVelocity = 0;
	UFUNCTION(NetMulticast,Reliable)
	void MulticastJumpHigher(float JumpVelocity);

public:	
		
};
