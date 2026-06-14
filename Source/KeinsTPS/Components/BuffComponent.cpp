
#include "BuffComponent.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "KeinsTPS/Character/KeinsCharacter.h"

UBuffComponent::UBuffComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UBuffComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UBuffComponent::InitializeMovementParams(float BaseSpeed, float CrouchSpeed, float JumpZVelocity)
{
	InitialBaseSpeed = BaseSpeed;
	InitialCrouchSpeed = CrouchSpeed;
	InitialJumpZVelocity = JumpZVelocity;
}

void UBuffComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	HealRampUp(DeltaTime);
	ShieldRampUp(DeltaTime);
}

void UBuffComponent::Heal(float HealAmount, float HealingTime)
{
	bHealing = true;
	HealingRate = HealAmount / HealingTime;
	AmountToHeal += HealAmount; //+=?
}

void UBuffComponent::HealRampUp(float DeltaTime)
{
	if (!bHealing || Character == nullptr || Character->IsElimmed()) return;
	const float HealThisFrame = HealingRate * DeltaTime;
	Character->SetHealth(FMath::Clamp(Character->GetHealth() + HealThisFrame, 0.f, Character->GetMaxHealth()));
	Character->UpdateHUDHealth();
	AmountToHeal -= HealThisFrame;

	if (AmountToHeal <= 0.f || Character->GetHealth() >= Character->GetMaxHealth())
	{
		bHealing = false;
		AmountToHeal = 0.f;
	}
}

void UBuffComponent::RecoverShield(float RecoverAmount,float RecoveringTime)
{
	bRecovering = true;
	RecoveringRate = RecoverAmount / RecoveringTime;
	AmountToRecover += RecoverAmount; //+=?
}

void UBuffComponent::ShieldRampUp(float DeltaTime)
{
	if (!bRecovering || Character == nullptr || Character->IsElimmed()) return;
	const float RecoverThisFrame = RecoveringRate * DeltaTime;
	Character->SetShield(FMath::Clamp(Character->GetShield() + RecoverThisFrame, 0.f, Character->GetMaxShield()));
	Character->UpdateHUDShield();
	AmountToRecover -= RecoverThisFrame;

	if (AmountToRecover <= 0.f || Character->GetShield() >= Character->GetMaxShield())
	{
		bRecovering = false;
		AmountToRecover = 0.f;
	}
}

void UBuffComponent::ResetSpeed()
{
	if (Character == nullptr || Character->GetCharacterMovement() == nullptr) return;
	Character->GetCharacterMovement()->MaxWalkSpeed = InitialBaseSpeed;
	Character->GetCharacterMovement()->MaxWalkSpeedCrouched = InitialCrouchSpeed;
	MulticastSpeedUp(InitialBaseSpeed,InitialCrouchSpeed);
}

void UBuffComponent::ResetJump()
{
	if (Character == nullptr || Character->GetCharacterMovement() == nullptr) return;
	Character->GetCharacterMovement()->JumpZVelocity = InitialJumpZVelocity;
	MulticastJumpHigher(InitialJumpZVelocity);
}

void UBuffComponent::SpeedUp(float BuffBaseSpeed, float BuffCrouchSpeed, float BuffTime)
{
	if (Character == nullptr) return;
	Character->GetWorldTimerManager().SetTimer(SpeedBuffTimer,this,&ThisClass::ResetSpeed,BuffTime);
	if (Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = BuffBaseSpeed;
		Character->GetCharacterMovement()->MaxWalkSpeedCrouched = BuffCrouchSpeed;
	}
	MulticastSpeedUp(BuffBaseSpeed,BuffCrouchSpeed);
}

void UBuffComponent::JumpHigher(float BuffJumpVelocity, float BuffTime)
{
	if (Character == nullptr) return;
	Character->GetWorldTimerManager().SetTimer(JumpBuffTimer,this,&ThisClass::ResetJump,BuffTime);
	if (Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->JumpZVelocity = BuffJumpVelocity;
	}
	MulticastJumpHigher(BuffJumpVelocity);
}

void UBuffComponent::MulticastJumpHigher_Implementation(float JumpVelocity)
{
	Character->GetCharacterMovement()->JumpZVelocity = JumpVelocity;
}

void UBuffComponent::MulticastSpeedUp_Implementation(float BaseSpeed, float CrouchSpeed)
{
	Character->GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;
	Character->GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
}