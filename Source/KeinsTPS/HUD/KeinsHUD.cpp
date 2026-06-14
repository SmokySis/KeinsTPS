// Fill out your copyright notice in the Description page of Project Settings.


#include "KeinsHUD.h"

#include "GameFramework/PlayerController.h"
#include "CharacterOverlay.h"
#include "Announcement.h"

void AKeinsHUD::BeginPlay()
{
	Super::BeginPlay();
}

void AKeinsHUD::AddCharacterOverlay()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (PlayerController && CharacterOverlayClass)
	{
		CharacterOverlay = CreateWidget<UCharacterOverlay>(PlayerController,CharacterOverlayClass);
		CharacterOverlay->AddToViewport();
	}
}

void AKeinsHUD::AddAnnouncement()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (PlayerController && AnnouncementClass)
	{
		Announcement = CreateWidget<UAnnouncement>(PlayerController,AnnouncementClass);
		Announcement->AddToViewport();
	}
}

void AKeinsHUD::DrawHUD()
{
	Super::DrawHUD();
	FVector2D ViewportSize;
	FLinearColor Color = HUDPackage.CrosshairColor;
	if (GEngine)
	{
		GEngine->GameViewport->GetViewportSize(ViewportSize);
		const FVector2D ViewportCenter(ViewportSize.X / 2.f, ViewportSize.Y / 2.f);
		float SpreadScaled = CrosshairSpreadMax * HUDPackage.CrosshairSpread;
		if (HUDPackage.CrosshairCenter)
		{
			FVector2D Spread(0.f,0.f);
			DrawCrosshair(HUDPackage.CrosshairCenter, ViewportCenter, Spread,Color);
		}
		if (HUDPackage.CrosshairLeft)
		{
			FVector2D Spread(-SpreadScaled,0.f); //-X方向也就是左边
			DrawCrosshair(HUDPackage.CrosshairLeft, ViewportCenter,Spread,Color);
		}
		if (HUDPackage.CrosshairRight)
		{
			FVector2D Spread(SpreadScaled,0.f);
			DrawCrosshair(HUDPackage.CrosshairRight, ViewportCenter,Spread,Color);
		}
		if (HUDPackage.CrosshairTop)
		{
			FVector2D Spread(0.f,-SpreadScaled); //-Y方向才是向上
			DrawCrosshair(HUDPackage.CrosshairTop, ViewportCenter,Spread,Color);
		}
		if (HUDPackage.CrosshairBottom)
		{
			FVector2D Spread(0.f,SpreadScaled);
			DrawCrosshair(HUDPackage.CrosshairBottom, ViewportCenter,Spread,Color);
		}
	}
}

void AKeinsHUD::DrawCrosshair(UTexture2D* Texture, FVector2D ViewportCenter, FVector2D Spread,FLinearColor Color)
{
	const float TextureWidth = Texture->GetSizeX();
	const float TextureHeight = Texture->GetSizeY();
	const FVector2D TextureDrawPoint(
		ViewportCenter.X - (TextureWidth / 2.f) + Spread.X,
		ViewportCenter.Y - (TextureHeight / 2.f) + Spread.Y); //直角坐标系原点开始作图？
	DrawTexture(
		Texture,
		TextureDrawPoint.X,TextureDrawPoint.Y,
		TextureWidth,TextureHeight,
		0.f,0.f,
		1.f,1.f,
		Color);
}
