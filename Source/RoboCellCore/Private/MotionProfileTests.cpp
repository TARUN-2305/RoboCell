#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCell/arm/MotionProfile.h"
#include <cmath>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellMotionProfiles,"RoboCell.Core.Enhanced.MotionProfiles",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellMotionProfiles::RunTest(const FString&) {
    using namespace RoboCell;
    for (auto profile:{MotionProfile::Smoothstep,MotionProfile::Trapezoidal,MotionProfile::SCurve}) {
        for (float travel:{2.f,90.f,300.f}) {
            const auto plan=planProfile(profile,travel,120,400,.1f);
            constexpr int samples=256;
            const double dt=plan.duration/samples;
            double last=0,previousVelocity=0,peakVelocity=0,peakAcceleration=0;
            for (int i=1;i<=samples;++i) {
                const double position=travel*profilePosition(profile,float(i)/samples);
                const double velocity=(position-last)/dt;
                peakVelocity=FMath::Max(peakVelocity,velocity);
                peakAcceleration=FMath::Max(peakAcceleration,std::abs(velocity-previousVelocity)/dt);
                TestTrue(TEXT("Monotonic travel"),position+1.e-4>=last);
                previousVelocity=velocity;
                last=position;
            }
            TestTrue(TEXT("Arrives at goal"),std::abs(last-travel)<1.e-4);
            TestTrue(TEXT("Measured velocity within cap"),peakVelocity<120.05);
            TestTrue(TEXT("Measured acceleration within cap"),peakAcceleration<400.5);
            TestTrue(TEXT("Peak velocity reported"),std::abs(peakVelocity-plan.peakVelocity)<.5);
        }
    }
    return !HasAnyErrors();
}
#endif
