
#include "WeaponBase.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "KeinsTPS/Character/KeinsCharacter.h"
#include "Animation/AnimationAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Net/UnrealNetwork.h"
#include "Casing.h"
#include "KeinsTPS/Components/CombatComponent.h"
#include "KeinsTPS/PlayerController/KeinsPlayerController.h"

AWeaponBase::AWeaponBase()
{
	PrimaryActorTick.bCanEverTick = false; //change to false?
	bReplicates = true; //使其能够复制，让客户端失去HasAuthority的机会，服务端才有权威
	SetReplicateMovement(true); //防止多端武器掉落在不同位置

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>("WeaponMesh");
	WeaponMesh->SetupAttachment(RootComponent);
	SetRootComponent(WeaponMesh);
	WeaponMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Block);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_PURPLE);
	WeaponMesh->MarkRenderStateDirty(); //让描边颜色变化时能够及时切换
	EnableCustomDepth(true);

	AreaSphere = CreateDefaultSubobject<USphereComponent>("AreaSphere");
	AreaSphere->SetupAttachment(RootComponent);
	AreaSphere->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore); //如此一来……
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision); //……就可以让客户端失效，下面再手动让服务器那边生效并处理

	PickupWidget = CreateDefaultSubobject<UWidgetComponent>("PickupWidget");
	PickupWidget->SetupAttachment(RootComponent);
}

bool AWeaponBase::IsEmpty()
{
	return Ammo <= 0;
}

bool AWeaponBase::IsFull()
{
	return Ammo >= MagCapacity;
}

void AWeaponBase::Fire(const FVector& HitTarget)
{
	if (FireAnimation)
	{
		WeaponMesh->PlayAnimation(FireAnimation,false);
	}
	if (CasingClass)
	{
		const USkeletalMeshSocket* AmmoEjectSocket = WeaponMesh->GetSocketByName(FName("AmmoEject")); //此处的插槽已经在编辑器里边被改成X轴朝向武器外了
		if (AmmoEjectSocket)
		{
			FTransform SocketTransform= AmmoEjectSocket->GetSocketTransform(WeaponMesh);
			UWorld* World = GetWorld();
			if (World)
			{
				World->SpawnActor<ACasing>(CasingClass, SocketTransform.GetLocation(), SocketTransform.GetRotation().Rotator()); //注意Rotator转换
			}
		}
	}
	SpendRound();
}

void AWeaponBase::EnableCustomDepth(bool bEnabled)
{
	if (WeaponMesh)
	{
		WeaponMesh->SetRenderCustomDepth(bEnabled);
	}
}

void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		AreaSphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
		AreaSphere->OnComponentBeginOverlap.AddDynamic(this, &AWeaponBase::OnSphereOverlap);
		AreaSphere->OnComponentEndOverlap.AddDynamic(this, &AWeaponBase::OnSphereEndOverlap); //这两个碰撞函数居然只在服务器绑定了，那也就是只有在服务器才会调用？
	}
	if (PickupWidget)
	{
		PickupWidget->SetVisibility(false);
	}
}

void AWeaponBase::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(OtherActor);
	if (KeinsCharacter)
	{
		KeinsCharacter->SetOverlappingWeapon(this);
		UE_LOG(LogTemp,Warning,TEXT("KeinsCharacter: %s"),*KeinsCharacter->GetName());
	}
}

void AWeaponBase::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AKeinsCharacter* KeinsCharacter = Cast<AKeinsCharacter>(OtherActor);
	if (KeinsCharacter)
	{
		KeinsCharacter->SetOverlappingWeapon(nullptr);
	}
}

void AWeaponBase::OnWeaponStateSet()
{
	switch (WeaponState)
	{
	case EWeaponState::Ews_Equipped:
		HandleOnEquipped();
		break;
	case EWeaponState::Ews_Dropped:
		HandleOnDropped();
		break;
	case EWeaponState::Ews_EquippedSecondary:
		HandleOnEquippedSecondary();
		break;
	}
}

void AWeaponBase::HandleOnEquipped()
{
	ShowPickupWidget(false);
	WeaponMesh->SetSimulatePhysics(false);
	WeaponMesh->SetEnableGravity(false);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (WeaponType == EWeaponType::EWT_SubmachineGun)
	{
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); //让冲锋枪的带子能够自由转动。记得进行物理资产的绑定！
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
	EnableCustomDepth(false);
}

