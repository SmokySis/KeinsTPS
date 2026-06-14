// Fill out your copyright notice in the Description page of Project Settings.


#include "KeinsCharacter.h"
#include "Engine/LocalPlayer.h"
#include "KeinsCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "ToolWidgetsSlateTypes.h"
#include "Components/Overlay.h"
#include "Components/WidgetComponent.h"
#include "KeinsTPS/Components/CombatComponent.h"
#include "KeinsTPS/Weapon/WeaponBase.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Animation/AnimInstance.h"
#include "KeinsTPS/KeinsTPS.h"
#include "KeinsTPS/Components/BuffComponent.h"
#include "KeinsTPS/GameMode/KeinsGameMode.h"
#include "KeinsTPS/PlayerController/KeinsPlayerController.h"
#include "KeinsTPS/PlayerState/KeinsPlayerState.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"
#include "KeinsTPS/Weapon/WeaponTypes.h"

AKeinsCharacter::AKeinsCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	//bReplicates = true;
	//GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>("CameraBoom");
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 350.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 75.f, 75.f); //越肩视角，也方便进行屏幕中心的视线检测，防止被角色挡住
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>("FollowCamera");
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	//光圈和聚焦在编辑器里边改了，这里改不了？

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	
	GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...	
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f); // ...at this rotation rate
	GetCharacterMovement()->JumpZVelocity = 200.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->RotationRate = FRotator(0.f,0.f,850.f);

	OverheadWidget = CreateDefaultSubobject<UWidgetComponent>("OverheadWidget");
	OverheadWidget->SetupAttachment(RootComponent);

	Combat = CreateDefaultSubobject<UCombatComponent>("Combat");
	Combat->SetIsReplicated(true); //无需再在下面进行注册 //然而组件的成员变量并不会默认复制，还是要手动标记

	BuffComponent = CreateDefaultSubobject<UBuffComponent>("BuffComponent");
	BuffComponent->SetIsReplicated(true);

	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	GetMesh()->SetCollisionObjectType(ECC_SkeletalMesh);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);

	TurningInPlace = ETurningInPlace::ETIP_NotTurning;

	SetNetUpdateFrequency(60.0f);
	SetMinNetUpdateFrequency(30.f);

	DissolveTimeline = CreateDefaultSubobject<UTimelineComponent>("DissolveTimeline");

	AttachedGrenade = CreateDefaultSubobject<UStaticMeshComponent>("AttachedGrenade");
	AttachedGrenade->SetupAttachment(GetMesh(),FName("GrenadeSocket"));
	AttachedGrenade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AKeinsCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnDefaultWeapon();
	UpdateHUDAmmo();
	UpdateHUDHealth();
	UpdateHUDShield();
	if (HasAuthority()) //只有服务器能处理伤害事件
	{
		OnTakeAnyDamage.AddDynamic(this,&AKeinsCharacter::ReceiveDamage);
	}
	if (AttachedGrenade)
	{
		AttachedGrenade->SetVisibility(false);
	}
}

void AKeinsCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RotateInPlace(DeltaTime);
	HideCameraIfCharacterClose();
	PollInit();
}

void AKeinsCharacter::RotateInPlace(float DeltaTime)
{
	if (bDisableGameplay)
	{
		bUseControllerRotationYaw = false;
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
		return;
	}
	if (GetLocalRole() > ROLE_SimulatedProxy && IsLocallyControlled()) //利用枚举的数字本质 //非本地玩家就节省动画
	{
		AimOffset(DeltaTime);
	}
	else
	{
		TimeSinceLastMovementReplication += DeltaTime;
		if (TimeSinceLastMovementReplication > 0.25f)
		{
			OnRep_ReplicatedMovement();
		}
		CalculateAO_Pitch();
	}
}

