#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "RoboCell/Frames.h"
#include "RoboCell/Simulation.h"
#include "RoboCell/raster/Clip2D.h"

namespace RoboCell {
namespace {
using Values = TArray<TSharedPtr<FJsonValue>>;
float number(const Values& a, int index) { return static_cast<float>(a[index]->AsNumber()); }
Vec3 vector(const Values& a) { return {number(a,0),number(a,1),number(a,2)}; }
bool near(float actual, float expected) { return std::abs(actual-expected)<=1.e-6f; }
bool near(Vec3 a, Vec3 b) { return near(a.x,b.x) && near(a.y,b.y) && near(a.z,b.z); }
bool jointsMatch(const float* joints,const Values& expected) {
    for (int j=0;j<J_COUNT;++j) {
        float difference=joints[j]-number(expected,j);
        if (!near(j==J_GRIPPER ? difference : deg2rad(difference),0)) return false;
    }
    return true;
}
bool pixelsMatch(const Canvas& c,const Values& pixels) {
    int index=0;
    for (int y=0;y<c.height();++y) for (int x=0;x<c.width();++x) {
        if (c.get(x,y)!=rgb(255,255,255)) continue;
        if (!pixels.IsValidIndex(index)) return false;
        const auto& xy=pixels[index++]->AsArray();
        if (number(xy,0)!=x || number(xy,1)!=y) return false;
    }
    return index==pixels.Num();
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClassicGolden, "RoboCell.Parity.ClassicFixtures",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FClassicGolden::RunTest(const FString&) {
    FString source;
    TSharedPtr<FJsonObject> root;
    if (!FFileHelper::LoadFileToString(source,*(FPaths::ProjectContentDir()/TEXT("RoboCell/Tests/golden/classic.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(source),root)) {
        AddError(TEXT("Could not load the Classic fixtures"));
        return false;
    }
    auto cases=[&](const TCHAR* field,int expected,auto compareRow) {
        auto& rows=root->GetArrayField(field);
        TestEqual(field,rows.Num(),expected);
        for (int i=0;i<rows.Num();++i) {
            if (!compareRow(*rows[i]->AsObject())) {
                AddError(FString::Printf(TEXT("%s row %d differs from upstream"),field,i));
                break;
            }
        }
    };
    ArmState arm;
    Frames frames;
    cases(TEXT("fk"),64,[&](const FJsonObject& r){
        float joints[J_COUNT];
        for(int j=0;j<J_COUNT;++j) joints[j]=number(r.GetArrayField(TEXT("joints")),j);
        auto pose=computeFK(arm,joints);
        auto tip=vector(r.GetArrayField(TEXT("tip")));
        if (!near(pose.tip,tip) || !near(frames.fromPosition(frames.position(tip)),tip)) return false;
        for (int j=0;j<5;++j) {
            const auto& world=r.GetArrayField(TEXT("world"))[j]->AsArray();
            const auto& local=r.GetArrayField(TEXT("local"))[j]->AsArray();
            for(int k=0;k<16;++k)
                if(!near(pose.frame[j].m[k],number(world,k)) || !near(pose.local[j].m[k],number(local,k))) return false;
            auto converted=frames.transform(pose.frame[j]);
            for (Vec3 axis : {Vec3(1,0,0),Vec3(0,1,0),Vec3(0,0,1)}) {
                if (!near(converted.transformDir(frames.direction(axis)),frames.direction(pose.frame[j].transformDir(axis)))) return false;
            }
            if (!near(frames.fromPosition(converted.translation()),vector({world[12],world[13],world[14]}))) return false;
        }
        return true;
    });
    cases(TEXT("ik"),700,[&](const FJsonObject& r){
        float solved[J_COUNT];
        arm.theta[J_GRIPPER]=r.GetNumberField(TEXT("opening"));
        auto status=solveIK(arm,vector(r.GetArrayField(TEXT("target"))),r.GetNumberField(TEXT("pitch")),r.GetBoolField(TEXT("up")),solved);
        return status==int(r.GetNumberField(TEXT("status"))) && (status!=IK_OK || jointsMatch(solved,r.GetArrayField(TEXT("solution"))));
    });
    cases(TEXT("lines"),9,[&](const FJsonObject& r){
        const auto& a=r.GetArrayField(TEXT("start")); const auto& b=r.GetArrayField(TEXT("end"));
        Canvas c(64,64);
        lineDDA(c,number(a,0),number(a,1),number(b,0),number(b,1),rgb(255,255,255));
        if (!pixelsMatch(c,r.GetArrayField(TEXT("dda")))) return false;
        c.clear(rgb(0,0,0));
        lineBresenham(c,number(a,0),number(a,1),number(b,0),number(b,1),rgb(255,255,255));
        return pixelsMatch(c,r.GetArrayField(TEXT("bresenham")));
    });
    auto circle=root->GetObjectField(TEXT("circle"));
    Canvas canvas(64,64);
    circleMidpoint(canvas,32,32,20,rgb(255,255,255));
    TestTrue(TEXT("Circle pixels"),pixelsMatch(canvas,circle->GetArrayField(TEXT("pixels"))));
    Rect2 rect{0,0,10,10};
    cases(TEXT("segments"),128,[&](const FJsonObject& r){
        for(bool cs : {true,false}) {
            const auto& v=r.GetArrayField(TEXT("input"));
            float a=number(v,0),b=number(v,1),c=number(v,2),d=number(v,3);
            bool ok=cs ? clipCohenSutherland(a,b,c,d,rect) : clipLiangBarsky(a,b,c,d,rect);
            auto expected=r.TryGetField(cs ? TEXT("cs") : TEXT("lb"));
            if(ok==expected->IsNull()) return false;
            if(ok) {
                auto& e=expected->AsArray();
                if (!near(a,number(e,0)) || !near(b,number(e,1)) || !near(c,number(e,2)) || !near(d,number(e,3))) return false;
            }
        }
        return true;
    });
    cases(TEXT("polygons"),128,[&](const FJsonObject& r){
        std::vector<Pt2> points;
        for(auto& p:r.GetArrayField(TEXT("input"))) points.push_back({number(p->AsArray(),0),number(p->AsArray(),1)});
        auto clipped=clipSutherlandHodgman(points,rect);
        auto& expected=r.GetArrayField(TEXT("output"));
        if(clipped.size()!=size_t(expected.Num())) return false;
        for(int i=0;i<expected.Num();++i) {
            auto& p=expected[i]->AsArray();
            if(!near(clipped[i].x,number(p,0)) || !near(clipped[i].y,number(p,1))) return false;
        }
        return true;
    });
    cases(TEXT("collision"),128,[&](const FJsonObject& r){
        AABB box{vector(r.GetArrayField(TEXT("centre"))),vector(r.GetArrayField(TEXT("half")))};
        Capsule cap{vector(r.GetArrayField(TEXT("start"))),vector(r.GetArrayField(TEXT("end"))),float(r.GetNumberField(TEXT("radius")))};
        return near(distSegmentAABB(cap.a,cap.b,box),r.GetNumberField(TEXT("distance"))) && capsuleVsAABB(cap,box)==r.GetBoolField(TEXT("hit"));
    });
    ForceState force;
    cases(TEXT("force"),100,[&](const FJsonObject& r){
        updateForce(force,r.GetNumberField(TEXT("tipY")),r.GetNumberField(TEXT("surfaceY")));
        return near(force.raw,r.GetNumberField(TEXT("raw"))) && near(force.smooth,r.GetNumberField(TEXT("smooth")));
    });
    App app;
    resetWorld(app);
    behaviourStart(app);
    int tick=0;
    cases(TEXT("fsm"),268,[&](const FJsonObject& r){
        while(tick<int(r.GetNumberField(TEXT("tick")))) { updateSimulation(app,1.f/60); ++tick; }
        return app.fsm.state==int(r.GetNumberField(TEXT("state"))) && jointsMatch(app.arm.theta,r.GetArrayField(TEXT("joints")));
    });
    return !HasAnyErrors();
}
}
#endif

