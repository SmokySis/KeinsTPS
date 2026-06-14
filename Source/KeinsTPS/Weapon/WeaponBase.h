// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SCurveEditor.h"
#include "WeaponTypes.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

class AKeinsPlayerController;
class AKeinsCharacter;
class ACasing;
class UWidgetComponent;
class USphereComponent;
class USkeletalMeshComponent;
class UAnimationAsset;
class UTexture2D;
class USoundCue;

UENUM(BlueprintType)
enum class EWeaponState : uint8
{
	Ews_Initial UMETA(DisplayName = "Initial State"),
	Ews_Equipped UMETA(DisplayName = "Equipped"),
	Ews_Dropped UMETA(DisplayName = "Dropped"),
	Ews_EquippedSecondary UMETA(DisplayName = "EquippedSecondary"),
	
	Ews_MAX UMETA(DisplayName = "DefaultMAX") //存储枚举类型数量
};

UCLASS()
class KEINSTPS_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeaponBase();
	virtual void Tick(float DeltaTime) override;
	virtual void OnRep_Owner() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	void ShowPickupWidget(bool bShowWidget);

	void SetWeaponState(EWeaponState InWeaponState);
	FORCEINLINE USphereComponent* GetAreaSphere() const { return AreaSphere; }
	FORCEINLINE USkeletalMeshComponent* GetWeaponMesh() const { return WeaponMesh; }
	FORCEINLINE float GetZoomInterpSpeed() const { return ZoomInterpSpeed; }
	FORCEINLINE float GetZoomedFOV() const { return ZoomedFOV; }
	FORCEINLINE float GetFireDelay() const { return FireDelay; }
	FORCEINLINE bool GetAutomatic() const { return bAutomatic; }
	FORCEINLINE int32 GetAmmo() const { return Ammo; }
	FORCEINLINE int32 GetMagCapacity() const { return MagCapacity; }
	FORCEINLINE EWeaponType GetWeaponType() const { return WeaponType; }
	bool IsEmpty();
	bool IsFull();

	virtual void Fire(const FVector& HitTarget);
	void Dropped();
	void AddAmmo(int32 AmmoToAdd);

	/* Textures for the weapon crosshairs */ //为啥要搞这么细致啊？
	UPROPERTY(EditAnywhere,Category="Crosshairs")
	TObjectPtr<UTexture2D> CrosshairCenter;

	UPROPERTY(EditAnywhere,Category="Crosshairs")
	TObjectPtr<UTexture2D> CrosshairLeft;

	UPROPERTY(EditAnywhere,Category="Crosshairs")
	TObjectPtr<UTexture2D> CrosshairRight;

	UPROPERTY(EditAnywhere,Category="Crosshairs")
	TObjectPtr<UTexture2D> CrosshairTop;

	UPROPERTY(EditAnywhere,Category="Crosshairs")
	TObjectPtr<UTexture2D> CrosshairBottom;

	void UpdateHUDAmmo();

	UPROPERTY(EditAnywhere)
	TObjectPtr<USoundCue> EquipSound;

	/* Custom Depth */
	void EnableCustomDepth(bool bEnabled);

	bool bDestroyedWeapon = false;

protected:
	virtual void BeginPlay() override;
	virtual void OnWeaponStateSet();
	virtual void HandleOnEquipped();
	virtual void HandleOnDropped();
	virtual void HandleOnEquippedSecondary();

	UFUNCTION()
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	UPROPERTY(VisibleAnywhere, Category="Weapon Properties")
	TObjectPtr<USkeletalMeshComponent> WeaponMesh;

	UPROPERTY(VisibleAnywhere, Category="Weapon Properties")
	TObjectPtr<USphereComponent> AreaSphere; //用于检测碰撞之后被玩家拾取

	UPROPERTY(VisibleAnywhere, ReplicatedUsing=OnRep_WeaponState, Category="Weapon Properties") //成员变量能使用复制，前提是ThisClass的bReplicates = true //而且记得去repProps函数里面设置一下
	EWeaponState WeaponState;
	UFUNCTION()
	void OnRep_WeaponState();

	UPROPERTY(VisibleAnywhere, Category="Weapon Properties")
	TObjectPtr<UWidgetComponent> PickupWidget;

	UPROPERTY(EditAnywhere,Category="Weapon Properties")
	TObjectPtr<UAnimationAsset> FireAnimation;

	UPROPERTY(EditAnywhere)
	TSubclassOf<ACasing> CasingClass;

	/* Ammo */
	UPROPERTY(EditAnywhere,ReplicatedUsing=OnRep_Ammo)
	int32 Ammo = 30; //由服务器掌控
	UFUNCTION()
	void OnRep_Ammo();
	void SpendRound(); //开枪时的函数
	UPROPERTY(EditAnywhere)
	int32 MagCapacity = 30;
	UPROPERTY()
	AKeinsCharacter* KeinsOwnerCharacter;
	UPROPERTY()
	AKeinsPlayerController* KeinsOwnerController;
	UPROPERTY(EditAnywhere)
	EWeaponType WeaponType;

	/* Zoom FOV while Aiming */
	UPROPERTY(EditAnywhere)
	float ZoomedFOV = 45.f;
	UPROPERTY(EditAnywhere)
	float ZoomInterpSpeed = 30.f;

	/* Automatic Fire */
	UPROPERTY(EditAnywhere,Category="Combat")
	float FireDelay = .15f;
	UPROPERTY(EditAnywhere,Category="Combat")
	bool bAutomatic = true;
};
