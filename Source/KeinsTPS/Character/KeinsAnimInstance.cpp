// Fill out your copyright notice in the Description page of Project Settings.


#include "KeinsAnimInstance.h"

#include "KeinsCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PawnMovementComponent.h"
#include "KeinsTPS/Weapon/WeaponBase.h"
#include "Kismet/KismetMathLibrary.h"
#include "KeinsTPS/KeinsTypes/CombatState.h"

void UKeinsAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	KeinsCharacter = Cast<AKeinsCharacter>(TryGetPawnOwner());
}

void UKeinsAnimInstance::NativeUpdateAnimation(float DeltaTime)
{
	Super::NativeUpdateAnimation(DeltaTime);

	if (KeinsCharacter == nullptr)
	{
		KeinsCharacter = Cast<AKeinsCharacter>(TryGetPawnOwner());
	}
	if (KeinsCharacter == nullptr) return;

	FVector Velocity = KeinsCharacter->GetVelocity();
	Velocity.Z = 0.f;
	Speed = Velocity.Size();

	bIsInAir = KeinsCharacter->GetMovementComponent()->IsFalling();

	bIsAccelerating = KeinsCharacter->GetCharacterMovement()->GetCurrentAcceleration().Size() > 0.f ? true : false;
	bWeaponEquipped = KeinsCharacter->IsWeaponEquipped();
	EquippedWeapon = KeinsCharacter->GetEquippedWeapon();
	bIsCrouched = KeinsCharacter->bIsCrouched;
	bAiming = KeinsCharacter->IsAiming();
	TurningInPlace = KeinsCharacter->GetTurningInPlace();
	bRotateRootBone = KeinsCharacter->ShouldRotateRootBone();
	bElimmed = KeinsCharacter->IsElimmed();

	// Offset Yaw for Strafing
	FRotator AimRotation = KeinsCharacter->GetBaseAimRotation(); //不因角色旋转改变，是世界坐标 //自动同步
	FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(KeinsCharacter->GetVelocity()); //随角色移动方向改变 //自动同步
	//UE_LOG(LogTemp, Warning, TEXT("AimRotation Yaw: %f"), AimRotation.Yaw);
	FRotator DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation, AimRotation);
	DeltaRotation = FMath::RInterpTo(DeltaRotation,DeltaRot,DeltaTime,6.f); //这个插值会走最短，从-180直接到180，不像float那样从-180到0再到180
	//因为我们的混合空间让-180和180分别是左右后退，所以float插值会经过中间的其他动画导致鬼畜，这里使用手动插值，不使用那里的平滑
	YawOffset = DeltaRotation.Yaw;

	CharacterRotationLastFrame = CharacterRotation;
	CharacterRotation = KeinsCharacter->GetActorRotation();
	const FRotator Delta = UKismetMathLibrary::NormalizedDeltaRotator(CharacterRotationLastFrame,CharacterRotation);
	const float Target = Delta.Yaw / DeltaTime; //让Delta变大并和deltaTime扯上关系
	const float Interp = FMath::FInterpTo(Lean,Target,DeltaTime,6.f); //平滑化
	Lean = FMath::Clamp(Interp, -90.f, 90.f);

	AO_Yaw = KeinsCharacter->GetAO_Yaw();
	AO_Pitch = KeinsCharacter->GetAO_Pitch();

	if (bWeaponEquipped && EquippedWeapon && EquippedWeapon->GetWeaponMesh() && KeinsCharacter->GetMesh())
	{
		LeftHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("LeftHandSocket"),RTS_World); //这里获取世界坐标
		FVector OutPosition;
		FRotator OutRotation;
		//给上面两个赋值，因为我们的右手握住武器，相对武器位置不变，所以以右手为基准，调整左手位置
		KeinsCharacter->GetMesh()->TransformToBoneSpace(FName("hand_r"),LeftHandTransform.GetLocation(),FRotator::ZeroRotator,OutPosition,OutRotation);
		LeftHandTransform.SetLocation(OutPosition);
		LeftHandTransform.SetRotation(FQuat(OutRotation)); //注意是FQuat

		if (KeinsCharacter->IsLocallyControlled()) //下面的修正角度效果就不复制了，只是给自己玩家看的 //蓝图里边还要写一层布尔混合逻辑
		{
			bLocallyControlled = true;
			FTransform RightHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("hand_r"),RTS_World);
			FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(RightHandTransform.GetLocation(),
				RightHandTransform.GetLocation() + (RightHandTransform.GetLocation() - KeinsCharacter->GetHitTarget()));
			RightHandRotation = FMath::RInterpTo(RightHandRotation,LookAtRotation,DeltaTime,30.f) ;//为了让旋转不相反
		}
	}
	bUseFABRIK = KeinsCharacter->GetCombatState() == ECombatState::ECS_Unoccupied;
	bUseAimOffsets = KeinsCharacter->GetCombatState() == ECombatState::ECS_Unoccupied && !KeinsCharacter->GetDisableGameplay();
	bTransformRightHand = KeinsCharacter->GetCombatState() == ECombatState::ECS_Unoccupied && !KeinsCharacter->GetDisableGameplay();
}
