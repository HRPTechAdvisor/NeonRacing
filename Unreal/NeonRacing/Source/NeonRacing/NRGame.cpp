#include "NRGame.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/SkyAtmosphereComponent.h"
#include "EngineUtils.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerStart.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace {
 const FVector Gates[] = { FVector(6500,0,0), FVector(6500,3000,0), FVector(-6500,3000,0), FVector(-6500,0,0) };
}
ANRCar::ANRCar() {
 PrimaryActorTick.bCanEverTick=true;
 Body=CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
 Body->SetBoxExtent(FVector(210,95,55));
 Body->SetCollisionProfileName(TEXT("Pawn"));
 RootComponent=Body;
 Visual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
 Visual->SetupAttachment(Body);
 Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(Cube.Succeeded()) Visual->SetStaticMesh(Cube.Object);
 Visual->SetRelativeScale3D(FVector(4.2,1.9,0.65));
 Cabin=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cabin"));
 Cabin->SetupAttachment(Body); Cabin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 if(Cube.Succeeded()) Cabin->SetStaticMesh(Cube.Object);
 Cabin->SetRelativeLocation(FVector(-30,0,48)); Cabin->SetRelativeScale3D(FVector(1.8,1.55,0.45));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 for(int32 I=0;I<4;++I){
 auto* Wheel=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"),I));
 Wheel->SetupAttachment(Body); Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 if(Cylinder.Succeeded()) Wheel->SetStaticMesh(Cylinder.Object);
 Wheel->SetRelativeLocation(FVector(I<2?140:-140,I%2?95:-95,-25));
 Wheel->SetRelativeRotation(FRotator(0,0,90)); Wheel->SetRelativeScale3D(FVector(.72,.72,.26)); Wheels.Add(Wheel);
 }
 Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("Chase"));
 Boom->SetupAttachment(Body);
 Boom->TargetArmLength=650;
 Boom->SetRelativeRotation(FRotator(-15,0,0));
 Boom->bEnableCameraLag=true;
 Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
 Camera->SetupAttachment(Boom,USpringArmComponent::SocketName);
}
void ANRCar::BeginPlay(){ Super::BeginPlay(); StartLocation=GetActorLocation(); StartRotation=GetActorRotation(); }
void ANRCar::ToggleCamera(){bCloseCamera=!bCloseCamera; Boom->TargetArmLength=bCloseCamera?300:650;}
void ANRCar::BrakeOn(){bBrake=true;}
void ANRCar::BrakeOff(){bBrake=false;}
void ANRCar::Drive(float V){Throttle=V;}
void ANRCar::Steer(float V){Steering=V;}
void ANRCar::ResetCar(){Speed=0; Race.Reset(); SetActorLocationAndRotation(StartLocation,StartRotation,false,nullptr,ETeleportType::TeleportPhysics);}
void ANRCar::SetupPlayerInputComponent(UInputComponent* Input){
 Super::SetupPlayerInputComponent(Input);
 Input->BindAxis("Drive",this,&ANRCar::Drive);
 Input->BindAxis("Steer",this,&ANRCar::Steer);
 Input->BindAction("ResetCar",IE_Pressed,this,&ANRCar::ResetCar);
 Input->BindAction("Camera",IE_Pressed,this,&ANRCar::ToggleCamera);
 Input->BindAction("Brake",IE_Pressed,this,&ANRCar::BrakeOn);
 Input->BindAction("Brake",IE_Released,this,&ANRCar::BrakeOff);
}
void ANRCar::Tick(float Dt){
 Super::Tick(Dt);
 Race.AdvanceTime(Dt);
 Speed=FMath::Clamp(Speed+Throttle*1600*Dt,-1200.f,6500.f);
 if(bBrake||IsFinished()) Speed=FMath::FInterpConstantTo(Speed,0,Dt,3500);
 if(FMath::IsNearlyZero(Throttle)) Speed=FMath::FInterpConstantTo(Speed,0,Dt,350);
 AddActorWorldRotation(FRotator(0,Steering*FMath::Clamp(Speed/800.f,-1.f,1.f)*65*Dt,0));
 FHitResult Hit;
 AddActorWorldOffset(GetActorForwardVector()*Speed*Dt,true,&Hit);
 if(Hit.bBlockingHit) Speed=0;
 if(!IsFinished() && FVector::DistSquared2D(GetActorLocation(),Gates[Race.Gate])<FMath::Square(900.f)) { Race.Visit(Race.Gate); }
}
ANRGameMode::ANRGameMode(){DefaultPawnClass=ANRCar::StaticClass(); HUDClass=ANRHUD::StaticClass();}
void ANRGameMode::StartPlay(){
 UWorld* W=GetWorld();
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(!W||!Cube){Super::StartPlay();return;}
 auto Block=[&](FVector P,FVector S){
 auto* A=W->SpawnActor<AStaticMeshActor>(P,FRotator::ZeroRotator);
 if(A){auto* M=A->GetStaticMeshComponent(); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(Cube); A->SetActorScale3D(S); M->SetCollisionProfileName(TEXT("BlockAll"));}
 };
 Block(FVector(0,0,-120),FVector(220,160,1));
 for(int I=-10;I<=10;++I){Block(FVector(I*900,4200,350),FVector(5,5,9));Block(FVector(I*900,-4200,350),FVector(5,5,9));}
 for(const FVector& G:Gates){Block(G+FVector(0,1000,120),FVector(.3,.3,2.4)); Block(G+FVector(0,-1000,120),FVector(.3,.3,2.4));}
 auto* Sun=W->SpawnActor<ADirectionalLight>(FVector(0,0,3000),FRotator(-35,35,0));
 if(Sun){Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);}
 if(auto* Atmosphere=W->SpawnActor<AActor>()){ auto* Component=NewObject<USkyAtmosphereComponent>(Atmosphere); Atmosphere->SetRootComponent(Component); Atmosphere->AddInstanceComponent(Component); Component->RegisterComponent(); }
 auto* Sky=W->SpawnActor<ASkyLight>(); if(Sky){Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable); Sky->GetLightComponent()->RecaptureSky();}
 W->SpawnActor<APlayerStart>(FVector(0,0,0),FRotator::ZeroRotator);
 Super::StartPlay();
}
void ANRHUD::DrawHUD(){
 Super::DrawHUD();
 const ANRCar* Car=Cast<ANRCar>(GetOwningPawn());
 if(!Canvas||!Car||!GEngine)return;
 auto* Font=GEngine->GetSmallFont();
 DrawText(TEXT("NEONRACING | DJTP"),FLinearColor::White,24,24,Font,2);
 DrawText(FString::Printf(TEXT("%03.0f km/h   LAP %d/3   GATE %d/4   %.1f s"),Car->GetSpeedKmh(),FMath::Min(Car->GetLap()+1,3),Car->GetCheckpoint()+1,Car->GetRaceTime()),FLinearColor::White,24,70,Font,1.5f);
 DrawText(Car->IsFinished()?TEXT("FINISH | R to restart"):TEXT("W/S drive | A/D steer | Space brake | C camera | R restart"),FLinearColor::White,24,110,Font,1);
}
