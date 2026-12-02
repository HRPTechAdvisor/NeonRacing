#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "NRRaceProgress.h"
#include "NRGame.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;

UCLASS()
class ANRCar : public APawn {
 GENERATED_BODY()
public:
 ANRCar();
 float GetSpeedKmh() const { return FMath::Abs(Speed)*0.036f; }
 int32 GetCheckpoint() const { return Race.Gate; }
 int32 GetLap() const { return Race.Lap; }
 float GetRaceTime() const { return Race.Elapsed; }
 bool IsFinished() const { return Race.IsFinished(); }
 virtual void Tick(float DeltaSeconds) override;
 virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
protected:
 virtual void BeginPlay() override;
private:
 UPROPERTY() UBoxComponent* Body;
 UPROPERTY() UStaticMeshComponent* Visual;
 UPROPERTY() USpringArmComponent* Boom;
 UPROPERTY() UCameraComponent* Camera;
 float Throttle=0, Steering=0, Speed=0;
 void Drive(float V);
 void Steer(float V);
 void ResetCar();
 void ToggleCamera();
 void BrakeOn();
 void BrakeOff();
 void TogglePause();
 bool bBrake=false, bCloseCamera=false;
 bool bAnimatedWheels = false;
 float WheelRollDegrees = 0.f;
 void UpdateDriveTest(float DeltaSeconds);
 bool bDriveTest = false;
 float DriveTestElapsed = 0.f;
 float DriveTestLimit = 130.f;
 double PreviousFrameTime = 0.0;
 FString DriveReportPath;
 TArray<float> DriveFrameMilliseconds;
 FNRRaceProgress Race;
 UPROPERTY() TArray<UStaticMeshComponent*> Wheels;
 UPROPERTY() UStaticMeshComponent* Cabin;
 UPROPERTY() class UMaterialInstanceDynamic* Paint;
 FVector StartLocation;
 FRotator StartRotation;
};

UCLASS()
class ANRGameMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ANRGameMode();
 virtual void StartPlay() override;
};
UCLASS()
class ANRHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
