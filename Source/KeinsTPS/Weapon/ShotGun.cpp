// Fill out your copyright notice in the Description page of Project Settings.


#include "ShotGun.h"
#include "Engine/SkeletalMeshSocket.h"
#include "KeinsTPS/Character/KeinsCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"

void AShotGun::Fire(const FVector& HitTarget)
{
	AWeaponBase::Fire(HitTarget);
	
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (Owner == nullptr) return;
	AController* InstigatorController = OwnerPawn->GetController();
	
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	if (MuzzleFlashSocket)
	{
		FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		FVector Start = SocketTransform.GetLocation();

		TMap<AKeinsCharacter*,uint32> HitMaps;
		for (uint32 i = 0; i < NumberOfPellets; i++)
		{
			FHitResult FireHit;
			WeaponTraceHit(Start, HitTarget, FireHit); //重构过，处理一个特效和射线扫描

			AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(FireHit.GetActor());
			if (KeinsCharacter && InstigatorController && HasAuthority()) //只有伤害需要由服务器处理，其他特效的函数都不用检查服务器
			{
				if (HitMaps.Contains(KeinsCharacter))
				{
					HitMaps[KeinsCharacter]++;
				}
				else
				{
					HitMaps.Emplace(KeinsCharacter,1);
				}
			}
			if (ImpactParticles)
			{
				UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),ImpactParticles,FireHit.ImpactPoint,FireHit.ImpactNormal.Rotation()); //注意是ImpactNormal还是Point！
			}
			if (ImpactSound)
			{
				//有一个音调随机
				UGameplayStatics::PlaySoundAtLocation(this,ImpactSound,FireHit.ImpactPoint,.5f,FMath::FRandRange(-5.f,5.f));
			}
		}
		for (auto HitPair : HitMaps) //考虑到每个射中的目标
		{
			if (HitPair.Key && InstigatorController && HasAuthority()) //只有伤害需要由服务器处理，其他特效的函数都不用检查服务器
			{
				UGameplayStatics::ApplyDamage(HitPair.Key,Damage * HitPair.Value, InstigatorController,this,UDamageType::StaticClass());
			}
		}
	}
}
