#pragma once
#include "CoreMinimal.h"

// Small deterministic domain model, independent of actor lifetime and rendering.
struct FNRRaceProgress {
 static constexpr int32 GateCount=4;
 static constexpr int32 LapCount=3;
 int32 Gate=0;
 int32 Lap=0;
 float Elapsed=0.f;
 bool IsFinished() const { return Lap>=LapCount; }
 void Reset(){ Gate=0; Lap=0; Elapsed=0.f; }
 void AdvanceTime(float Dt){ if(!IsFinished()&&FMath::IsFinite(Dt)&&Dt>0.f) Elapsed+=Dt; }
 bool Visit(int32 GateIndex){
  if(IsFinished()||GateIndex!=Gate) return false;
  if(++Gate==GateCount){Gate=0;++Lap;}
  return true;
 }
};