void AKeinsCharacter::Destroyed()
{
	Super::Destroyed();
	if (ElimBotComponent)
	{
		ElimBotComponent->DestroyComponent();
	}
	AKeinsGameMode* KeinsGameMode = Cast<AKeinsGameMode>(UGameplayStatics::GetGameMode(this));
	bool bMatchNotInProgress = KeinsGameMode && KeinsGameMode->GetMatchState() != MatchState::InProgress;
	if (Combat && Combat->EquippedWeapon && bMatchNotInProgress)
	{
		Combat->EquippedWeapon->Destroy();
	}
}

void AKeinsCharacter::PollInit()
{
	if (KeinsPlayerState == nullptr)
	{
		KeinsPlayerState = GetPlayerState<AKeinsPlayerState>();
		if (KeinsPlayerState)
		{
			KeinsPlayerState->AddToScore(0.f);
			KeinsPlayerState->AddToDefeats(0);
		}
	}
}

void AKeinsCharacter::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const //注册要网络复制的东西
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AKeinsCharacter, OverlappingWeapon, COND_OwnerOnly); //只有owner才能看见从服务器复制过来的武器
	DOREPLIFETIME(AKeinsCharacter,Health);
	DOREPLIFETIME(AKeinsCharacter,Shield);
	DOREPLIFETIME(AKeinsCharacter,bDisableGameplay);
}

void AKeinsCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (Combat)
	{
		Combat->Character = this;
	}
	if (BuffComponent)
	{
		BuffComponent->Character = this;
		BuffComponent->InitializeMovementParams(
			GetCharacterMovement()->MaxWalkSpeed,
			GetCharacterMovement()->MaxWalkSpeedCrouched,
			GetCharacterMovement()->JumpZVelocity);
	}
}

void AKeinsCharacter::OnRep_Health(float LastHealth)
{
	UpdateHUDHealth();
	if (Health < LastHealth)
	{
		PlayHitReactMontage();
	}
}

void AKeinsCharacter::OnRep_Shield(float LastShield)
{
	UpdateHUDShield();
	if (Shield < LastShield)
	{
		PlayHitReactMontage();
	}
}

void AKeinsCharacter::UpdateHUDHealth()
{
	KeinsPlayerController = KeinsPlayerController == nullptr ? TObjectPtr<AKeinsPlayerController>(Cast<AKeinsPlayerController>(Controller)) : KeinsPlayerController;
	if(KeinsPlayerController)
	{
		KeinsPlayerController->SetHUDHealth(Health,MaxHealth);
	}
}

void AKeinsCharacter::UpdateHUDShield()
{
	KeinsPlayerController = KeinsPlayerController == nullptr ? TObjectPtr<AKeinsPlayerController>(Cast<AKeinsPlayerController>(Controller)) : KeinsPlayerController;
	if(KeinsPlayerController)
	{
		KeinsPlayerController->SetHUDShield(Shield,MaxShield);
	}
}

void AKeinsCharacter::UpdateHUDAmmo()
{
	KeinsPlayerController = KeinsPlayerController == nullptr ? TObjectPtr<AKeinsPlayerController>(Cast<AKeinsPlayerController>(Controller)) : KeinsPlayerController;
	if(KeinsPlayerController && Combat && Combat->EquippedWeapon)
	{
		KeinsPlayerController->SetHUDCarriedAmmo(Combat->CarriedAmmo);
		KeinsPlayerController->SetHUDWeaponAmmo(Combat->EquippedWeapon->GetAmmo());
	}
}

void AKeinsCharacter::ReceiveDamage(AActor* DamageActor, float Damage, const UDamageType* DamageType,
                                    AController* InstigatorController, AActor* DamageCauser)
{
	if (bElimmed) return;
	
	if (Damage > Shield)
	{
		Shield = 0;
		Health = FMath::Clamp(Health - (Damage - Shield),0.f,MaxHealth);
		UpdateHUDHealth();
		UpdateHUDShield();
	}
	else
	{
		Shield = FMath::Clamp(Shield - Damage,0.f,MaxShield);
		UpdateHUDShield();
	}
	PlayHitReactMontage();
	if (Health == 0.f)
	{
		AKeinsGameMode* KeinsGameMode = GetWorld()->GetAuthGameMode<AKeinsGameMode>();
		if(KeinsGameMode)
		{
			KeinsPlayerController = KeinsPlayerController == nullptr ? TObjectPtr<AKeinsPlayerController>(Cast<AKeinsPlayerController>(Controller)) : KeinsPlayerController;
			AKeinsPlayerController* AttackerController = Cast<AKeinsPlayerController>(InstigatorController);
			KeinsGameMode->PlayerEliminated(this,KeinsPlayerController,AttackerController);
		}
	}
}

