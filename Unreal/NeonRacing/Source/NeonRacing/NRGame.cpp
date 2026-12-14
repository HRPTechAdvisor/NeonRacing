#include "Components/SpotLightComponent.h"
#include "NRGame.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "HAL/PlatformTime.h"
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
 static ConstructorHelpers::FObjectFinder<UStaticMesh> StudioGT(
  TEXT("/Game/NeonRacing/Vehicles/NR_GT01_Sedan.NR_GT01_Sedan"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> OriginalGT(
  TEXT("/Game/NeonRacing/Vehicles/NR_GT01.NR_GT01"));
 if (UStaticMesh* SelectedGT = StudioGT.Succeeded() ? StudioGT.Object.Get() : OriginalGT.Object.Get())
 {
  Visual->SetStaticMesh(SelectedGT);
  Visual->SetRelativeScale3D(FVector::OneVector);
  Cabin->SetVisibility(false);
  for (auto* Wheel : Wheels) Wheel->SetVisibility(false);
  Body->SetBoxExtent(FVector(228,114,65));
 }
 static ConstructorHelpers::FObjectFinder<UStaticMesh> MotionBody(TEXT("/Game/NeonRacing/Vehicles/NR_GT01_MotionBody.NR_GT01_MotionBody"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> FrontLeft(TEXT("/Game/NeonRacing/Vehicles/NR_GT01_MotionWheel_FL.NR_GT01_MotionWheel_FL"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> FrontRight(TEXT("/Game/NeonRacing/Vehicles/NR_GT01_MotionWheel_FR.NR_GT01_MotionWheel_FR"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> RearLeft(TEXT("/Game/NeonRacing/Vehicles/NR_GT01_MotionWheel_RL.NR_GT01_MotionWheel_RL"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> RearRight(TEXT("/Game/NeonRacing/Vehicles/NR_GT01_MotionWheel_RR.NR_GT01_MotionWheel_RR"));
 bAnimatedWheels = StudioGT.Succeeded() && MotionBody.Succeeded() &&
  FrontLeft.Succeeded() && FrontRight.Succeeded() && RearLeft.Succeeded() && RearRight.Succeeded();
 if (bAnimatedWheels)
 {
  Visual->SetStaticMesh(MotionBody.Object);
  // The FBX import mirrors Blender lateral coordinates into Unreal coordinates.
  UStaticMesh* WheelMeshes[] = {FrontRight.Object.Get(), FrontLeft.Object.Get(), RearRight.Object.Get(), RearLeft.Object.Get()};
  for (int32 Index = 0; Index < Wheels.Num(); ++Index)
  {
   auto* Wheel = Wheels[Index];
   Wheel->SetStaticMesh(WheelMeshes[Index]);
   Wheel->SetRelativeLocation(FVector(Index < 2 ? 135.f : -138.f, Index % 2 ? 85.6f : -85.6f, 0.f));
   Wheel->SetRelativeRotation(FRotator::ZeroRotator);
   Wheel->SetRelativeScale3D(FVector::OneVector);
   Wheel->SetVisibility(true);
  }
 }
 if (StudioGT.Succeeded())
 {
  for (const int32 Side : {-1, 1})
  {
   auto* Lamp = CreateDefaultSubobject<USpotLightComponent>(
    Side < 0 ? TEXT("LeftHeadlamp") : TEXT("RightHeadlamp"));
   Lamp->SetupAttachment(Body);
   Lamp->SetRelativeLocation(FVector(235.f, Side * 73.f, -8.f));
   Lamp->SetRelativeRotation(FRotator(-5.f, Side * 3.f, 0.f));
   Lamp->SetIntensity(5200.f);
   Lamp->SetLightColor(FLinearColor(.82f, .91f, 1.f));
   Lamp->SetAttenuationRadius(2600.f);
   Lamp->SetInnerConeAngle(13.f);
   Lamp->SetOuterConeAngle(28.f);
   Lamp->SetCastShadows(false);
  }
  UE_LOG(LogTemp, Display, TEXT("NeonRacing: GT01 sedan mesh loaded"));
 }
 Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("Chase"));
 Boom->SetupAttachment(Body);
 Boom->TargetArmLength=720;
 Boom->SetRelativeRotation(FRotator(-11,0,0));
 Boom->bEnableCameraLag=true;
 Boom->CameraLagSpeed=8.f;
 Boom->bEnableCameraRotationLag=true;
 Boom->CameraRotationLagSpeed=12.f;
 Boom->CameraLagMaxDistance=120.f;
 Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
 Camera->SetupAttachment(Boom,USpringArmComponent::SocketName);
}
void ANRCar::BeginPlay()
{
 Super::BeginPlay();

 // The current circuit is flat. Keep the kinematic chassis clear of its
 // collision surface while placing the imported tires directly on the pavement.
 FVector GroundedLocation = GetActorLocation();
 GroundedLocation.Z = RoadSurfaceZ + Body->GetScaledBoxExtent().Z + 2.f;
 SetActorLocation(GroundedLocation, false, nullptr, ETeleportType::TeleportPhysics);
 if (const UStaticMesh* Mesh = Visual->GetStaticMesh(); Mesh && !Cabin->IsVisible())
 {
  float TireBottom = Mesh->GetBoundingBox().Min.Z;
  if (bAnimatedWheels)
  {
   constexpr float WheelCenterAboveTread = 37.5f;
   TireBottom = WheelCenterAboveTread + Wheels[0]->GetStaticMesh()->GetBoundingBox().Min.Z;
   for (auto* Wheel : Wheels)
   {
    FVector Location = Wheel->GetRelativeLocation();
    Location.Z = RoadSurfaceZ - GroundedLocation.Z - Wheel->GetStaticMesh()->GetBoundingBox().Min.Z;
    Wheel->SetRelativeLocation(Location);
   }
   UE_LOG(LogTemp, Display, TEXT("GT01: four independent wheel meshes grounded"));
  }
  Visual->SetRelativeLocation(FVector(0, 0, RoadSurfaceZ - GroundedLocation.Z - TireBottom));
  const float TireWorldZ = Visual->GetComponentTransform().TransformPosition(FVector(0, 0, TireBottom)).Z;
  UE_LOG(LogTemp, Display, TEXT("NeonRacing: tire contact Z=%.2f road Z=%.2f"), TireWorldZ, RoadSurfaceZ);
 }

 StartLocation = GetActorLocation();
 StartRotation = GetActorRotation();
 bDriveTest = FParse::Value(FCommandLine::Get(), TEXT("NRDriveReport="), DriveReportPath);
 FParse::Value(FCommandLine::Get(), TEXT("NRDriveSeconds="), DriveTestLimit);
}
void ANRCar::ToggleCamera(){bCloseCamera=!bCloseCamera; Boom->TargetArmLength=bCloseCamera?300:650;}
void ANRCar::BrakeOn(){bBrake=true;}
void ANRCar::BrakeOff(){bBrake=false;}
void ANRCar::TogglePause(){
 if (APlayerController* PC=Cast<APlayerController>(GetController())){
  PC->SetPause(!PC->IsPaused());
 }
}
void ANRCar::Drive(float V){Throttle=V;}
void ANRCar::Steer(float V){Steering=V;}
void ANRCar::ResetCar(){Speed=0; WheelRollDegrees=0; Race.Reset(); SetActorLocationAndRotation(StartLocation,StartRotation,false,nullptr,ETeleportType::TeleportPhysics);}
void ANRCar::SetupPlayerInputComponent(UInputComponent* Input){
 Super::SetupPlayerInputComponent(Input);
 Input->BindAxis("Drive",this,&ANRCar::Drive);
 Input->BindAxis("Steer",this,&ANRCar::Steer);
 Input->BindAction("ResetCar",IE_Pressed,this,&ANRCar::ResetCar);
 Input->BindAction("Camera",IE_Pressed,this,&ANRCar::ToggleCamera);
 Input->BindAction("Brake",IE_Pressed,this,&ANRCar::BrakeOn);
 Input->BindAction("Brake",IE_Released,this,&ANRCar::BrakeOff);
 Input->BindAction("PauseRace",IE_Pressed,this,&ANRCar::TogglePause).bExecuteWhenPaused=true;
}
void ANRCar::Tick(float Dt){
 Super::Tick(Dt);
 if (bDriveTest) UpdateDriveTest(Dt);
 Race.AdvanceTime(Dt);
 const float Input = (bBrake || IsFinished()) ? 0.f : FMath::Clamp(Throttle, -1.f, 1.f);
 const float SpeedRatio = FMath::Clamp(FMath::Abs(Speed)/6500.f, 0.f, 1.f);
 const bool bOpposing = Input * Speed < 0.f;
 const float Acceleration = bOpposing ? 3000.f : 1750.f * (1.f - 0.65f * SpeedRatio);
 Speed = FMath::Clamp(Speed + Input * Acceleration * Dt, -1200.f, 6500.f);
 Speed = FMath::FInterpConstantTo(Speed, 0.f, Dt, 45.f + 360.f * SpeedRatio * SpeedRatio);
 if(bBrake||IsFinished()) Speed=FMath::FInterpConstantTo(Speed,0,Dt,3500);
 if(FMath::IsNearlyZero(Throttle)) Speed=FMath::FInterpConstantTo(Speed,0,Dt,350);
 const float SteeringAuthority = FMath::Lerp(1.f, 0.36f, SpeedRatio);
 const float TurnRate = FMath::Clamp(Steering, -1.f, 1.f) * FMath::Clamp(Speed/800.f,-1.f,1.f) * 65.f * SteeringAuthority;
 AddActorWorldRotation(FRotator(0, TurnRate * Dt, 0));
 Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, FMath::Lerp(82.f, 96.f, SpeedRatio), Dt, 3.f));
 FHitResult Hit;
 const FVector PreviousLocation = GetActorLocation();
 AddActorWorldOffset(GetActorForwardVector()*Speed*Dt,true,&Hit);
 if (bAnimatedWheels)
 {
  constexpr float TireRadiusCm = 37.5f;
  const float Distance = FVector::DotProduct(GetActorLocation() - PreviousLocation, GetActorForwardVector());
  WheelRollDegrees = FMath::UnwindDegrees(WheelRollDegrees - FMath::RadiansToDegrees(Distance / TireRadiusCm));
  for (int32 Index = 0; Index < Wheels.Num(); ++Index)
  {
   const float SteerDegrees = Index < 2 ? Steering * 25.f * SteeringAuthority : 0.f;
   Wheels[Index]->SetRelativeRotation(FRotator(0.f, SteerDegrees, 0.f).Quaternion() *
    FRotator(WheelRollDegrees, 0.f, 0.f).Quaternion());
  }
 }
 if(Hit.bBlockingHit) Speed=0;
 if(!IsFinished() && FVector::DistSquared2D(GetActorLocation(),Gates[Race.Gate])<FMath::Square(900.f)) { Race.Visit(Race.Gate); }
}
void ANRCar::UpdateDriveTest(float DeltaSeconds)
{
 const double Now = FPlatformTime::Seconds();
 DriveTestElapsed += DeltaSeconds;
 if (DriveTestElapsed > 4.f && PreviousFrameTime > 0.0)
 {
  DriveFrameMilliseconds.Add(static_cast<float>((Now - PreviousFrameTime) * 1000.0));
 }
 PreviousFrameTime = Now;

 if (IsFinished() || DriveTestElapsed >= DriveTestLimit)
 {
  DriveFrameMilliseconds.Sort();
  const int32 Frames = DriveFrameMilliseconds.Num();
  const float Median = Frames ? DriveFrameMilliseconds[Frames / 2] : 0.f;
  const float P99 = Frames ? DriveFrameMilliseconds[FMath::Clamp(FMath::CeilToInt(Frames * .99f) - 1, 0, Frames - 1)] : 0.f;
  const FString Result = FString::Printf(
   TEXT("completed=%d laps=%d next_gate=%d simulated_seconds=%.2f frames=%d median_ms=%.3f p99_ms=%.3f\n"),
   IsFinished() ? 1 : 0, GetLap(), GetCheckpoint(), DriveTestElapsed, Frames, Median, P99);
  const bool bSaved = FFileHelper::SaveStringToFile(Result, *DriveReportPath);
  UE_LOG(LogTemp, Display, TEXT("Drive test: %s"), *Result);
  FPlatformMisc::RequestExitWithStatus(false, bSaved ? 0 : 1);
  bDriveTest = false;
  return;
 }

 const FVector Direction = Gates[Race.Gate] - GetActorLocation();
 const float HeadingError = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Direction.Rotation().Yaw);
 Steering = FMath::Clamp(HeadingError / 24.f, -1.f, 1.f);
 const float TargetSpeed = FMath::Lerp(1350.f, 820.f, FMath::Clamp(FMath::Abs(HeadingError) / 60.f, 0.f, 1.f));
 Throttle = FMath::Clamp((TargetSpeed - Speed) / 180.f, -0.6f, 1.f);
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
 auto* AsphaltScan=LoadMat(TEXT("/Game/NeonRacing/Materials/Scans/M_AsphaltScan.M_AsphaltScan"));
 auto* BarrierScan=LoadMat(TEXT("/Game/NeonRacing/Materials/Scans/M_BarrierScan.M_BarrierScan"));
 if (AsphaltScan) Asphalt = AsphaltScan;
 if (AsphaltScan && BarrierScan) UE_LOG(LogTemp, Display, TEXT("NeonRacing: photographic track surfaces loaded"));
 TMap<UMaterialInterface*, TArray<FTransform>> DecorativeBlocks;
 struct FCircuitDetail
 {
  int16 X, Y, Z;
  uint8 Width, Depth, Height, Material;
 };
 static constexpr FCircuitDetail CircuitDetails[] = {
#include "NRCircuitDetails.inl"
 };
 static_assert(UE_ARRAY_COUNT(CircuitDetails) == 10000);
 UMaterialInterface* DetailMaterials[] = {Glass, Metal, Mark, Rose, Cyan};
 const bool bLightweightDetails = FParse::Param(FCommandLine::Get(), TEXT("NRLightweightDetails"));
 for (const FCircuitDetail& Detail : CircuitDetails)
 {
  if (bLightweightDetails && FMath::Abs(static_cast<int32>(Detail.Y)) > 5000) continue;
  const FVector Position(Detail.X, Detail.Y, Detail.Z);
  const FVector Scale(Detail.Width / 100.f, Detail.Depth / 100.f, Detail.Height / 100.f);
  DecorativeBlocks.FindOrAdd(DetailMaterials[Detail.Material]).Emplace(FQuat::Identity, Position, Scale);
 }
 UE_LOG(LogTemp, Display, TEXT("NeonRacing: circuit detail mode %s"), bLightweightDetails ? TEXT("lightweight") : TEXT("full"));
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
 UStaticMesh* TrackBarrier = LoadObject<UStaticMesh>(
  nullptr, TEXT("/Game/NeonRacing/Track/NR_TrackBarrier.NR_TrackBarrier"));
 for (int32 Side : {-1, 1})
 {
  for (int32 Y = 0; Y <= 3000; Y += 300)
  {
   const FVector Position(Side * 8000.f, Y, 0);
   if (!TrackBarrier)
   {
    Block(Position, FVector(.5, 2.8, 1.4), Metal);
    continue;
   }
   if (auto* Barrier = W->SpawnActor<AStaticMeshActor>(Position, FRotator::ZeroRotator))
   {
    auto* Mesh = Barrier->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(TrackBarrier);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    if (auto* Surface = BarrierScan ? BarrierScan : Concrete) Mesh->SetMaterial(0, Surface);
   }
   for (float Offset : {-94.f, 94.f})
   {
    const FVector Plate = Position + FVector(-Side * 14.f, Offset, 40.f);
    Block(Plate, FVector(.04, .25, .15), Metal, false);
    Block(Plate + FVector(-Side * 3.f, 0, 0), FVector(.025, .19, .08), Mark, false);
   }
  }
 }
 if (TrackBarrier)
 {
  UE_LOG(LogTemp, Display, TEXT("NeonRacing: cast-concrete track barriers loaded"));
 }
 for(int I=-10;I<=10;++I){Block(FVector(I*900,4200,350),FVector(5,5,9),Concrete);Block(FVector(I*900,-4200,350),FVector(5,5,9),Concrete);}
 for(const FVector& G:Gates){Block(G+FVector(0,1000,120),FVector(.3,.3,2.4),Cyan,false); Block(G+FVector(0,-1000,120),FVector(.3,.3,2.4),Cyan,false);}

 // Three street profiles share the existing frontage and window coordinates.
 for (const int32 Side : {-1, 1})
 {
  const float StreetY = Side * 5300.f;
  Block(FVector(0, StreetY, -88), FVector(190, 8, .36), Concrete, false);
  Block(FVector(0, StreetY - Side * 400.f, -65), FVector(190, .28, .15), Concrete, false);
  Block(FVector(0, Side * 9900.f, -115), FVector(245, 44, .9), Asphalt, false);

  for (int32 I = -8; I <= 8; ++I)
  {
   const float X = I * 1050.f;
   const float Y = Side * 6200.f;
   const float Height = 1200.f + float((I * I + 7) % 5) * 450.f;
   const float Roof = Height - 70.f;
   const int32 Profile = (I + 9 + (Side > 0 ? 1 : 0)) % 3;
   Block(FVector(X, Y, Height * .5f - 70), FVector(7, 9, Height / 100.f), Glass);
   Block(FVector(X, Y, Roof + 14), FVector(7.25, 9.22, .28), Metal, false);

   // Street-level glazing, masonry piers and a recessed entrance.
   Block(FVector(X, Y - Side * 315.f, 82), FVector(7.5, 4, 3.0), Concrete, false);
   for (const float Panel : {-245.f, -95.f, 95.f, 245.f})
   {
    Block(FVector(X + Panel, Y - Side * 518.f, 84), FVector(1.2, .035, 1.85), Glass, false);
   }
   Block(FVector(X, Y - Side * 520.f, 49), FVector(.85, .06, 2.28), Metal, false);
   Block(FVector(X, Y - Side * 565.f, 196), FVector(4.5, 1.05, .16), Metal, false);
   Block(FVector(X, Y - Side * 617.f, 189), FVector(2.15, .04, .037), I % 3 == 0 ? Rose : Cyan, false);

   if (Profile == 0)
   {
    Block(FVector(X + 90, Y + Side * 90, Roof + 236), FVector(4.7, 5.8, 4.18), Glass, false);
    Block(FVector(X + 135, Y + Side * 115, Roof + 550), FVector(2.5, 3.6, 2.10), Concrete, false);
    Block(FVector(X + 135, Y + Side * 115, Roof + 740), FVector(.11, .11, 1.8), Metal, false);
   }
   else if (Profile == 1)
   {
    for (const float Offset : {-314.f, 314.f})
    {
     Block(FVector(X + Offset, Y - Side * 452.f, Height * .5f - 55), FVector(.29, .36, Height / 100.f), Concrete, false);
    }
    Block(FVector(X, Y, Roof + 78), FVector(5.8, 7.4, 1.0), Metal, false);
   }
   else
   {
    for (const float Z : {355.f, 720.f, 1085.f})
    {
     Block(FVector(X, Y - Side * 446.f, Z), FVector(7.1, .23, .16), Concrete, false);
    }
    Block(FVector(X - 100, Y + Side * 100, Roof + 172), FVector(3.8, 4.8, 2.85), Concrete, false);
   }

   if (I % 2 == 0)
   {
    const float LampY = Side > 0 ? 3920.f : -2700.f;
    Block(FVector(X, LampY, 112), FVector(.12, .12, 3.64), Metal, false);
    Block(FVector(X, LampY - Side * 35, 298), FVector(.23, .82, .08), Metal, false);
    Block(FVector(X, LampY - Side * 59, 293), FVector(.18, .27, .037), Mark, false);
    NRLight(W, FVector(X, LampY - Side * 59, 280), FLinearColor(.87f, .93f, 1.f), 11000, 1550);
   }
  }

  // Set back the tallest structures so nearby storefronts retain their scale.
  for (int32 I = -5; I <= 5; ++I)
  {
   const float X = I * 1910.f + Side * 440.f;
   const float Y = Side * (9150.f + float((I * I) % 3) * 690.f);
   const float Height = 2200.f + float((I * I + I + 6) % 7) * 630.f;
   Block(FVector(X, Y, Height * .5f - 70), FVector(10.5, 12, Height / 100.f), Concrete, false);
   Block(FVector(X + 100, Y - Side * 140, Height - 70 + 190), FVector(7.8, 7.2, 3.8), Glass, false);
   for (float Z = 420; Z < Height - 250; Z += 430)
   {
    Block(FVector(X, Y - Side * 603.f, Z), FVector(8.3, .10, .72), Glass, false);
   }
   Block(FVector(X + 100, Y - Side * 140, Height + 323), FVector(7.85, 7.25, .25), Metal, false);
  }
 }
 UE_LOG(LogTemp, Display, TEXT("NeonRacing: district street frontage and second-row skyline loaded"));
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

 // NR_REALISTIC_WORLD_V1: scene-only additions; race route and collision stay unchanged.
 auto* ShapeMaterial = LoadMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 auto Tint = [&](const FLinearColor& Color, UMaterialInterface* Fallback) -> UMaterialInterface*
 {
  if (!ShapeMaterial) return Fallback;
  auto* Material = UMaterialInstanceDynamic::Create(ShapeMaterial, this);
  if (!Material) return Fallback;
  Material->SetVectorParameterValue(TEXT("Color"), Color);
  return Material;
 };
 auto* Grass = Tint(FLinearColor(.075f,.115f,.041f), Concrete);
 auto* Soil = Tint(FLinearColor(.12f,.083f,.049f), Concrete);
 auto* Bark = Tint(FLinearColor(.115f,.069f,.035f), Concrete);
 auto* LeafDark = Tint(FLinearColor(.025f,.10f,.028f), Concrete);
 auto* LeafLight = Tint(FLinearColor(.075f,.20f,.043f), Concrete);
 auto* Brick = Tint(FLinearColor(.29f,.15f,.085f), Concrete);
 auto* Stone = Tint(FLinearColor(.37f,.34f,.29f), Concrete);
 auto* Yellow = Tint(FLinearColor(.72f,.48f,.035f), Mark);
 auto* Rubber = LoadMat(TEXT("/Game/NeonRacing/Materials/M_GT_Tire_Rubber.M_GT_Tire_Rubber"));
 if (!Rubber) Rubber = Metal;
 Block(FVector(0,0,-133), FVector(440,360,1.2), Grass, false);
 for (int32 Side : {-1,1})
 {
  const float Y = Side > 0 ? 4770.f : -3300.f;
  Block(FVector(0,Y,-61), FVector(200,5.8,.16), Stone,false);
  for (int32 X=-9600; X<=9600; X+=400)
  {
   Block(FVector(X,Y,-51), FVector(.035,5.72,.025), Concrete,false);
   Block(FVector(X,Y-Side*295,-45), FVector(3.9,.25,.32), Stone,false);
   if ((X/400)%3==0)
   {
    Block(FVector(X,Y-Side*322,-67), FVector(.72,.48,.035), Metal,false);
    for (int32 Slat=-3; Slat<=3; ++Slat)
     Block(FVector(X+Slat*9,Y-Side*322,-64),FVector(.025,.42,.02),Rubber,false);
   }
  }
  Block(FVector(0,Side*14500,-71), FVector(400,13,.045), Asphalt,false);
  for(int32 X=-19500; X<=19500; X+=600)
  {
   Block(FVector(X,Side*14500,-67),FVector(2.5,.12,.025),Yellow,false);
   for(float Edge : {-570.f,570.f})
    Block(FVector(X,Side*14500+Edge,-67),FVector(5.98,.10,.025),Mark,false);
  }
  for(int32 X : {-9500,9500})
   for(int32 Stripe=-4; Stripe<=4; ++Stripe)
    Block(FVector(X+Stripe*48,Y-Side*530,-65),FVector(.28,2.9,.025),Mark,false);
 }
 for(int32 Side : {-1,1})
  for(int32 I=0; I<15; ++I)
  {
   const float X=Side*(5050.f+I*82.f);
   const float Y=1500.f+FMath::Sin(I*.24f)*460.f;
   Block(FVector(X,Y,-69.4f),FVector(.65,.08,.008),Rubber,false);
  }
 FRandomStream CityRandom(7319);
 for(int32 Side : {-1,1})
  for(int32 I=-9; I<=9; ++I)
  {
   const float X=I*2120.f+CityRandom.FRandRange(-260.f,260.f);
   const float Y=Side*CityRandom.FRandRange(11800.f,12800.f);
   const float Height=CityRandom.FRandRange(900.f,4100.f);
   const float Width=CityRandom.FRandRange(700.f,1450.f);
   auto* Facade=(I%3==0)?Brick:Stone;
   Block(FVector(X,Y,Height*.5f-70),FVector(Width/100,9,Height/100),Facade,false);
   for(float Z=270; Z<Height-80; Z+=315)
    for(float Offset=-Width*.36f; Offset<=Width*.36f; Offset+=180)
     Block(FVector(X+Offset,Y-Side*451,Z),FVector(1.0,.035,1.5),Glass,false);
   Block(FVector(X,Y,Height-45),FVector(Width/100+.15,9.15,.4),Concrete,false);
   Block(FVector(X+Width*.18f,Y,Height+65),FVector(2.3,2.8,1.6),Metal,false);
  }
 if (auto* Landscape = W->SpawnActor<AActor>())
 {
  auto* Root = NewObject<USceneComponent>(Landscape);
  Landscape->SetRootComponent(Root);
  Landscape->AddInstanceComponent(Root);
  Root->RegisterComponent();
  auto Batch = [&](UStaticMesh* Shape, UMaterialInterface* Mat) -> UInstancedStaticMeshComponent*
  {
   if (!Shape) return nullptr;
   auto* Mesh = NewObject<UInstancedStaticMeshComponent>(Landscape);
   Landscape->AddInstanceComponent(Mesh);
   Mesh->SetupAttachment(Root);
   Mesh->SetStaticMesh(Shape);
   Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Mesh->SetCanEverAffectNavigation(false);
   if (Mat) Mesh->SetMaterial(0,Mat);
   Mesh->RegisterComponent();
   return Mesh;
  };
  auto* Cylinder = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  auto* Sphere = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  auto* Trunks=Batch(Cylinder,Bark);
  auto* Dark=Batch(Sphere,LeafDark);
  auto* Light=Batch(Sphere,LeafLight);
  auto AddTreePart=[](UInstancedStaticMeshComponent* Mesh,FVector P,FVector S)
  { if(Mesh) Mesh->AddInstance(FTransform(FQuat::Identity,P,S)); };
  for(int32 Side : {-1,1})
   for(int32 I=-10; I<=10; ++I)
   {
    const float X=I*890.f+CityRandom.FRandRange(-110.f,110.f);
    const float Y=Side>0?4770.f:-3300.f;
    const float H=CityRandom.FRandRange(220.f,340.f);
    Block(FVector(X,Y,-44),FVector(1.75,1.75,.14),Stone,false);
    Block(FVector(X,Y,-34),FVector(1.45,1.45,.10),Soil,false);
    AddTreePart(Trunks,FVector(X,Y,-29+H*.5f),FVector(.23,.23,H/100));
    const float Crown=CityRandom.FRandRange(1.6f,2.2f);
    AddTreePart(Dark,FVector(X,Y,H-10),FVector(Crown,Crown,Crown*1.2f));
    for(int32 J=0;J<5;++J)
    {
     const float Angle=J*2.f*PI/5.f;
     AddTreePart(J%2?Dark:Light,FVector(X+FMath::Cos(Angle)*75,Y+FMath::Sin(Angle)*75,H+CityRandom.FRandRange(-20.f,60.f)),FVector(1.38,1.45,1.6));
    }
   }
  UE_LOG(LogTemp,Display,TEXT("NeonRacing: realistic city foundation, sidewalks, street trees and distant skyline generated"));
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
 if(Fog){auto* F=Fog->GetComponent(); F->SetFogDensity(.009f); F->SetFogHeightFalloff(.18f);}
 auto* PP=W->SpawnActor<APostProcessVolume>();
 if(PP){PP->bUnbound=true; auto& S=PP->Settings; S.bOverride_BloomIntensity=true; S.BloomIntensity=.27f; S.bOverride_VignetteIntensity=true; S.VignetteIntensity=.10f; S.bOverride_AutoExposureBias=true; S.AutoExposureBias=.05f;}

 auto* Sun=W->SpawnActor<ADirectionalLight>(FVector(0,0,3000),FRotator(-34,35,0));
 if(Sun){Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable); Sun->GetLightComponent()->SetIntensity(6.f); Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f,.89f,.76f)); if(auto* Directional=Cast<UDirectionalLightComponent>(Sun->GetLightComponent())) Directional->SetAtmosphereSunLight(true);}
 if(auto* Atmosphere=W->SpawnActor<AActor>()){ auto* Component=NewObject<USkyAtmosphereComponent>(Atmosphere); Atmosphere->SetRootComponent(Component); Atmosphere->AddInstanceComponent(Component); Component->RegisterComponent(); }
 auto* Sky=W->SpawnActor<ASkyLight>(); if(Sky){Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable); Sky->GetLightComponent()->SetIntensity(1.f); Sky->GetLightComponent()->RecaptureSky();}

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
 const float W=Canvas->ClipX, H=Canvas->ClipY;
 const FLinearColor Accent(.10f,.85f,1.f,1.f);
 const FLinearColor Panel(.015f,.025f,.045f,.86f);
 const FLinearColor Muted(.65f,.76f,.85f,1.f);
 DrawRect(Panel,28,28,290,105);
 DrawRect(Accent,28,28,4,105);
 DrawText(TEXT("NEONRACING / CIRCUIT"),Accent,46,40,Font,1.4f);
 DrawText(FString::Printf(TEXT("LAP  %02d / 03"),FMath::Min(Car->GetLap()+1,3)),FLinearColor::White,46,68,Font,1.9f);
 DrawText(FString::Printf(TEXT("CHECKPOINT %d / 4     %06.2f s"),Car->GetCheckpoint()+1,Car->GetRaceTime()),Muted,46,106,Font,1.0f);
 const float X=W-280,Y=H-175;
 DrawRect(Panel,X,Y,250,140);
 DrawRect(Accent,X,Y,250,3);
 DrawText(FString::Printf(TEXT("%03.0f"),Car->GetSpeedKmh()),FLinearColor::White,X+18,Y+12,Font,4.6f);
 DrawText(TEXT("KM/H"),Muted,X+165,Y+80,Font,1.3f);
 const FVector Position = Car->GetActorLocation();
 const float MapX = W-280.f, MapY = 28.f;
 DrawRect(Panel,MapX,MapY,250,104);
 DrawText(TEXT("CIRCUIT MAP"),Muted,MapX+12,MapY+7,Font,1.f);
 const float L=MapX+22.f, T=MapY+34.f, MW=206.f, MH=50.f;
 const FLinearColor Road(.25f,.36f,.45f,1.f);
 DrawRect(Road,L,T,MW,4.f); DrawRect(Road,L,T+MH,MW,4.f);
 DrawRect(Road,L,T,4.f,MH); DrawRect(Road,L+MW-4.f,T,4.f,MH);
 const float PX=L+FMath::Clamp((Position.X+6500.f)/13000.f,0.f,1.f)*MW;
 const float PY=T+FMath::Clamp(Position.Y/3000.f,0.f,1.f)*MH;
 DrawRect(Accent,PX-3.f,PY-3.f,7.f,7.f);
 DrawRect(FLinearColor(.15f,.20f,.26f,1.f),X+18,Y+112,214,6);
 DrawRect(Accent,X+18,Y+112,214*FMath::Clamp(Car->GetSpeedKmh()/234.f,0.f,1.f),6);
 DrawText(TEXT("W/S  DRIVE     A/D  STEER     SPACE  BRAKE     C  CAMERA     R  RESTART"),Muted,32,H-43,Font,1.1f);
 if (PlayerOwner && PlayerOwner->IsPaused()){
  DrawRect(Panel,W*.5f-220,H*.5f-80,440,160);
  DrawRect(Accent,W*.5f-220,H*.5f-80,440,4);
  DrawText(TEXT("RACE PAUSED"),Accent,W*.5f-155,H*.5f-55,Font,2.8f);
  DrawText(TEXT("ESC / START TO RESUME"),FLinearColor::White,W*.5f-155,H*.5f+12,Font,1.4f);
 } else if(Car->IsFinished()){
  DrawRect(Panel,W*.5f-220,H*.5f-80,440,160);
  DrawRect(Accent,W*.5f-220,H*.5f-80,440,4);
  DrawText(TEXT("RACE COMPLETE"),Accent,W*.5f-165,H*.5f-58,Font,2.8f);
  DrawText(FString::Printf(TEXT("FINAL TIME    %.2f s"),Car->GetRaceTime()),FLinearColor::White,W*.5f-165,H*.5f,Font,1.8f);
  DrawText(TEXT("PRESS R TO RACE AGAIN"),Muted,W*.5f-165,H*.5f+40,Font,1.2f);
 }
}
