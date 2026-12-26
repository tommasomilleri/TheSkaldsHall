#include "MainMenuPawn.h"
#include "Camera/CameraComponent.h"
#include "MotionControllerComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	void ApplyPlayerInputMode(APlayerController* PC, bool bInHMDActive)
	{
		if (!PC) return;

		if (bInHMDActive)
		{
			PC->bShowMouseCursor = false;
			PC->SetInputMode(FInputModeGameOnly());
		}
		else
		{
			PC->bShowMouseCursor = true;
			FInputModeGameAndUI Mode;
			Mode.SetHideCursorDuringCapture(false);
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Mode);
		}
	}
}

AMainMenuPawn::AMainMenuPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;

	VROrigin = CreateDefaultSubobject<USceneComponent>(TEXT("VROrigin"));
	SetRootComponent(VROrigin);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(VROrigin);
	Camera->bLockToHmd = true;

	LeftController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftController"));
	LeftController->SetupAttachment(VROrigin);
	LeftController->SetTrackingMotionSource(FName("LeftAim"));

	RightController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightController"));
	RightController->SetupAttachment(VROrigin);
	RightController->SetTrackingMotionSource(FName("RightAim"));

	LeftInteraction = CreateDefaultSubobject<UWidgetInteractionComponent>(TEXT("LeftInteraction"));
	RightInteraction = CreateDefaultSubobject<UWidgetInteractionComponent>(TEXT("RightInteraction"));
	LeftLaser = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftLaser"));
	RightLaser = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightLaser"));
	LeftCursor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftCursor"));
	RightCursor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightCursor"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	if (CylinderMesh.Succeeded())
	{
		LeftLaser->SetStaticMesh(CylinderMesh.Object);
		RightLaser->SetStaticMesh(CylinderMesh.Object);
	}
	if (SphereMesh.Succeeded())
	{
		LeftCursor->SetStaticMesh(SphereMesh.Object);
		RightCursor->SetStaticMesh(SphereMesh.Object);
	}
	if (BaseMat.Succeeded())
	{
		LaserBaseMaterial = BaseMat.Object;
	}

	// Indici 1 e 2 per evitare conflitti con il puntatore hardware del mouse (0).
	SetupHand(RightController, RightInteraction, RightLaser, RightCursor, 1);
	SetupHand(LeftController, LeftInteraction, LeftLaser, LeftCursor, 2);

	// Asset reali su disco: necessari affinche' OpenXR registri i grilletti nell'Action Set.
	static ConstructorHelpers::FObjectFinder<UInputAction> RightAct(TEXT("/Game/Menu/Input/IA_MenuClickRight.IA_MenuClickRight"));
	static ConstructorHelpers::FObjectFinder<UInputAction> LeftAct(TEXT("/Game/Menu/Input/IA_MenuClickLeft.IA_MenuClickLeft"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MenuIMC(TEXT("/Game/Menu/Input/IMC_MainMenu.IMC_MainMenu"));

	if (RightAct.Succeeded()) ClickRightAction = RightAct.Object;
	if (LeftAct.Succeeded())  ClickLeftAction = LeftAct.Object;
	if (MenuIMC.Succeeded())  MenuMappingContext = MenuIMC.Object;
}

void AMainMenuPawn::SetupHand(UMotionControllerComponent* HandController, UWidgetInteractionComponent* Interaction,
	UStaticMeshComponent* Laser, UStaticMeshComponent* Cursor, int32 PointerIndex)
{
	Interaction->SetupAttachment(HandController);
	Interaction->InteractionDistance = InteractionDistance;
	Interaction->InteractionSource = EWidgetInteractionSource::World;
	Interaction->PointerIndex = PointerIndex;
	Interaction->VirtualUserIndex = PointerIndex;
	Interaction->bEnableHitTesting = true;
	Interaction->bShowDebug = false;

	for (UStaticMeshComponent* M : { Laser, Cursor })
	{
		M->SetupAttachment(Interaction);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->SetGenerateOverlapEvents(false);
	}

	// Il cilindro engine e' alto 100 cm lungo Z: Pitch -90 porta Z sul +X del puntatore.
	Laser->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	Laser->SetRelativeLocation(FVector(InteractionDistance * 0.5f, 0.f, 0.f));
	Laser->SetRelativeScale3D(FVector(LaserThickness / 100.f, LaserThickness / 100.f, InteractionDistance / 100.f));

	Cursor->SetRelativeScale3D(FVector(0.03f));
	Cursor->SetVisibility(false);
}

void AMainMenuPawn::BeginPlay()
{
	Super::BeginPlay();

	bHMDActive = UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();

	RightInteraction->InteractionDistance = InteractionDistance;
	LeftInteraction->InteractionDistance = InteractionDistance;

	if (bHMDActive)
	{
		UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Stage);

		RightInteraction->InteractionSource = EWidgetInteractionSource::World;
		LeftInteraction->InteractionSource = EWidgetInteractionSource::World;
		RightInteraction->bEnableHitTesting = true;
		LeftInteraction->bEnableHitTesting = true;

		ApplyLaserMaterial(LeftLaser);
		ApplyLaserMaterial(RightLaser);
		ApplyLaserMaterial(LeftCursor);
		ApplyLaserMaterial(RightCursor);

		LeftLaser->SetVisibility(true);
		RightLaser->SetVisibility(true);

		UpdateLaser(RightInteraction, RightLaser, RightCursor);
		UpdateLaser(LeftInteraction, LeftLaser, LeftCursor);
	}
	else
	{
		Camera->bLockToHmd = false;
		Camera->SetRelativeLocation(FVector(0.f, 0.f, DesktopEyeHeight));

		RightInteraction->InteractionSource = EWidgetInteractionSource::Mouse;
		RightInteraction->bEnableHitTesting = true;

		LeftInteraction->SetActive(false);
		LeftInteraction->bEnableHitTesting = false;

		for (UStaticMeshComponent* M : { LeftLaser, RightLaser, LeftCursor, RightCursor })
		{
			M->SetVisibility(false);
		}
	}

	ApplyPlayerInputMode(Cast<APlayerController>(GetController()), bHMDActive);
}

