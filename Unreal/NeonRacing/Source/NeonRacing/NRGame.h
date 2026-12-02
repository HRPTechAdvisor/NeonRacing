#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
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