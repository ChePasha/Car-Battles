#include "CarPawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Components/StaticMeshComponent.h"

ACarPawn::ACarPawn()
{
    PrimaryActorTick.bCanEverTick = true;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    CarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarMesh"));
    CarMesh->SetupAttachment(RootComponent);
    CarMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    CarMesh->SetCollisionObjectType(ECC_Pawn);
    CarMesh->SetCollisionResponseToAllChannels(ECR_Block);
    // Создаём SpringArm (пружинный подвес для камеры)
    //SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    //SpringArm->SetupAttachment(RootComponent);
    //SpringArm->TargetArmLength = 500.0f;              // расстояние от машины (в см)
    //SpringArm->SetRelativeRotation(FRotator(-10.0f, 0.0f, 0.0f)); // наклон вниз
    //SpringArm->bDoCollisionTest = true;               // камера не заезжает в стены
    //SpringArm->bInheritPitch = false;
    //SpringArm->bInheritYaw = true;                    // поворачивается с машиной
    //SpringArm->bInheritRoll = false;
    //SpringArm->bEnableCameraLag = true;               // плавное следование
    //SpringArm->CameraLagSpeed = 5.0f;
    //SpringArm->bEnableCameraRotationLag = true; // плавный поворот камеры
    //SpringArm->CameraRotationLagSpeed = 15.0f;  // скорость поворота (очень быстро, чтобы не отставала)

    // Создаём камеру и крепим к концу SpringArm
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(RootComponent);
    FollowCamera->SetRelativeLocation(FVector(-300.0f, 0.0f, 200.0f)); // сзади, выше
    FollowCamera->SetRelativeRotation(FRotator(-10.0f, 0.0f, 0.0f));

    CurrentForwardSpeed = 0.0f;
    CurrentSteerInput = 0.0f;
    CurrentThrottleInput = 0.0f;
}

void ACarPawn::BeginPlay()
{
    Super::BeginPlay();

    if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
        {
            if (DefaultMappingContext)
            {
                Subsystem->AddMappingContext(DefaultMappingContext, 0);
            }
        }
    }
}

void ACarPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Ускорение / замедление на основе ввода Throttle
    CurrentForwardSpeed += CurrentThrottleInput * Acceleration * DeltaTime;
    CurrentForwardSpeed = FMath::Clamp(CurrentForwardSpeed, -MaxSpeed * 0.5f, MaxSpeed);

    // Естественное замедление, если педаль газа не нажата
    if (FMath::Abs(CurrentThrottleInput) < 0.1f)
    {
        CurrentForwardSpeed = FMath::FInterpTo(CurrentForwardSpeed, 0.0f, DeltaTime, Deceleration);
    }

    // Перемещение вперёд/назад
    FVector CurrentLocation = GetActorLocation();
    CurrentLocation += GetActorForwardVector() * CurrentForwardSpeed * DeltaTime;
    SetActorLocation(CurrentLocation);

    // Поворот только при движении (скорость > 10 см/с)
    if (FMath::Abs(CurrentForwardSpeed) > 10.0f)
    {
        float TurnAngle = CurrentSteerInput * TurnSpeed * DeltaTime * (CurrentForwardSpeed / MaxSpeed);
        AddActorLocalRotation(FRotator(0.0f, TurnAngle, 0.0f));
    }

    // Позиция камеры относительно машины
    FVector DesiredCamPos = GetActorLocation() + GetActorForwardVector() * -500.0f + FVector(0, 0, 100.0f);
    FRotator DesiredCamRot = (GetActorLocation() - DesiredCamPos).Rotation();

    // Плавная интерполяция (опционально)
    FVector CurrentCamPos = FollowCamera->GetComponentLocation();
    FRotator CurrentCamRot = FollowCamera->GetComponentRotation();

    FVector NewCamPos = FMath::VInterpTo(CurrentCamPos, DesiredCamPos, DeltaTime, 10.0f);
    FRotator NewCamRot = FMath::RInterpTo(CurrentCamRot, DesiredCamRot, DeltaTime, 10.0f);

    FollowCamera->SetWorldLocation(NewCamPos);
    FollowCamera->SetWorldRotation(NewCamRot);
}

void ACarPawn::Throttle(const FInputActionValue& Value)
{
    CurrentThrottleInput = Value.Get<float>(); // от -1 (задний ход) до +1 (вперёд)

}

void ACarPawn::Steer(const FInputActionValue& Value)
{
    CurrentSteerInput = Value.Get<float>();
    UE_LOG(LogTemp, Warning, TEXT("Steer: %f"), CurrentSteerInput);
}

void ACarPawn::ThrottleReset()
{
    CurrentThrottleInput = 0.0f;
    UE_LOG(LogTemp, Warning, TEXT("Throttle reset to 0"));
}

void ACarPawn::SteerReset()
{
    CurrentSteerInput = 0.0f;
    UE_LOG(LogTemp, Warning, TEXT("Steer reset to 0"));
}

void ACarPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        // Для газа
        if (ThrottleAction)
        {
            EnhancedInput->BindAction(ThrottleAction, ETriggerEvent::Started, this, &ACarPawn::Throttle);
            EnhancedInput->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &ACarPawn::ThrottleReset);
        }
        // Для поворота
        if (SteerAction)
        {
            EnhancedInput->BindAction(SteerAction, ETriggerEvent::Started, this, &ACarPawn::Steer);
            EnhancedInput->BindAction(SteerAction, ETriggerEvent::Completed, this, &ACarPawn::SteerReset);
        }
    }
}