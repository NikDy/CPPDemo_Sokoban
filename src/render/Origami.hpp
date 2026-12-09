#pragma once
#include <raylib.h>
#include <rlgl.h>
#include <array>
#include <cmath>

namespace origami {

    // ---------- палитра ----------
    const Color kBackground{244, 236, 224, 255};
    const Color kSheet     {196, 180, 156, 255};
    const Color kFloorA    {226, 213, 190, 255};
    const Color kFloorB    {218, 204, 180, 255};
    const Color kWall      {120, 150, 140, 255};
    const Color kBox       {224, 164,  88, 255};
    const Color kPlayer1   {214,  96,  86, 255};
    const Color kPlayer2   { 82, 120, 170, 255};
    const Color kExit      {242, 201,  76, 255};

    // ---------- неровности ----------
    // 0..1, зависит только от клетки, поэтому не мерцает
    inline float rnd(int x, int y, int salt) {
        const float v = std::sin(x * 12.9898f + y * 78.233f + salt * 37.719f) * 43758.5453f;
        return v - std::floor(v);
    }

    inline Color shade(Color c, float k) {
        auto f = [k](unsigned char v) {
            return static_cast<unsigned char>(std::fmin(v * k, 255.0f));
        };
        return {f(c.r), f(c.g), f(c.b), c.a};
    }

    // ---------- базовые грани ----------
    inline void emitG(Vector3 a, Color ca, Vector3 b, Color cb, Vector3 c, Color cc) {
        rlBegin(RL_TRIANGLES);
        rlColor4ub(ca.r, ca.g, ca.b, ca.a); rlVertex3f(a.x, a.y, a.z);
        rlColor4ub(cb.r, cb.g, cb.b, cb.a); rlVertex3f(b.x, b.y, b.z);
        rlColor4ub(cc.r, cc.g, cc.b, cc.a); rlVertex3f(c.x, c.y, c.z);
        rlEnd();
    }

    inline void emit(Vector3 a, Vector3 b, Vector3 c, Color col) {
        emitG(a, col, b, col, c, col);
    }

    // грань тела: порядок вершин выбирается так, чтобы смотреть наружу; цвет по вершинам
    inline void faceG(Vector3 a, Color ca, Vector3 b, Color cb, Vector3 c, Color cc,
                    Vector3 inside) {
        const Vector3 u{b.x - a.x, b.y - a.y, b.z - a.z};
        const Vector3 v{c.x - a.x, c.y - a.y, c.z - a.z};
        const float dot =
            (u.y * v.z - u.z * v.y) * ((a.x + b.x + c.x) / 3 - inside.x) +
            (u.z * v.x - u.x * v.z) * ((a.y + b.y + c.y) / 3 - inside.y) +
            (u.x * v.y - u.y * v.x) * ((a.z + b.z + c.z) / 3 - inside.z);
        if (dot < 0) emitG(a, ca, c, cc, b, cb);
        else emitG(a, ca, b, cb, c, cc);
    }

    inline void face(Vector3 a, Vector3 b, Vector3 c, Vector3 inside, Color col) {
        faceG(a, col, b, col, c, col, inside);
    }

    // тонкий лист: виден с обеих сторон
    inline void sheet(Vector3 a, Vector3 b, Vector3 c, Color col) {
        emit(a, b, c, col);
        emit(a, c, b, col);
    }