void AKeinsCharacter::SetOverlappingWeapon(AWeaponBase* Weapon)
{
	if (OverlappingWeapon) //啊？这个技巧是啥啊，Flip Flop？
	{
		OverlappingWeapon->ShowPickupWidget(false);
	}
	
	OverlappingWeapon = Weapon; //注意赋值逻辑在上面那个之后
	
	if (IsLocallyControlled())
	{
		if (OverlappingWeapon)
		{
			OverlappingWeapon->ShowPickupWidget(true);
		}
	}
}

bool AKeinsCharacter::IsWeaponEquipped()
{
	return (Combat && Combat->EquippedWeapon);
}

bool AKeinsCharacter::IsAiming()
{
	return (Combat && Combat->bAiming);
}

void AKeinsCharacter::PlayFireMontage(bool bAiming)
{
	if (Combat == nullptr || Combat->EquippedWeapon == nullptr) return;
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && FireWeaponMontage)
	{
		AnimInstance->Montage_Play(FireWeaponMontage);
		FName SectionName;
		SectionName = bAiming ? FName("RifleAim") : FName("RifleHip");
		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

void AKeinsCharacter::PlayHitReactMontage()
{
	if (Combat == nullptr || Combat->EquippedWeapon == nullptr) return;
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && HitReactMontage)
	{
		AnimInstance->Montage_Play(HitReactMontage);
		FName SectionName("FromFront");
		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

void AKeinsCharacter::PlayReloadMontage()
{
	if (Combat == nullptr || Combat->EquippedWeapon == nullptr) return;
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && ReloadMontage)
	{
		AnimInstance->Montage_Play(ReloadMontage);
		FName SectionName;
		switch (Combat->EquippedWeapon->GetWeaponType())
		{
		case EWeaponType::EWT_AssaultRifle:
			SectionName = FName("Rifle");
			break;
		case EWeaponType::EWT_RocketLauncher:
			SectionName = FName("RocketLauncher");
			break;
		case EWeaponType::EWT_Pistol:
			SectionName = FName("Pistol");
			break;
		case EWeaponType::EWT_SubmachineGun:
			SectionName = FName("Pistol");
			break;
		case EWeaponType::EWT_Shotgun:
			SectionName = FName("Shotgun");
			break;
		case EWeaponType::EWT_SniperRifle:
			SectionName = FName("SniperRifle");
			break;
		case EWeaponType::EWT_GrenadeLauncher:
			SectionName = FName("GrenadeLauncher");
			break;
		}
		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

void AKeinsCharacter::PlayThrowGrenadeMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && ThrowGrenadeMontage)
	{
		AnimInstance->Montage_Play(ThrowGrenadeMontage);
	}
}

void AKeinsCharacter::ShotgunReloadEnd()
{
	//if (Combat == nullptr || Combat->EquippedWeapon == nullptr) return; 反正Combat那边检测过了，这个函数只会被Combat调用
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && ReloadMontage)
	{
		AnimInstance->Montage_JumpToSection(FName("ShotgunEnd"));
	}
}

void AKeinsCharacter::SpawnDefaultWeapon()
{
	AKeinsGameMode* KeinsGameMode = Cast<AKeinsGameMode>(UGameplayStatics::GetGameMode(this));
	UWorld* World = GetWorld();
	if (KeinsGameMode && World && !bElimmed && DefaultWeaponClass)
	{
		AWeaponBase* StartingWeapon = World->SpawnActor<AWeaponBase>(DefaultWeaponClass);
		StartingWeapon->bDestroyedWeapon = true;
		if (Combat) Combat->EquipWeapon(StartingWeapon);
	}
}

