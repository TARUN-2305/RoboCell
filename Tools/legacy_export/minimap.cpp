#include "../../legacy/src/ui/Hud.cpp"
#include <fstream>

int main(int argc,char** argv) {
    if (argc!=2) return 1;
    std::ofstream file(argv[1]);
    file << "half,cx,cz,clip,line,in,cut,out\n";
    for(float half:{6.5f,3.f,1.5f}) for(float offset:{0.f,1.5f})
        for(int clip:{0,1}) for(int line:{0,1}) {
            resetWorld(g);
            g.mmHalf=half; g.mmCx=offset; g.mmCz=-offset;
            g.set.clipAlgo=clip; g.set.lineAlgo=line;
            buildMiniMap();
            file << half << ',' << offset << ',' << -offset << ',' << clip << ',' << line << ','
                 << g_clip.accepted << ',' << g_clip.cut << ',' << g_clip.rejected << '\n';
        }
    return file.good()?0:1;
}
