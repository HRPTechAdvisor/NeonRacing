#include "../NRRaceProgress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRRaceSequenceTest,"NeonRacing.Race.Sequence",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNRRaceSequenceTest::RunTest(const FString& Parameters){
 FNRRaceProgress R;
 TestFalse(TEXT("Reject skipped checkpoint"),R.Visit(1));
 for(int32 L=0;L<3;++L){
  for(int32 G=0;G<4;++G) TestTrue(TEXT("Accept next gate"),R.Visit(G));
  TestEqual(TEXT("Lap count"),R.Lap,L+1);
 }
 TestTrue(TEXT("Race complete"),R.IsFinished());
 TestFalse(TEXT("Reject further progress"),R.Visit(0));
 R.Reset();
 TestFalse(TEXT("Reset finish state"),R.IsFinished());
 TestEqual(TEXT("Reset gate"),R.Gate,0);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRRaceClockTest,"NeonRacing.Race.Clock",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNRRaceClockTest::RunTest(const FString& Parameters){
 FNRRaceProgress R;
 R.AdvanceTime(1.f); R.AdvanceTime(-1.f);
 TestEqual(TEXT("Ignore negative time"),R.Elapsed,1.f);
 for(int32 L=0;L<3;++L)for(int32 G=0;G<4;++G)R.Visit(G);
 R.AdvanceTime(5.f);
 TestEqual(TEXT("Clock freezes at finish"),R.Elapsed,1.f);
 R.Reset();
 TestEqual(TEXT("Reset clock"),R.Elapsed,0.f);
 return true;
}
#endif