FVector AKeinsCharacter::GetHitTarget() const
{
	if (Combat == nullptr) return FVector();
	return Combat->HitTarget;
}

void AKeinsCharacter::OnRep_ReplicatedMovement()
{
	Super::OnRep_ReplicatedMovement();
	SimProxiesTurn(); //不在tick里边调用了，按需求调用
	TimeSinceLastMovementReplication = 0.f;
}

void AKeinsCharacter::PlayElimMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && ElimMontage)
	{
		AnimInstance->Montage_Play(ElimMontage);
	}
}

void AKeinsCharacter::DropOrDestroyWeapon(AWeaponBase* TargetWeapon)
{
	if (TargetWeapon == nullptr) return;
	if (TargetWeapon->bDestroyedWeapon)
	{
		TargetWeapon->Destroy();
	}
	else
	{
		TargetWeapon->Dropped();
	}
}

void AKeinsCharacter::Elim()
{
	if (Combat)
	{
		if (Combat->EquippedWeapon) DropOrDestroyWeapon(Combat->EquippedWeapon);
		if (Combat->SecondaryWeapon) DropOrDestroyWeapon(Combat->SecondaryWeapon);
	}
	MulticastElim();
	GetWorldTimerManager().SetTimer(ElimTimer,this,&ThisClass::ElimTimerFinished,ElimDelay);
}

void AKeinsCharacter::ElimTimerFinished()
{
	AKeinsGameMode* KeinsGameMode = GetWorld()->GetAuthGameMode<AKeinsGameMode>();
	if (KeinsGameMode)
	{
		KeinsGameMode->RequestRespawn(this,Controller);
	}
}

void AKeinsCharacter::UpdateDissolveMaterial(float DissolveValue)
{
	if (DynamicDissolveMaterialInstance)
	{
		DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Dissolve"),DissolveValue);
	}
}

void AKeinsCharacter::StartDissolve()
{
	DissolveTrack.BindDynamic(this,&AKeinsCharacter::UpdateDissolveMaterial);
	if (DissolveCurve && DissolveTimeline)
	{
		DissolveTimeline->AddInterpFloat(DissolveCurve,DissolveTrack); //就是添加一条轨道并设置轨道内曲线
		DissolveTimeline->Play();
	}
}

void AKeinsCharacter::MulticastElim_Implementation()
{
	if (KeinsPlayerController)
	{
		KeinsPlayerController->SetHUDWeaponAmmo(0);
	}
	bElimmed = true;
	PlayElimMontage();
	// Start Dissolve effect
	if (DissolveMaterialInstance)
	{
		DynamicDissolveMaterialInstance = UMaterialInstanceDynamic::Create(DissolveMaterialInstance,this);
		GetMesh()->SetMaterial(0,DynamicDissolveMaterialInstance);
		DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Dissolve"),0.55f);
		DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Glow"),200.f);
	}
	StartDissolve();
	// Disable Movement
	bDisableGameplay = true;
	if (Combat)
	{
		Combat->FireButtonPressed(false);
	}
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->StopMovementImmediately();
	if (KeinsPlayerController)
	{
		DisableInput(KeinsPlayerController);
	}
	// Disable Collision
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	//Elim Bot Spawned
	if (ElimBotEffect)
	{
		FVector ElimBotSpawnPoint(GetActorLocation().X,GetActorLocation().Y,GetActorLocation().Z + 200.f);
		ElimBotComponent = UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),ElimBotEffect,ElimBotSpawnPoint,GetActorRotation());
	}
	if (ElimBotSound)
	{
		UGameplayStatics::SpawnSoundAtLocation(this,ElimBotSound,GetActorLocation());
	}
	//Hide Aim Scope
	if (IsLocallyControlled() && Combat && Combat->bAiming &&Combat->EquippedWeapon && Combat->EquippedWeapon->GetWeaponType() == EWeaponType::EWT_SniperRifle)
	{
		ShowSniperScope(false);
	}
}

void AKeinsCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	
		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AKeinsCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AKeinsCharacter::Equip(const FInputActionValue& Value) //装备这种事服务器需要管管
{
	if (bDisableGameplay) return;
	if (Combat)
	{
		ServerEquipButtonPressed();
	}
}

void AKeinsCharacter::ServerEquipButtonPressed_Implementation() //RPC函数特有的implementation后缀
{
	if (Combat)
	{
		if (OverlappingWeapon)
		{
			Combat->EquipWeapon(OverlappingWeapon);
		}
		else if (Combat->ShouldSwapWeapon())
		{
			Combat->SwapWeapon();
		}
	}
}

void AKeinsCharacter::DoCrouch(const FInputActionValue& Value) //注意运动组件的canCrouch要打开
{
	if (!GetMovementComponent()->IsFalling())
	{
		if (bIsCrouched)
		{
			UnCrouch(); //感谢虚幻开源
		}
		else
		{
			Crouch();
		}
	}
}

void AKeinsCharacter::AimPressed(const FInputActionValue& Value)
{
	if (Combat)
	{
		Combat->AimButtonPressed(true);
	}
}

void AKeinsCharacter::AimReleased(const FInputActionValue& Value)
{
	if (Combat)
	{
		Combat->AimButtonPressed(false);
	}
}

void AKeinsCharacter::Jump()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Super::Jump();
	}
}

void AKeinsCharacter::FirePressed(const FInputActionValue& Value)
{
	if (Combat)
	{
		Combat->FireButtonPressed(true);
	}
}

void AKeinsCharacter::FireReleased(const FInputActionValue& Value)
{
	if (Combat)
	{
		Combat->FireButtonPressed(false);
	}
}

void AKeinsCharacter::Reload(const FInputActionValue& Value)
{
	if (Combat)
	{
		Combat->Reload();
	}
}

void AKeinsCharacter::GrenadeButtonPressed(const FInputActionValue& Value)
{
	if (Combat)
	{
		Combat->ThrowGrenade();
	}
}

void AKeinsCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void AKeinsCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AKeinsCharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping); //注意这里调用的是父类函数
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AKeinsCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AKeinsCharacter::Look);
		EnhancedInputComponent->BindAction(EquipAction, ETriggerEvent::Started, this, &AKeinsCharacter::Equip);
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &AKeinsCharacter::DoCrouch);
		EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &AKeinsCharacter::AimPressed);
		EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &AKeinsCharacter::AimReleased);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AKeinsCharacter::FirePressed);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &AKeinsCharacter::FireReleased);
		EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &AKeinsCharacter::Reload);
		EnhancedInputComponent->BindAction(ThrowGrenadeAction, ETriggerEvent::Started, this, &AKeinsCharacter::GrenadeButtonPressed);
	}
}

void AKeinsCharacter::CalculateAO_Pitch()
{
	AO_Pitch = GetBaseAimRotation().Pitch; //然而网络复制时会压缩旋转体，排掉负数部分
	if (AO_Pitch > 90.f && !IsLocallyControlled()) //所以我们让他回来
	{
		FVector2D InRange(270.f,360.f);
		FVector2D OutRange(-90.f,0.f);
		AO_Pitch = FMath::GetMappedRangeValueClamped(InRange,OutRange,AO_Pitch);
	}
}

void AKeinsCharacter::AimOffset(float DeltaTime) //Yaw是左右看，Pitch是上下
{
	if (Combat && (Combat->EquippedWeapon == nullptr)) return;
	bool bIsInAir = GetMovementComponent()->IsFalling();
	float Speed = CalculateSpeed();
	if (Speed == 0.f && !bIsInAir)
	{
		bRotateRootBone = true;
		FRotator CurrentAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		FRotator DeltaAimRotation = UKismetMathLibrary::NormalizedDeltaRotator(CurrentAimRotation,StartAimRotation); //注意两个参数顺序
		AO_Yaw = DeltaAimRotation.Yaw;
		if (TurningInPlace == ETurningInPlace::ETIP_NotTurning)
		{
			InterpAO_Yaw = AO_Yaw;
		}
		bUseControllerRotationYaw = true;
		TurnInPlace(DeltaTime);
	}
	if (Speed > 0.f || bIsInAir)
	{
		bRotateRootBone = false;
		StartAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		AO_Yaw = 0.f;
		bUseControllerRotationYaw = true;
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
	}
	CalculateAO_Pitch();
}

