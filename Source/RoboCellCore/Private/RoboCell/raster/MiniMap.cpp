#include "RoboCell/raster/MiniMap.h"
#include "RoboCell/raster/Clip2D.h"
#include "RoboCell/Simulation.h"
#include <algorithm>

namespace RoboCell {
namespace {
constexpr int INSET=18;
const Pixel BG=rgb(24,27,33);
const Vec3 palette[]={{.90f,.18f,.18f},{.15f,.75f,.30f},{.20f,.45f,.95f}};
struct MapRenderer {
    const App& g;
    Canvas& canvas;
    ClipStats counts;
    Rect2 worldWindow() {
        return {g.mmCx - g.mmHalf, -g.mmCz - g.mmHalf, g.mmCx + g.mmHalf, -g.mmCz + g.mmHalf};
    }
    Rect2 viewportRect() { return {0, 0, (float)MapSize - 1, (float)MapSize - 1}; }
    Rect2 clipRect() {
        return {(float)INSET, (float)INSET, (float)(MapSize - 1 - INSET), (float)(MapSize - 1 - INSET)};
    }
    Pt2 toMap(float wx, float wz) {
        return windowToViewport({wx, -wz}, worldWindow(), viewportRect());
    }
    float worldToPixels(float d) { return d * (MapSize - 1) / (2 * g.mmHalf); }

    void rasterLine(int x0, int y0, int x1, int y1, Pixel c) {
        if (g.set.lineAlgo == 0) lineBresenham(canvas, x0, y0, x1, y1, c);
        else lineDDA(canvas, x0, y0, x1, y1, c);
    }

    // Draw a map-space segment: dim unclipped copy, then the clipped part in colour.
    void clippedLine(Pt2 a, Pt2 b, Pixel c, bool ghost = true) {
        if (ghost) rasterLine((int)std::lround(a.x), (int)std::lround(a.y), (int)std::lround(b.x),
                              (int)std::lround(b.y), rgb(c.r / 4 + 20, c.g / 4 + 20, c.b / 4 + 24));
        float x0 = a.x, y0 = a.y, x1 = b.x, y1 = b.y;
        bool ok = g.set.clipAlgo == 0 ? clipCohenSutherland(x0, y0, x1, y1, clipRect())
                                      : clipLiangBarsky(x0, y0, x1, y1, clipRect());
        if (!ok) { counts.rejected++; return; }
        bool changed = std::fabs(x0 - a.x) + std::fabs(y0 - a.y) + std::fabs(x1 - b.x) + std::fabs(y1 - b.y) > 0.01f;
        if (changed) counts.cut++; else counts.accepted++;
        rasterLine((int)std::lround(x0), (int)std::lround(y0), (int)std::lround(x1), (int)std::lround(y1), c);
    }

    void worldRectOutline(float x0, float z0, float x1, float z1, Pixel c) {
        Pt2 p0 = toMap(x0, z0), p1 = toMap(x1, z0), p2 = toMap(x1, z1), p3 = toMap(x0, z1);
        clippedLine(p0, p1, c); clippedLine(p1, p2, c); clippedLine(p2, p3, c); clippedLine(p3, p0, c);
    }

    // Outline + boundary fill, only if the whole rectangle is inside the clip window
    // (otherwise the fill could leak out through a clipped-away edge).
    void filledWorldRect(float x0, float z0, float x1, float z1, Pixel edge, Pixel fill) {
        worldRectOutline(x0, z0, x1, z1, edge);
        Pt2 a = toMap(x0, z0), b = toMap(x1, z1);
        Rect2 cr = clipRect();
        float minx = std::fmin(a.x, b.x), maxx = std::fmax(a.x, b.x);
        float miny = std::fmin(a.y, b.y), maxy = std::fmax(a.y, b.y);
        if (minx > cr.xmin && maxx < cr.xmax && miny > cr.ymin && maxy < cr.ymax && maxx - minx > 2 && maxy - miny > 2) {
            IRect area{(int)cr.xmin, (int)cr.ymin, (int)cr.xmax, (int)cr.ymax};
            boundaryFill4(canvas, (int)std::lround((minx + maxx) / 2), (int)std::lround((miny + maxy) / 2),
                          fill, edge, area);
        }
    }

