// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/TimelineComponent.h"
#include "GameFramework/Character.h"
#include "KeinsTPS/Interfaces/InteractWithCrosshairInterface.h"
#include "KeinsTPS/KeinsTypes/CombatState.h"
#include "KeinsTPS/KeinsTypes/TurningInPlace.h"
#include "KeinsCharacter.generated.h"

class UBuffComponent;
class AKeinsPlayerState;
class UTimelineComponent;
class AKeinsPlayerController;
class UCombatComponent;
class AWeaponBase;
class UWidgetComponent;
struct FInputActionValue;
class UInputAction;
class UInputMappingContext;
class UCameraComponent;
class USpringArmComponent;
class UAnimMontage;
class AController;
class USoundCue;

UCLASS()
class KEINSTPS_API AKeinsCharacter : public ACharacter, public IInteractWithCrosshairInterface
{
	GENERATED_BODY()

public:
	AKeinsCharacter();
	void UpdateHUDHealth();
	void UpdateHUDShield();
	void UpdateHUDAmmo();
	virtual void Tick(float DeltaTime) override;
	void CalculateAO_Pitch();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostInitializeComponents() override; //此时各种附加组件都初始化完毕了
	virtual void Destroyed() override;

	void SetOverlappingWeapon(AWeaponBase* Weapon);
	bool IsWeaponEquipped();
	bool IsAiming();

	void PlayFireMontage(bool bAiming);
	void PlayHitReactMontage();
	void PlayReloadMontage();
	void PlayThrowGrenadeMontage();
	
	//UFUNCTION(NetMulticast,Unreliable)
	//void MulticastHit(); //使用了变量复制而非RPC，前者更好 //原本是由射弹命中后调用，内容为播放hit蒙太奇

	FVector GetHitTarget() const;

	virtual void OnRep_ReplicatedMovement() override; //从actor就继承下来的函数，注意这个Replicate是完成时，还有个无-d的版本

	void Elim(); //服务器专用
	UFUNCTION(NetMulticast,Reliable)
	void MulticastElim(); //死亡函数
	void PlayElimMontage(); //一定要注意slot！包括蒙太奇文件和动画蓝图里面的slot
	void DropOrDestroyWeapon(AWeaponBase* TargetWeapon);
	UPROPERTY(Replicated)
	bool bDisableGameplay = false; //用这个禁止输入？我没有实际实现，在下面的输入函数中写一行如果这个是true就return就行

	UFUNCTION(BlueprintImplementableEvent)
	void ShowSniperScope(bool ShowScope);

	void ShotgunReloadEnd(); //直接跳转到结束装填，原课程让把这段写在Combat组件里面，我不想搞

	void SpawnDefaultWeapon();

protected:
	virtual void BeginPlay() override;
	void RotateInPlace(float DeltaTime);

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Equip(const FInputActionValue& Value);
	void DoCrouch(const FInputActionValue& Value);
	void AimPressed(const FInputActionValue& Value);
	void AimReleased(const FInputActionValue& Value);
	virtual void Jump() override;
	void FirePressed(const FInputActionValue& Value);
	void FireReleased(const FInputActionValue& Value);
	void Reload(const FInputActionValue& Value);
	void GrenadeButtonPressed(const FInputActionValue& Value);
	
	virtual void NotifyControllerChanged() override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void AimOffset(float DeltaTime);
	void SimProxiesTurn(); //因为网络同步下动画蓝图并非帧同步，所以从别的视角来看旋转会出现抖动，需要给它们专门整一个

	UFUNCTION()
	void ReceiveDamage(AActor* DamageActor,float Damage,const UDamageType* DamageType,AController* InstigatorController,AActor* DamageCauser);
	void PollInit(); //初始化各种相关数据

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> DefaultMappingContext;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> LookAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> EquipAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> CrouchAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> AimAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> FireAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> ReloadAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> ThrowGrenadeAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD",meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> OverheadWidget;

	UPROPERTY(ReplicatedUsing = OnRep_OverlappingWeapon)
	TObjectPtr<AWeaponBase> OverlappingWeapon;
	UFUNCTION()
	void OnRep_OverlappingWeapon(AWeaponBase* LastWeapon); //因为只会从服务器复制到客户端，因此这个复制通知只会在客户端被调用 //诶？居然能使用上一帧的变量吗
	/* 逻辑梳理：（客户端）服务器检测到overlap->服务器触发onOverlap->onOverlap触发Set->服务器复制->触发rep->显示Widget
	 * 逻辑梳理：（服务器）服务器检测到overlap->服务器触发onOverlap->onOverlap触发Set->显示Widget
	 * 关键判断：HasAuthority(),IsLocallyControlled()
	 */