void AMainMenuPawn::ApplyLaserMaterial(UStaticMeshComponent* Mesh) const
{
	if (!Mesh || !LaserBaseMaterial) return;
	if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(LaserBaseMaterial, Mesh))
	{
		MID->SetVectorParameterValue(TEXT("Color"), LaserColor);
		Mesh->SetMaterial(0, MID);
	}
}

void AMainMenuPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	bHMDActive = UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (ClickRightAction)
		{
			EIC->BindAction(ClickRightAction, ETriggerEvent::Started, this, &AMainMenuPawn::OnClickRightPressed);
			EIC->BindAction(ClickRightAction, ETriggerEvent::Completed, this, &AMainMenuPawn::OnClickRightReleased);
			EIC->BindAction(ClickRightAction, ETriggerEvent::Canceled, this, &AMainMenuPawn::OnClickRightReleased);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[MainMenuPawn] Asset /Game/Menu/Input/IA_MenuClickRight non trovato."));
		}

		if (ClickLeftAction)
		{
			EIC->BindAction(ClickLeftAction, ETriggerEvent::Started, this, &AMainMenuPawn::OnClickLeftPressed);
			EIC->BindAction(ClickLeftAction, ETriggerEvent::Completed, this, &AMainMenuPawn::OnClickLeftReleased);
			EIC->BindAction(ClickLeftAction, ETriggerEvent::Canceled, this, &AMainMenuPawn::OnClickLeftReleased);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[MainMenuPawn] Asset /Game/Menu/Input/IA_MenuClickLeft non trovato."));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[MainMenuPawn] DefaultInputComponentClass non e' EnhancedInputComponent: il click non funzionera'."));
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	if (MenuMappingContext)
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Sub->AddMappingContext(MenuMappingContext, 100);
			}
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[MainMenuPawn] Asset /Game/Menu/Input/IMC_MainMenu non trovato."));
	}

	ApplyPlayerInputMode(PC, bHMDActive);
}

void AMainMenuPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bHMDActive) return;

	UpdateLaser(RightInteraction, RightLaser, RightCursor);
	UpdateLaser(LeftInteraction, LeftLaser, LeftCursor);
}

void AMainMenuPawn::UpdateLaser(UWidgetInteractionComponent* Interaction, UStaticMeshComponent* Laser, UStaticMeshComponent* Cursor) const
{
	if (!Interaction || !Laser || !Cursor) return;

	float Length = InteractionDistance;
	const FHitResult& Hit = Interaction->GetLastHitResult();
	const bool bOverWidget = Interaction->IsOverHitTestVisibleWidget();

	if (Hit.bBlockingHit)
	{
		const float HitDist = static_cast<float>(FVector::Dist(Interaction->GetComponentLocation(), Hit.ImpactPoint));
		Length = FMath::Clamp(HitDist, 1.f, InteractionDistance);
	}

	Laser->SetRelativeLocation(FVector(Length * 0.5f, 0.f, 0.f));
	Laser->SetRelativeScale3D(FVector(LaserThickness / 100.f, LaserThickness / 100.f, Length / 100.f));

	Cursor->SetVisibility(bOverWidget);
	if (bOverWidget)
	{
		Cursor->SetRelativeLocation(FVector(Length, 0.f, 0.f));
	}
}

void AMainMenuPawn::OnClickRightPressed()
{
	if (RightInteraction) RightInteraction->PressPointerKey(EKeys::LeftMouseButton);
}

void AMainMenuPawn::OnClickRightReleased()
{
	if (RightInteraction) RightInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
}

void AMainMenuPawn::OnClickLeftPressed()
{
	if (bHMDActive && LeftInteraction) LeftInteraction->PressPointerKey(EKeys::LeftMouseButton);
}

void AMainMenuPawn::OnClickLeftReleased()
{
	if (bHMDActive && LeftInteraction) LeftInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
}
void AMainMenuPawn::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MenuMappingContext)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			if (ULocalPlayer* LP = PC->GetLocalPlayer())
			{
				if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
				{
					Sub->RemoveMappingContext(MenuMappingContext);
				}
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}