    void buildMiniMap() {
        counts = ClipStats();
        canvas.clear(BG);
        Rect2 cr = clipRect();
        IRect area{(int)cr.xmin + 1, (int)cr.ymin + 1, (int)cr.xmax - 1, (int)cr.ymax - 1};

        // 1. table outline
        worldRectOutline(-TABLE_HALF, -TABLE_HALF, TABLE_HALF, TABLE_HALF, rgb(150, 155, 165));

        // 2. reach envelope rings (midpoint circle): inner |L1-L2| and outer L1+L2
        Pt2 base = toMap(0, 0);
        int bx = (int)std::lround(base.x), by = (int)std::lround(base.y);
        float rIn = std::fabs(g.arm.L1 - g.arm.L2), rOut = g.arm.L1 + g.arm.L2;
        Pixel ring = rgb(70, 200, 110);
        circleMidpoint(canvas, bx, by, (int)std::lround(worldToPixels(rOut)), ring);
        circleMidpoint(canvas, bx, by, std::max(2, (int)std::lround(worldToPixels(rIn))), ring);

        // 3. obstacles and bins: outline + boundary fill
        for (const AABB& o : g.obstacles)
            filledWorldRect(o.c.x - o.h.x, o.c.z - o.h.z, o.c.x + o.h.x, o.c.z + o.h.z,
                            rgb(200, 130, 70), rgb(120, 75, 40));
        for (const Bin& b : g.bins) {
            const Vec3& pc = palette[b.colorIndex];
            Pixel edge = rgb((int)(pc.x * 255), (int)(pc.y * 255), (int)(pc.z * 255));
            filledWorldRect(b.pos.x - 0.42f, b.pos.z - 0.42f, b.pos.x + 0.42f, b.pos.z + 0.42f,
                            edge, rgb(edge.r / 3, edge.g / 3, edge.b / 3));
        }

        // 4. flood fill the reachable annulus (seed between the two rings, on background)
        int rMid = (int)std::lround(worldToPixels((rIn + rOut) / 2));
        for (int k = 0; k < 16; ++k) {
            float ang = 2 * PI_F * k / 16;
            int sx = bx + (int)(rMid * std::cos(ang)), sy = by + (int)(rMid * std::sin(ang));
            if (area.contains(sx, sy) && canvas.get(sx, sy) == BG) {
                floodFill4(canvas, sx, sy, rgb(30, 52, 40), area);
                break;
            }
        }

        // 5. safety zone: 32-gon -> Sutherland-Hodgman clip -> scan-line fill (blended)
        if (g.set.safetyEnabled) {
            std::vector<Pt2> zone;
            for (int i = 0; i < 32; ++i) {
                float a = 2 * PI_F * i / 32;
                zone.push_back(toMap(g.safetyRadius * std::cos(a), g.safetyRadius * std::sin(a)));
            }
            std::vector<Pt2> clipped = clipSutherlandHodgman(zone, cr);
            Pixel zc = g.zoneBreached ? rgb(255, 40, 40) : rgb(255, 210, 40);
            scanlineFill(canvas, clipped, zc, g.zoneBreached ? 0.35f : 0.12f);
            for (size_t i = 0; i < zone.size(); ++i) clippedLine(zone[i], zone[(i + 1) % zone.size()], zc, false);
        }

        // 6. parts (small squares in their palette colour)
        for (const Part& p : g.parts) {
            if (p.state==PART_QUEUED) continue;
            Pt2 m = toMap(p.pos.x, p.pos.z);
            const Vec3& pc = palette[p.colorIndex];
            Pixel c = rgb((int)(pc.x * 255), (int)(pc.y * 255), (int)(pc.z * 255));
            for (int dx = -2; dx <= 2; ++dx)
                for (int dy = -2; dy <= 2; ++dy)
                    if (area.contains((int)m.x + dx, (int)m.y + dy)) canvas.set((int)m.x + dx, (int)m.y + dy, c);
        }

        // 7. operator footprint
        AABB ob = g.op.box();
        worldRectOutline(ob.c.x - ob.h.x, ob.c.z - ob.h.z, ob.c.x + ob.h.x, ob.c.z + ob.h.z,
                         g.zoneBreached ? rgb(255, 60, 60) : rgb(255, 230, 60));

        // 8. arm projected onto the floor
        const ArmPose& P = g.pose;
        Pixel armC = rgb(255, 160, 30);
        clippedLine(toMap(0, 0), toMap(P.elbow.x, P.elbow.z), armC);
        clippedLine(toMap(P.elbow.x, P.elbow.z), toMap(P.wrist.x, P.wrist.z), armC);
        clippedLine(toMap(P.wrist.x, P.wrist.z), toMap(P.tip.x, P.tip.z), rgb(230, 230, 240));

        // 9. planned path: fingertip -> IK target
        if (g.hasTarget) {
            Pt2 t = toMap(g.target.x, g.target.z);
            clippedLine(toMap(P.tip.x, P.tip.z), t, rgb(60, 230, 240));
            circleMidpoint(canvas, (int)std::lround(t.x), (int)std::lround(t.y), 4, rgb(60, 230, 240));
        }

        // 10. clip window border (Bresenham)
        Pixel w = rgb(235, 235, 240);
        int x0 = (int)cr.xmin, y0 = (int)cr.ymin, x1 = (int)cr.xmax, y1 = (int)cr.ymax;
        lineBresenham(canvas, x0, y0, x1, y0, w);
        lineBresenham(canvas, x1, y0, x1, y1, w);
        lineBresenham(canvas, x1, y1, x0, y1, w);
        lineBresenham(canvas, x0, y1, x0, y0, w);
    }

};
}
ClipStats drawMiniMap(const App& state,Canvas& canvas) {
    if (canvas.width()!=MapSize || canvas.height()!=MapSize) canvas.resize(MapSize,MapSize);
    MapRenderer renderer{state,canvas,{}};
    renderer.buildMiniMap();
    return renderer.counts;
}
}
