#include "NRGame.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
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
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace {
 constexpr float RoadSurfaceZ = -70.f;
 const FVector Gates[] = { FVector(6500,0,0), FVector(6500,3000,0), FVector(-6500,3000,0), FVector(-6500,0,0) };
}

static void NRLight(UWorld* W,FVector P,FLinearColor Color,float Intensity,float Radius){
 auto* A=W->SpawnActor<APointLight>(P,FRotator::ZeroRotator);
 if(A){auto* L=A->PointLightComponent.Get(); L->SetMobility(EComponentMobility::Movable); L->SetLightColor(Color); L->SetIntensity(Intensity); L->SetAttenuationRadius(Radius); L->SetCastShadows(false);}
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
 static ConstructorHelpers::FObjectFinder<UStaticMesh> GT(TEXT("/Game/NeonRacing/Vehicles/NR_GT01.NR_GT01"));
 if(GT.Succeeded()){
  Visual->SetStaticMesh(GT.Object);
  Visual->SetRelativeScale3D(FVector::OneVector);
  Visual->SetRelativeLocation(FVector(0, 0, RoadSurfaceZ - GT.Object->GetBoundingBox().Min.Z));
  Cabin->SetVisibility(false); for(auto* Wheel:Wheels) Wheel->SetVisibility(false);
  Body->SetBoxExtent(FVector(228,114,65));
  UE_LOG(LogTemp,Display,TEXT("NeonRacing: original GT01 mesh loaded"));
 }
 Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("Chase"));
 Boom->SetupAttachment(Body);
 Boom->TargetArmLength=720;
 Boom->SetRelativeRotation(FRotator(-11,0,0));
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
 // NR_SURFACE_INTEGRATED
 auto LoadMat=[](const TCHAR* Path){return LoadObject<UMaterialInterface>(nullptr,Path);};
 auto* Asphalt=LoadMat(TEXT("/Game/NeonRacing/Materials/M_Asphalt.M_Asphalt"));
 auto* Concrete=LoadMat(TEXT("/Game/NeonRacing/Materials/M_Concrete.M_Concrete"));
 auto* Glass=LoadMat(TEXT("/Game/NeonRacing/Materials/M_Glass.M_Glass"));
 auto* Mark=LoadMat(TEXT("/Game/NeonRacing/Materials/M_WhiteMark.M_WhiteMark"));
 auto* Cyan=LoadMat(TEXT("/Game/NeonRacing/Materials/M_NeonCyan.M_NeonCyan"));
 auto* Rose=LoadMat(TEXT("/Game/NeonRacing/Materials/M_NeonRose.M_NeonRose"));
 auto* Metal=LoadMat(TEXT("/Game/NeonRacing/Materials/M_Metal.M_Metal"));
 TMap<UMaterialInterface*, TArray<FTransform>> DecorativeBlocks;
 auto Block=[&](FVector P,FVector S,UMaterialInterface* Mat=nullptr,bool Collision=true){
  if (!Collision)
  {
   DecorativeBlocks.FindOrAdd(Mat).Emplace(FQuat::Identity, P, S);
   return;
  }
 auto* A=W->SpawnActor<AStaticMeshActor>(P,FRotator::ZeroRotator);
 if(A){auto* M=A->GetStaticMeshComponent(); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(Cube); A->SetActorScale3D(S); M->SetCollisionProfileName(TEXT("BlockAll")); if(Mat) M->SetMaterial(0,Mat);}
 };
 Block(FVector(0,0,RoadSurfaceZ - 50.f),FVector(220,160,1),Asphalt);
 Block(FVector(0,1500,-20),FVector(105,15,1),Concrete);
 for(int32 X=-6000;X<=6000;X+=600){
  Block(FVector(X,-1050,-65),FVector(2,.14,.05),Mark,false);
  Block(FVector(X,4050,-65),FVector(2,.14,.05),Mark,false);
 }
 for(int32 Y=0;Y<=3000;Y+=300){
  Block(FVector(-8000,Y,0),FVector(.5,2.8,1.4),Metal);
  Block(FVector(8000,Y,0),FVector(.5,2.8,1.4),Metal);
 }
 for(int I=-10;I<=10;++I){Block(FVector(I*900,4200,350),FVector(5,5,9),Concrete);Block(FVector(I*900,-4200,350),FVector(5,5,9),Concrete);}
 for(const FVector& G:Gates){Block(G+FVector(0,1000,120),FVector(.3,.3,2.4),Cyan,false); Block(G+FVector(0,-1000,120),FVector(.3,.3,2.4),Cyan,false);}

 // Original cinematic neon district: layered architecture, light pylons and atmospheric depth.
 for(int32 I=-8;I<=8;++I){
  const float X=I*1050.f;
  for(int32 Side : {-1,1}){
   const float Y=Side*6200.f;
   const float H=1200.f+float((I*I+7)%5)*450.f;
   Block(FVector(X,Y,H*.5f-70),FVector(7,9,H/100.f),Glass);
   Block(FVector(X,Y,H-20),FVector(7.6,9.6,.45),Metal);
   for(float Z=180;Z<H-100;Z+=280){
    Block(FVector(X,Y-Side*460,Z),FVector(5.9,.15,.18),I%2?Cyan:Rose,false);
   }
   NRLight(W,FVector(X,Side>0?3800:-2200,420),I%2?FLinearColor(.08f,.4f,1.f):FLinearColor(1.f,.04f,.35f),18000,1800);
  }
 }
 for(int32 I=-6;I<=6;++I){
  Block(FVector(I*900,1500,160),FVector(.45,.45,4.6),Metal);
  NRLight(W,FVector(I*900,1500,440),FLinearColor(.08f,.8f,1.f),9000,1300);
 }
 for(int32 X=-6000;X<=6000;X+=800){
  Block(FVector(X,0,-66),FVector(3,.11,.025),Mark,false);
  Block(FVector(X,3000,-66),FVector(3,.11,.025),Mark,false);
 }
 for(int32 Side : {-1,1}){
  for(int32 X=-6000;X<=6000;X+=1200){
   Block(FVector(X,1500+Side*800,30),FVector(11.7,.15,.2),Side>0?Cyan:Rose,false);
  }
 }
 // Painted curb modules line the inside of the two long straights.
 for (int32 X = -6000; X <= 6000; X += 400)
 {
  for (const float Y : {850.f, 2150.f})
  {
   Block(FVector(X, Y, -67), FVector(3.9, 0.45, 0.06), Metal, false);
   Block(FVector(X - 100, Y, -62), FVector(1.7, 0.38, 0.04), Mark, false);
   Block(FVector(X + 100, Y, -62), FVector(1.7, 0.38, 0.04), Rose, false);
  }
 }

 const FVector Gantry = Gates[0];
 for (const float Side : {-1.f, 1.f})
 {
  Block(Gantry + FVector(0, Side * 1000, 220), FVector(0.75, 0.75, 5.8), Metal, false);
  Block(Gantry + FVector(-40, Side * 1000, 220), FVector(0.08, 0.26, 4.7), Cyan, false);
  Block(Gantry + FVector(0, Side * 1000, -35), FVector(1.6, 1.6, 0.7), Concrete, false);
 }
 Block(Gantry + FVector(0, 0, 510), FVector(0.8, 20.7, 0.65), Metal, false);
 for (int32 Y = -800; Y <= 800; Y += 200)
 {
  Block(Gantry + FVector(-43, Y, 510), FVector(0.09, 1.4, 0.14), Cyan, false);
 }

 if (AActor* Decoration = W->SpawnActor<AActor>())
 {
  auto* Root = NewObject<USceneComponent>(Decoration);
  Decoration->SetRootComponent(Root);
  Decoration->AddInstanceComponent(Root);
  Root->RegisterComponent();
  int32 InstanceCount = 0;
  for (const auto& Batch : DecorativeBlocks)
  {
   auto* Mesh = NewObject<UInstancedStaticMeshComponent>(Decoration);
   Decoration->AddInstanceComponent(Mesh);
   Mesh->SetupAttachment(Root);
   Mesh->SetStaticMesh(Cube);
   Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Mesh->SetCanEverAffectNavigation(false);
   if (Batch.Key)
   {
    Mesh->SetMaterial(0, Batch.Key);
   }
   Mesh->AddInstances(Batch.Value, false, false, false);
   Mesh->RegisterComponent();
   InstanceCount += Batch.Value.Num();
  }
  UE_LOG(LogTemp, Display, TEXT("NeonRacing: %d circuit details rendered in %d instance groups"), InstanceCount, DecorativeBlocks.Num());
 }
 if(Asphalt&&Concrete&&Glass&&Mark&&Cyan&&Rose&&Metal) UE_LOG(LogTemp,Display,TEXT("NeonRacing: seven circuit materials loaded"));
 auto* Fog=W->SpawnActor<AExponentialHeightFog>();
 if(Fog){auto* F=Fog->GetComponent(); F->SetFogDensity(.018f); F->SetFogHeightFalloff(.22f);}
 auto* PP=W->SpawnActor<APostProcessVolume>();
 if(PP){PP->bUnbound=true; auto& S=PP->Settings; S.bOverride_BloomIntensity=true; S.BloomIntensity=.65f; S.bOverride_VignetteIntensity=true; S.VignetteIntensity=.28f; S.bOverride_AutoExposureBias=true; S.AutoExposureBias=.5f;}

 auto* Sun=W->SpawnActor<ADirectionalLight>(FVector(0,0,3000),FRotator(-12,35,0));
 if(Sun){Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable); Sun->GetLightComponent()->SetIntensity(3.5f); Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f,.62f,.38f));}
 if(auto* Atmosphere=W->SpawnActor<AActor>()){ auto* Component=NewObject<USkyAtmosphereComponent>(Atmosphere); Atmosphere->SetRootComponent(Component); Atmosphere->AddInstanceComponent(Component); Component->RegisterComponent(); }
 auto* Sky=W->SpawnActor<ASkyLight>(); if(Sky){Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable); Sky->GetLightComponent()->RecaptureSky();}

 Super::StartPlay();
 for(FConstPlayerControllerIterator It=W->GetPlayerControllerIterator();It;++It){
  if(APlayerController* PC=It->Get()){
   if(!Cast<ANRCar>(PC->GetPawn())){ RestartPlayerAtTransform(PC,FTransform(FRotator::ZeroRotator,FVector(0,0,0))); }
   if(ANRCar* Car=Cast<ANRCar>(PC->GetPawn())){ PC->SetViewTarget(Car); UE_LOG(LogTemp,Display,TEXT("NeonRacing: player car ready")); }
  }
 }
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
