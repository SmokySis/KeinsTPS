// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KeinsTPS/HUD/KeinsHUD.h"
#include "KeinsTPS/KeinsTypes/CombatState.h"
#include "KeinsTPS/Weapon/WeaponTypes.h"
#include "CombatComponent.generated.h"

class AProjectile;
class AKeinsHUD;
class AKeinsPlayerController;
class AWeaponBase;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class KEINSTPS_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UCombatComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	friend class AKeinsCharacter; //让角色可以自由获取

	void EquipWeapon(AWeaponBase* WeaponToEquip);
	void SwapWeapon();
	UFUNCTION(BlueprintCallable)
	void FinishReloading();
	void UpdateAmmoValues();
	void UpdateShotgunAmmoValues();
	UFUNCTION(BlueprintCallable)
	void ShotgunReload();
	void FireButtonPressed(bool bPressed);
	void AimButtonPressed(bool bPressed);

	UFUNCTION(BlueprintCallable)
	void ThrowGrenadeFinished();

	UFUNCTION(BlueprintCallable)
	void LaunchGrenade();

	UFUNCTION(Server,Reliable)
	void ServerLaunchGrenade(const FVector_NetQuantize& Target);

	void PickupAmmo(EWeaponType WeaponType, int32 AmmoAmount);

protected:
	virtual void BeginPlay() override;
	
	void SetAiming(bool bIsAiming);
	UFUNCTION(Server, Reliable)
	void ServerSetAiming(bool bIsAiming);

	UFUNCTION()
	void OnRep_EquippedWeapon();
	UFUNCTION()
	void OnRep_SecondaryWeapon();
	void Fire();
	void Reload();
	void HandleReload();
	int32 AmountToReload();
	
	UFUNCTION(Server, Reliable)
	void ServerFire(const FVector_NetQuantize& TraceHitTarget);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastFire(const FVector_NetQuantize& TraceHitTarget);
	
	void TraceUnderCrosshairs(FHitResult& TraceHitResult);
	void EquipPrimaryWeapon(AWeaponBase* WeaponToEquip);
	void EquipSecondaryWeapon(AWeaponBase* WeaponToEquip);
	void ReloadEmptyWeapon();
	void PlayEquipWeaponSound(AWeaponBase* WeaponToEquip);
	void UpdateCarriedAmmo();
	void AttachActorToMeshSocket(AActor* ActorToAttach,FName SocketName);
	void DropEquippedWeapon();
	void SetHUDCrosshair(float DeltaTime);
	UFUNCTION(Server, Reliable)
	void ServerReload();

	void ThrowGrenade();

	UFUNCTION(Server, Reliable)
	void ServerThrowGrenade();

	UPROPERTY(EditAnywhere)
	TSubclassOf<AProjectile> GrenadeClass;

private:
	UPROPERTY()
	AKeinsCharacter* Character;
	UPROPERTY()
	AKeinsPlayerController* Controller;
	UPROPERTY()
	AKeinsHUD* HUD;
	
	UPROPERTY(ReplicatedUsing=OnRep_EquippedWeapon) //注意这个标记也伴随着上面的GetLifetimeReplicatedProps
	TObjectPtr<AWeaponBase> EquippedWeapon;

	UPROPERTY(ReplicatedUsing=OnRep_SecondaryWeapon)
	TObjectPtr<AWeaponBase> SecondaryWeapon;

	UPROPERTY(Replicated) //注意这个标记也伴随着上面的GetLifetimeReplicatedProps
	bool bAiming;

	UPROPERTY(EditAnywhere)
	float BaseWalkSpeed;
	UPROPERTY(EditAnywhere)
	float AimWalkSpeed;

	bool bFireButtonPressed;
	bool bAimButtonPressed;
	
	/* Crosshair */
	float CrosshairVelocityFactor;
	float CrosshairInAirFactor;
	float CrosshairAimFactor;
	float CrosshairShootingFactor;
	FVector HitTarget;
	FHUDPackage HUDPackage;

	/* Zoom FOV while aiming */
	float DefaultFOV;
	UPROPERTY(EditAnywhere,Category="Combat")
	float ZoomedFOV = 30.f;
	float CurrentFOV;
	UPROPERTY(EditAnywhere,Category="Combat")
	float ZoomInterpSpeed = 20.f;
	UPROPERTY(EditAnywhere,Category="Combat")
	float ZoomDeltaTime = 0.01f;
	void InterpFOV(float DeltaTime);

	/* Automatic Fire */
	FTimerHandle FireTimer;
	void StartFireTimer();
	void FireTimerFinished();
	bool bCanFire = true;

	/* Ammo */
	bool CanFire();
	
	//仅指当前携带武器类型的弹药
	UPROPERTY(ReplicatedUsing=OnRep_CarriedAmmo)
	int32 CarriedAmmo;
	
	UFUNCTION()
	void OnRep_CarriedAmmo();
	
	TMap<EWeaponType,int32> CarriedAmmoMap; //因为使用了哈希，所以没办法复制
	UPROPERTY(EditAnywhere)
	int32 StartingARAmmo = 30;
	UPROPERTY(EditAnywhere)
	int32 StartingRocketAmmo = 5;
	UPROPERTY(EditAnywhere)
	int32 StartingPistolAmmo = 50;
	UPROPERTY(EditAnywhere)
	int32 StartingSubmachineAmmo = 45;
	UPROPERTY(EditAnywhere)
	int32 StartingShotgunAmmo = 20;
	UPROPERTY(EditAnywhere)
	int32 StartingSniperAmmo = 10;
	UPROPERTY(EditAnywhere)
	int32 StartingGrenadeAmmo = 5;
	void InitializeCarriedAmmo();

	UPROPERTY(ReplicatedUsing=OnRep_CombatState)
	ECombatState CombatState = ECombatState::ECS_Unoccupied;
	UFUNCTION()
	void OnRep_CombatState();

	/* Grenade */
	void ShowAttachedGrenadeMesh(bool bShow);

	UPROPERTY(ReplicatedUsing=OnRep_Grenades)
	int32 Grenades = 2;

	UFUNCTION()
	void OnRep_Grenades();
	
	UPROPERTY(EditAnywhere)
	int32 MaxGrenades = 4;

	void UpdateHUDGrenades();

public:
	FORCEINLINE int32 GetGrenades() const { return Grenades; }
	bool ShouldSwapWeapon();
};