    // лист с подложкой: нижний слой чуть больше, темнее и ниже
    inline void layeredSheet(Vector3 a, Vector3 b, Vector3 c, Color col) {
        sheet(a, b, c, col);
        const Vector3 m{(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3, (a.z + b.z + c.z) / 3};
        auto under = [&](Vector3 p) {
            return Vector3{m.x + (p.x - m.x) * 1.18f, m.y + (p.y - m.y) * 1.18f - 0.025f,
                        m.z + (p.z - m.z) * 1.18f};
        };
        sheet(under(a), under(b), under(c), shade(col, 0.78f));
    }

    using Ring = std::array<Vector3, 4>;

    inline Ring ring(float half, float y) {
        return {{{-half, y, -half}, {half, y, -half}, {half, y, half}, {-half, y, half}}};
    }

    inline Ring ringAt(float half, float y, float ox, float oz) {
        Ring r = ring(half, y);
        for (Vector3& v : r) { v.x += ox; v.z += oz; }
        return r;
    }

    inline void band(const Ring& lo, const Ring& hi, Vector3 inside, Color col) {
        for (int i = 0; i < 4; ++i) {
            const int j = (i + 1) % 4;
            face(lo[i], lo[j], hi[j], inside, col);
            face(lo[i], hi[j], hi[i], inside, col);
        }
    }

    inline void cap(const Ring& r, Vector3 apex, Vector3 inside, Color col) {
        for (int i = 0; i < 4; ++i) face(r[i], r[(i + 1) % 4], apex, inside, col);
    }

    // ---------- слои бумаги ----------
    // один лист: тёмный низ, скошенный край, светлая верхняя грань
    inline void slab(float half, float y0, float y1, Color col,
                    float ox = 0, float oz = 0, float peak = 0) {
        const float lip = std::fmin(0.02f, (y1 - y0) * 0.4f);
        const Vector3 in{ox, (y0 + y1) * 0.5f, oz};
        const Ring r0 = ringAt(half, y0, ox, oz);
        const Ring r1 = ringAt(half, y1 - lip, ox, oz);
        const Ring r2 = ringAt(half - lip, y1, ox, oz);
        const Color dark = shade(col, 0.78f);
        const Color light = shade(col, 1.10f);

        for (int i = 0; i < 4; ++i) {
            const int j = (i + 1) % 4;
            faceG(r0[i], dark, r0[j], dark, r1[j], col, in);
            faceG(r0[i], dark, r1[j], col, r1[i], col, in);
            face(r1[i], r1[j], r2[j], in, light);
            face(r1[i], r2[j], r2[i], in, light);
        }
        cap(r2, {ox, y1 + peak, oz}, in, light);
    }


    inline Vector2 octEncode(Vector3 n) {
        const float s = std::fabs(n.x) + std::fabs(n.y) + std::fabs(n.z);
        float x = n.x / s;
        float y = n.y / s;
        if (n.z < 0) {
            const float ox = (1 - std::fabs(y)) * (x >= 0 ? 1.0f : -1.0f);
            const float oy = (1 - std::fabs(x)) * (y >= 0 ? 1.0f : -1.0f);
            x = ox;
            y = oy;
        }
        return {x, y};
    }


    // треугольный лист: шейдер раздвинет верх и низ, получится толщина
    inline void solidFlap(Vector3 a, Color ca, Vector3 b, Color cb,
                        Vector3 c, Color cc, Vector3 inside) {
        const Vector3 u{b.x - a.x, b.y - a.y, b.z - a.z};
        const Vector3 v{c.x - a.x, c.y - a.y, c.z - a.z};
        Vector3 n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        const Vector3 m{(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3, (a.z + b.z + c.z) / 3};
        if (n.x * (m.x - inside.x) + n.y * (m.y - inside.y) + n.z * (m.z - inside.z) < 0) {
            std::swap(b, c);
            std::swap(cb, cc);
            n = {-n.x, -n.y, -n.z};
        }
        const float len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        if (len < 1e-6f) return;
        n = {n.x / len, n.y / len, n.z / len};
        const Vector2 e = octEncode(n);

        const unsigned char kTop = 191;   // 0.75
        const unsigned char kBottom = 64; // 0.25
        auto vtx = [&](Vector3 p, Color col, unsigned char alpha) {
            rlColor4ub(col.r, col.g, col.b, alpha);
            rlTexCoord2f(e.x, e.y);
            rlVertex3f(p.x, p.y, p.z);
        };
        
        const Vector3 p[3] = {a, b, c};
        const Color col[3] = {ca, cb, cc};

        rlBegin(RL_TRIANGLES);
        vtx(a, ca, kTop);    vtx(b, cb, kTop);    vtx(c, cc, kTop);
        vtx(a, ca, kBottom); vtx(c, cc, kBottom); vtx(b, cb, kBottom);
        for (int i = 0; i < 3; ++i) {
            const int j = (i + 1) % 3;
            const Color ci = col[i];
            const Color cj = col[j];
            vtx(p[i], ci, kTop); vtx(p[i], ci, kBottom); vtx(p[j], cj, kTop);
            vtx(p[j], cj, kTop); vtx(p[i], ci, kBottom); vtx(p[j], cj, kBottom);
        }
        rlEnd();
    }

    // один слой клапанов. gap > 0: вершины клапанов смещены от центра,
    // остаются щели и отверстие, через которые виден слой ниже
    inline void foldShell(float half, float cy, Color col, float lift,
                        bool mirror, float gap, int sx, int sy, int salt) {
        const Vector3 in{0, cy, 0};

        struct Face { Vector3 n, u, v; };
        const Face faces[5] = {                       // низ не рисуем
            {{0, 1, 0},  {1, 0, 0}, {0, 0, 1}},
            {{1, 0, 0},  {0, 0, 1}, {0, 1, 0}},
            {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},
            {{0, 0, 1},  {1, 0, 0}, {0, 1, 0}},
            {{0, 0, -1}, {1, 0, 0}, {0, 1, 0}}};

        const float ca[4] = {-1, 1, 1, -1};
        const float cb[4] = {-1, -1, 1, 1};

        for (int fi = 0; fi < 5; ++fi) {
            const Face& f = faces[fi];
            auto pt = [&](float a, float b, float lf) {
                const float d = half + lf;
                return Vector3{f.n.x * d + f.u.x * a + f.v.x * b,
                            cy + f.n.y * d + f.u.y * a + f.v.y * b,
                            f.n.z * d + f.u.z * a + f.v.z * b};
            };

            for (int i = 0; i < 4; ++i) {
                const int j = (i + (mirror ? 3 : 1)) % 4;
                const Color c = shade(col, 0.94f + 0.12f * rnd(sx + fi, sy + i, salt));
                // вершина клапана сдвинута к углу B: клапаны не перекрывают друг друга
                // у центра, а расходятся клином
                solidFlap(pt(ca[i] * half, cb[i] * half, 0.0f), c,
                    pt(ca[j] * half, cb[j] * half, lift), c,
                    pt(ca[j] * half * gap, cb[j] * half * gap, 0.0f), shade(c, 0.7f),
                    in);
            }
        }
    }

    inline void foldedCube(float half, float cy, Color col, float lift,
                        bool mirror, int sx, int sy) {
        const Vector3 in{0, cy, 0};

        // ядро: сплошной тёмный куб
        const float core = half - 0.05f;
        const Color dark = shade(col, 0.5f);
        const Ring lo = ring(core, cy - core);
        const Ring hi = ring(core, cy + core);
        band(lo, hi, in, dark);
        cap(hi, {0, cy + core, 0}, in, dark);

        // второй слой: полностью закрывает куб, вертушка в другую сторону, темнее
        foldShell(half - 0.045f, cy, shade(col, 0.8f), lift * 0.8f,
                !mirror, 0.0f, sx, sy, 120);

        // внешний слой: со щелями и отверстием в центре
        foldShell(half, cy, col, lift, mirror, 0.2f, sx, sy, 90);
    }


    // ---------- фигуры (начало координат на полу) ----------
    inline void drawBox(Color col) {
        foldedCube(0.36f, 0.36f, col, 0.025f, false, 0, 0);
    }

    inline void drawWall(int sx, int sy, Color col) {
        const float lift = 0.02f + 0.012f * rnd(sx, sy, 8);
        foldedCube(0.455f, 0.455f, col, lift, rnd(sx, sy, 9) > 0.5f, sx, sy);
    }

    // два листа: подложка и верхний
    inline void drawTile(Color col) {
        slab(0.48f, 0.0f, 0.012f, shade(col, 0.88f));
        slab(0.45f, 0.012f, 0.024f, col, 0, 0, 0.006f);
    }

    // три листа, каждый меньше предыдущего
    inline void drawExit(Color col) {
        slab(0.40f, 0.024f, 0.036f, shade(col, 0.90f));
        slab(0.29f, 0.036f, 0.048f, col);
        slab(0.17f, 0.048f, 0.060f, shade(col, 1.12f), 0, 0, 0.01f);
    }

    inline void drawStand(Color col) {
        slab(0.30f, 0.0f, 0.03f, shade(col, 0.82f));
        slab(0.22f, 0.03f, 0.06f, col, 0, 0, 0.008f);
    }

    // журавлик, смотрит в +Z
    inline void drawCrane(Color col) {        
        const Vector3 in{0, 0.26f, 0};
        const Vector3 f{0, 0.28f, 0.2f}, b{0, 0.28f, -0.2f};
        const Vector3 l{-0.14f, 0.28f, 0}, r{0.14f, 0.28f, 0};
        const Vector3 t{0, 0.40f, 0}, d{0, 0.02f, 0};

        drawStand(col);
        rlPushMatrix();
        rlTranslatef(0, 0.06f, 0);

        face(f, r, t, in, col); face(r, b, t, in, col);
        face(b, l, t, in, col); face(l, f, t, in, col);
        face(f, r, d, in, shade(col, 0.85f)); face(r, b, d, in, shade(col, 0.85f));
        face(b, l, d, in, shade(col, 0.85f)); face(l, f, d, in, shade(col, 0.85f));

        const Vector3 head{0, 0.66f, 0.32f};
        const Vector3 nl{-0.05f, 0.30f, 0.14f}, nr{0.05f, 0.30f, 0.14f};
        sheet(nl, f, head, col);
        sheet(nr, f, head, col);
        sheet(head, {0, 0.69f, 0.28f}, {0, 0.54f, 0.48f}, shade(col, 0.85f));
        layeredSheet({-0.06f, 0.3f, -0.12f}, {0.06f, 0.3f, -0.12f},
                    {0, 0.62f, -0.44f}, col);

        const Color wing = shade(col, 1.12f);
        layeredSheet({0, 0.39f, 0.1f}, {0, 0.39f, -0.12f}, {-0.46f, 0.58f, -0.06f}, wing);
        layeredSheet({0, 0.39f, 0.1f}, {0, 0.39f, -0.12f}, { 0.46f, 0.58f, -0.06f}, wing);

        rlPopMatrix();
    }

}