void AKeinsCharacter::SimProxiesTurn()
{
	if (Combat == nullptr || Combat->EquippedWeapon == nullptr) return;
	bRotateRootBone = false;
	float Speed = CalculateSpeed();
	if (Speed > 0.f)
	{
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
		return;
	}
	CalculateAO_Pitch();
	ProxyRotationLastFrame = ProxyRotation;
	ProxyRotation = GetActorRotation();
	ProxyYaw = UKismetMathLibrary::NormalizedDeltaRotator(ProxyRotationLastFrame, ProxyRotation).Yaw;
	if (FMath::Abs(ProxyYaw) > TurnThreshold)
	{
		if (ProxyYaw > TurnThreshold)
		{
			TurningInPlace = ETurningInPlace::ETIP_Right;
		}
		else if (ProxyYaw < -TurnThreshold)
		{
			TurningInPlace = ETurningInPlace::ETIP_Left;
		}
		else
		{
			TurningInPlace = ETurningInPlace::ETIP_NotTurning;
		}
		return;
	}
	TurningInPlace = ETurningInPlace::ETIP_NotTurning; //默认行为
}

void AKeinsCharacter::TurnInPlace(float DeltaTime)
{
	if (AO_Yaw > 90.f)
	{
		TurningInPlace = ETurningInPlace::ETIP_Right;
	}
	else if (AO_Yaw < -90.f)
	{
		TurningInPlace = ETurningInPlace::ETIP_Left;
	}
	if (TurningInPlace != ETurningInPlace::ETIP_NotTurning)
	{
		InterpAO_Yaw = FMath::FInterpTo(InterpAO_Yaw, 0.f, DeltaTime,4.f);
		AO_Yaw = InterpAO_Yaw;
		if (FMath::Abs(AO_Yaw) < 15.F)
		{
			TurningInPlace = ETurningInPlace::ETIP_NotTurning;
			StartAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		}
	}
}

void AKeinsCharacter::HideCameraIfCharacterClose()
{
	if (!IsLocallyControlled()) return;
	if ((FollowCamera->GetComponentLocation() - GetActorLocation()).Size() < CameraThreshold)
	{
		GetMesh()->SetVisibility(false);
		if (Combat && Combat->EquippedWeapon && Combat->EquippedWeapon->GetWeaponMesh())
		{
			Combat->EquippedWeapon->GetWeaponMesh()->bOwnerNoSee = true;
		}
	}
	else
	{
		GetMesh()->SetVisibility(true);
		if (Combat && Combat->EquippedWeapon && Combat->EquippedWeapon->GetWeaponMesh())
		{
			Combat->EquippedWeapon->GetWeaponMesh()->bOwnerNoSee = false;
		}
	}
}

float AKeinsCharacter::CalculateSpeed()
{
	FVector Velocity = GetVelocity();
	Velocity.Z = 0.f;
	return Velocity.Size();
}

void AKeinsCharacter::OnRep_OverlappingWeapon(AWeaponBase* LastWeapon)
{
	if (OverlappingWeapon)
	{
		OverlappingWeapon->ShowPickupWidget(true);
	}
	if (LastWeapon)
	{
		LastWeapon->ShowPickupWidget(false);
	}
}

AWeaponBase* AKeinsCharacter::GetEquippedWeapon()
{
	if (Combat == nullptr) return nullptr;
	return Combat->EquippedWeapon;
}

ECombatState AKeinsCharacter::GetCombatState() const
{
	if (Combat == nullptr) return ECombatState::ECS_MAX;
	return Combat->CombatState;
}