	UPROPERTY(VisibleAnywhere,BlueprintReadOnly, Category = "Component",meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCombatComponent> Combat;

	UPROPERTY(VisibleAnywhere,BlueprintReadOnly, Category = "Component",meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBuffComponent> BuffComponent;

	UFUNCTION(Server, Reliable) //reliable使其可以被服务器接受
	void ServerEquipButtonPressed(); //RPC，Remote Procedure Call，使其能够在客户端被调用后，在远处的服务器执行（execute）

	float AO_Yaw;
	float InterpAO_Yaw;
	float AO_Pitch;
	FRotator StartAimRotation;

	ETurningInPlace TurningInPlace;
	void TurnInPlace(float DeltaTime);

	/* Montage Animation */
	UPROPERTY(EditAnywhere,Category="Combat")
	TObjectPtr<UAnimMontage> FireWeaponMontage;
	UPROPERTY(EditAnywhere,Category="Combat")
	TObjectPtr<UAnimMontage> ElimMontage;
	UPROPERTY(EditAnywhere,Category="Combat")
    TObjectPtr<UAnimMontage> HitReactMontage;
	UPROPERTY(EditAnywhere,Category="Combat")
	TObjectPtr<UAnimMontage> ReloadMontage;
	UPROPERTY(EditAnywhere,Category="Combat")
	TObjectPtr<UAnimMontage> ThrowGrenadeMontage;

	void HideCameraIfCharacterClose();
	UPROPERTY(EditAnywhere)
	float CameraThreshold = 200.f;

	bool bRotateRootBone;
	float TurnThreshold = 0.5f;
	FRotator ProxyRotation;
	FRotator ProxyRotationLastFrame;
	float ProxyYaw;
	float TimeSinceLastMovementReplication = 0.f;
	float CalculateSpeed();

	/* Player Health */
	UPROPERTY(EditAnywhere,Category="Player Stats")
	float MaxHealth = 100.f;
	UPROPERTY(ReplicatedUsing = OnRep_Health,VisibleAnywhere,Category="Player Stats");
	float Health = 100.f;
	UFUNCTION()
	void OnRep_Health(float LastHealth);
	UPROPERTY()
	TObjectPtr<AKeinsPlayerController> KeinsPlayerController;

	/* Shield */
	UPROPERTY(EditAnywhere,Category="Player Stats")
	float MaxShield = 100.f;
	UPROPERTY(ReplicatedUsing = OnRep_Shield,VisibleAnywhere,Category="Player Stats");
	float Shield = 50.f;
	UFUNCTION()
	void OnRep_Shield(float LastShield);

	/* Elim */
	bool bElimmed = false;
	FTimerHandle ElimTimer;
	void ElimTimerFinished();
	UPROPERTY(EditDefaultsOnly)
	float ElimDelay = 3.f;

	/* Dissolve */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTimelineComponent> DissolveTimeline;
	FOnTimelineFloat DissolveTrack;
	UPROPERTY(EditAnywhere)
	UCurveFloat* DissolveCurve;
	UFUNCTION()
	void UpdateDissolveMaterial(float DissolveValue);
	void StartDissolve();
	UPROPERTY(VisibleAnywhere,Category="Elim")
	UMaterialInstanceDynamic* DynamicDissolveMaterialInstance; //存储处理时的动态材质实例，visible in bp
	UPROPERTY(EditAnywhere,Category="Elim")
	UMaterialInstance* DissolveMaterialInstance; //需要被处理的材质实例，edit in bp

	/* Elim Bot */
	UPROPERTY(EditAnywhere,Category="Elim")
	TObjectPtr<UParticleSystem> ElimBotEffect;
	UPROPERTY(VisibleAnywhere,Category="Elim")
	TObjectPtr<UParticleSystemComponent> ElimBotComponent;
	UPROPERTY(EditAnywhere,Category="Elim")
	TObjectPtr<USoundCue> ElimBotSound;

	UPROPERTY()
	TObjectPtr<AKeinsPlayerState> KeinsPlayerState;

	/* Default Weapons */
	UPROPERTY(VisibleAnywhere,Category="Default Weapons")
	TObjectPtr<UStaticMeshComponent> AttachedGrenade; //666居然默认给个手雷模型吗

	UPROPERTY(EditAnywhere,Category="Default Weapons")
	TSubclassOf<AWeaponBase> DefaultWeaponClass;

public:
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	FORCEINLINE float GetAO_Yaw() const { return AO_Yaw; }
	FORCEINLINE float GetAO_Pitch() const { return AO_Pitch; }
	AWeaponBase* GetEquippedWeapon();
	ECombatState GetCombatState() const;
	FORCEINLINE ETurningInPlace GetTurningInPlace() const { return TurningInPlace; }
	FORCEINLINE bool ShouldRotateRootBone() const { return bRotateRootBone; }
	FORCEINLINE bool IsElimmed() const { return bElimmed; }
	FORCEINLINE float GetMaxHealth() const { return MaxHealth; }
	FORCEINLINE float GetHealth() const { return Health; }
	FORCEINLINE float GetShield() const { return Shield; }
	FORCEINLINE float GetMaxShield() const { return MaxShield; }
	FORCEINLINE void SetHealth(float NewHealth) { Health = NewHealth; }
	FORCEINLINE void SetShield(float NewShield) { Shield = NewShield; }
	FORCEINLINE UCombatComponent* GetCombat() const { return Combat; }
	FORCEINLINE UBuffComponent* GetBuffComponent() const { return BuffComponent; }
	FORCEINLINE bool GetDisableGameplay() const { return bDisableGameplay; }
	FORCEINLINE UStaticMeshComponent* GetAttachedGrenade() const { return AttachedGrenade; }
};
