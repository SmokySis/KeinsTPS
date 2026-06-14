// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "KeinsTPS/KeinsTypes/TurningInPlace.h"
#include "KeinsAnimInstance.generated.h"

class AWeaponBase;
class AKeinsCharacter;
/**
 * 
 */
UCLASS()
class KEINSTPS_API UKeinsAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaTime) override;

private:
	UPROPERTY(BlueprintReadOnly, Category = "Character",meta = (AllowPrivateAccess=true))
	TObjectPtr<AKeinsCharacter> KeinsCharacter;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	float Speed;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bIsInAir;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bIsAccelerating; //和物理意义上的加速不同，指的是输入

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bWeaponEquipped;
	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	TObjectPtr<AWeaponBase> EquippedWeapon;
	
	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bIsCrouched;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bAiming;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	float YawOffset;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	float Lean;

	FRotator CharacterRotationLastFrame;
	FRotator CharacterRotation;
	FRotator DeltaRotation;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	float AO_Yaw;
	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	float AO_Pitch;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	FTransform LeftHandTransform;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	ETurningInPlace TurningInPlace;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	FRotator RightHandRotation;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bLocallyControlled;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bRotateRootBone;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bElimmed;

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bUseFABRIK; //不在动画蓝图里面检查，选择在这里搞个变量

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bUseAimOffsets; //不在动画蓝图里面检查，选择在这里搞个变量

	UPROPERTY(BlueprintReadOnly, Category = "Movement",meta = (AllowPrivateAccess=true))
	bool bTransformRightHand; //不在动画蓝图里面检查，选择在这里搞个变量
};
