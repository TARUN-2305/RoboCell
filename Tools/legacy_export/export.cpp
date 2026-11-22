#include "Simulation.h"
#include "raster/Clip2D.h"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <random>
#include <iostream>
using Json = nlohmann::json;

static Json point(Vec3 v) { return {v.x, v.y, v.z}; }
static Json pixels(const Canvas& canvas) {
    Json result = Json::array();
    for (int y = 0; y < canvas.height(); ++y)
        for (int x = 0; x < canvas.width(); ++x)
            if (canvas.get(x,y) == rgb(255,255,255)) result.push_back({x,y});
    return result;
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    Json data;
    std::mt19937 rng(373);
    auto unit = [&]() { return float(rng() >> 8) / 16777216.0f; };
    ArmState arm;
    for (int i = 0; i < 350; ++i) {
        float joints[J_COUNT];
        for (int j = 0; j < J_COUNT; ++j)
            joints[j] = JOINT_MIN[j] + (JOINT_MAX[j]-JOINT_MIN[j]) * (i==0 ? 0.f : i==1 ? 1.f : unit());
        auto pose = computeFK(arm,joints);
        if (i < 64) {
            Json frames = Json::array(), locals = Json::array();
            for (int j=0; j<5; ++j) { frames.push_back(pose.frame[j].m); locals.push_back(pose.local[j].m); }
            data["fk"].push_back({{"joints",joints},{"tip",point(pose.tip)},{"world",frames},{"local",locals}});
        }
        auto target = pose.tip;
        if (i%10==0) target.x += 12;
        for (bool up : {false,true}) {
            float solution[J_COUNT];
            auto status = solveIK(arm,target,pose.pitch,up,solution);
            Json row = {{"target",point(target)},{"pitch",pose.pitch},{"up",up},{"status",int(status)},{"opening",arm.theta[J_GRIPPER]}};
            if (status==IK_OK) row["solution"]=solution;
            data["ik"].push_back(row);
        }
    }
    const int ends[][2]={{52,37},{37,52},{27,52},{12,37},{12,27},{27,12},{37,12},{52,27},{10,7}};
    for (const auto& end : ends) {
        int x = end[0]==10 ? 2 : 32, y = end[0]==10 ? 3 : 32;
        Canvas canvas(64,64);
        auto white=rgb(255,255,255);
        lineDDA(canvas,x,y,end[0],end[1],white);
        Json row={{"start",{x,y}},{"end",end},{"dda",pixels(canvas)}};
        canvas.clear(rgb(0,0,0));
        lineBresenham(canvas,x,y,end[0],end[1],white);
        row["bresenham"]=pixels(canvas);
        data["lines"].push_back(row);
    }
    Canvas circle(64,64);
    circleMidpoint(circle,32,32,20,rgb(255,255,255));
    data["circle"]={{"centre",{32,32}},{"radius",20},{"pixels",pixels(circle)}};
    Rect2 rect{0,0,10,10};
    data["clipWindow"]={0,0,10,10};
    for (int i=0; i<128; ++i) {
        float x=30*unit()-10,y=30*unit()-10,u=30*unit()-10,v=30*unit()-10;
        Json row={{"input",{x,y,u,v}}};
        float a=x,b=y,c=u,d=v;
        if (clipCohenSutherland(a,b,c,d,rect)) row["cs"]={a,b,c,d}; else row["cs"]=nullptr;
        if (clipLiangBarsky(x,y,u,v,rect)) row["lb"]={x,y,u,v}; else row["lb"]=nullptr;
        data["segments"].push_back(row);
        std::vector<Pt2> tri={{a,b},{c,d},{5,5}};
        if (i==0) tri={{5,5},{15,5},{5,15}};
        Json poly={{"input",Json::array()},{"output",Json::array()}};
        for (auto p:tri) poly["input"].push_back({p.x,p.y});
        for (auto p:clipSutherlandHodgman(tri,rect)) poly["output"].push_back({p.x,p.y});
        data["polygons"].push_back(poly);
        Vec3 start{4*unit()-2,4*unit()-2,4*unit()-2}, end{4*unit()-2,4*unit()-2,4*unit()-2};
        AABB box{{0,0,0},{unit(),unit(),unit()}};
        float radius=unit();
        data["collision"].push_back({{"start",point(start)},{"end",point(end)},{"half",point(box.h)},{"centre",point(box.c)},{"radius",radius},{"distance",distSegmentAABB(start,end,box)},{"hit",capsuleVsAABB({start,end,radius},box)}});
    }
    ForceState force;
    for (int i=0;i<100;++i) {
        float y=i<50 ? -0.12f*i/49 : 0;
        updateForce(force,y,0);
        data["force"].push_back({{"tipY",y},{"surfaceY",0},{"raw",force.raw},{"smooth",force.smooth}});
    }
    resetWorld(g);
    behaviourStart(g);
    int tick=0;
    do {
        updateSimulation(g,1.f/60);
        ++tick;
        if (tick%10==0 || !g.fsm.running)
            data["fsm"].push_back({{"tick",tick},{"state",g.fsm.state},{"joints",g.arm.theta}});
    } while (g.fsm.running && tick<14400);
    if (g.fsm.state!=FSM_DONE || g.parts.size()!=9) return 1;
    for (const auto& bin:g.bins) if (bin.count!=3) return 1;
    data["legacyCommit"]="9ed27c009a46f647a1be83a8af4efafbdad299ba";
    std::ofstream out(argv[1]);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out << data.dump() << '\n';
    out.close();
    std::cout << "Completed nine-part trace at tick " << tick << '\n';
}