void AWeaponBase::HandleOnDropped()
{
	if (HasAuthority()) //只在服务器开启检测
	{
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	WeaponMesh->SetSimulatePhysics(true);
	WeaponMesh->SetEnableGravity(true);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	WeaponMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Block);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_PURPLE);
	WeaponMesh->MarkRenderStateDirty(); //让描边颜色变化时能够及时切换
	EnableCustomDepth(true);
}

void AWeaponBase::HandleOnEquippedSecondary()
{
	ShowPickupWidget(false);
	WeaponMesh->SetSimulatePhysics(false);
	WeaponMesh->SetEnableGravity(false);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (WeaponType == EWeaponType::EWT_SubmachineGun)
	{
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); //让冲锋枪的带子能够自由转动。记得进行物理资产的绑定！
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
	if (WeaponMesh)
	{
		WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_TAN);
		WeaponMesh->MarkRenderStateDirty(); //让描边颜色变化时能够及时切换
		EnableCustomDepth(true);
	}
}

void AWeaponBase::SetWeaponState(EWeaponState InWeaponState) //只在服务器被调用
{
	WeaponState = InWeaponState; //这里也触发了OnRep吧？
	OnWeaponStateSet();
}

void AWeaponBase::OnRep_WeaponState() //客户端函数，和上面的区别就是不涉及碰撞框
{
	OnWeaponStateSet();
}

void AWeaponBase::UpdateHUDAmmo()
{
	KeinsOwnerCharacter = KeinsOwnerCharacter == nullptr ? Cast<AKeinsCharacter>(GetOwner()) : KeinsOwnerCharacter;
	if (KeinsOwnerCharacter)
	{
		KeinsOwnerController = KeinsOwnerController == nullptr ? Cast<AKeinsPlayerController>(KeinsOwnerCharacter->Controller) : KeinsOwnerController;
		if (KeinsOwnerController)
		{
			KeinsOwnerController->SetHUDWeaponAmmo(Ammo);
		}
	}
}

void AWeaponBase::SpendRound()
{
	Ammo = FMath::Clamp(Ammo - 1,0,MagCapacity); //调用底下的rep函数了
	UpdateHUDAmmo();
}

void AWeaponBase::OnRep_Ammo()
{
	KeinsOwnerCharacter = KeinsOwnerCharacter == nullptr ? Cast<AKeinsCharacter>(GetOwner()) : KeinsOwnerCharacter;
	if (KeinsOwnerCharacter && KeinsOwnerCharacter->GetCombat() && IsFull())
	{
		KeinsOwnerCharacter->ShotgunReloadEnd();
	}
	UpdateHUDAmmo();
}

void AWeaponBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AWeaponBase::OnRep_Owner()
{
	Super::OnRep_Owner();
	if (Owner == nullptr)
	{
		KeinsOwnerCharacter = nullptr;
		KeinsOwnerController = nullptr;
	}
	else
	{
		KeinsOwnerCharacter = KeinsOwnerCharacter == nullptr ? Cast<AKeinsCharacter>(Owner) : KeinsOwnerCharacter;
		if (KeinsOwnerCharacter) //何意味？
		{
			UpdateHUDAmmo(); //客户端更新，服务器更新在CombatComponent那
		}
	}
}

void AWeaponBase::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWeaponBase, WeaponState);
	DOREPLIFETIME(AWeaponBase, Ammo);
}

void AWeaponBase::ShowPickupWidget(bool bShowWidget)
{
	if (PickupWidget)
	{
		PickupWidget->SetVisibility(bShowWidget);
	}
}

void AWeaponBase::Dropped()
{
	if (WeaponType == EWeaponType::EWT_SniperRifle && KeinsOwnerCharacter->IsAiming()) KeinsOwnerCharacter->ShowSniperScope(false);
	SetWeaponState(EWeaponState::Ews_Dropped);
	FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld,true);
	WeaponMesh->DetachFromComponent(DetachRules);
	SetOwner(nullptr);
	KeinsOwnerCharacter = nullptr;
	KeinsOwnerController = nullptr;
}

void AWeaponBase::AddAmmo(int32 AmmoToAdd)
{
	Ammo = FMath::Clamp(Ammo - AmmoToAdd, 0 ,MagCapacity);
	UpdateHUDAmmo();
}
