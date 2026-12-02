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
#include "Engine/SkyAtmosphere.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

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
 Visual->SetRelativeScale3D(FVector(4.2,1.9,1.1));
 Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("Chase"));
 Boom->SetupAttachment(Body);
 Boom->TargetArmLength=650;
 Boom->SetRelativeRotation(FRotator(-15,0,0));
 Boom->bEnableCameraLag=true;
 Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
 Camera->SetupAttachment(Boom,USpringArmComponent::SocketName);
}
void ANRCar::BeginPlay(){ Super::BeginPlay(); StartLocation=GetActorLocation(); StartRotation=GetActorRotation(); }
void ANRCar::Drive(float V){Throttle=V;}
void ANRCar::Steer(float V){Steering=V;}
void ANRCar::ResetCar(){Speed=0; SetActorLocationAndRotation(StartLocation,StartRotation,false,nullptr,ETeleportType::TeleportPhysics);}
void ANRCar::SetupPlayerInputComponent(UInputComponent* Input){
 Super::SetupPlayerInputComponent(Input);
 Input->BindAxis("Drive",this,&ANRCar::Drive);
 Input->BindAxis("Steer",this,&ANRCar::Steer);
 Input->BindAction("ResetCar",IE_Pressed,this,&ANRCar::ResetCar);
}
void ANRCar::Tick(float Dt){
 Super::Tick(Dt);
 Speed=FMath::Clamp(Speed+Throttle*1600*Dt,-1200.f,6500.f);
 if(FMath::IsNearlyZero(Throttle)) Speed=FMath::FInterpConstantTo(Speed,0,Dt,350);
 AddActorWorldRotation(FRotator(0,Steering*FMath::Clamp(Speed/800.f,-1.f,1.f)*65*Dt,0));
 FHitResult Hit;
 AddActorWorldOffset(GetActorForwardVector()*Speed*Dt,true,&Hit);
 if(Hit.bBlockingHit) Speed=0;
}
ANRGameMode::ANRGameMode(){DefaultPawnClass=ANRCar::StaticClass();}
void ANRGameMode::StartPlay(){
 Super::StartPlay();
 UWorld* W=GetWorld();
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(!W||!Cube)return;
 auto Block=[&](FVector P,FVector S){
 auto* A=W->SpawnActor<AStaticMeshActor>(P,FRotator::ZeroRotator);
 if(A){auto* M=A->GetStaticMeshComponent(); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(Cube); A->SetActorScale3D(S); M->SetCollisionProfileName(TEXT("BlockAll"));}
 };
 Block(FVector(0,0,-120),FVector(220,160,1));
 for(int I=-10;I<=10;++I){Block(FVector(I*900,4200,350),FVector(5,5,9));Block(FVector(I*900,-4200,350),FVector(5,5,9));}
 W->SpawnActor<ADirectionalLight>(FVector(0,0,3000),FRotator(-35,35,0));
 W->SpawnActor<ASkyAtmosphere>();
}