#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <vector>

constexpr int SCREEN_W = 1100;
constexpr int SCREEN_H = 800;
constexpr float ROSE_PI = 3.14159265358979323846f;
constexpr float GOLDEN_ANGLE = 2.39996323f;

constexpr int PETAL_COUNT = 54;
constexpr float GROUND_Y = -8.0f;     // pied de la tige
constexpr float STEM_TOP_Y = -0.6f;   // sommet de la tige (sous la fleur)
constexpr float WORD_FONT_WORLD = 0.125f; // taille d'un mot en unités du monde

// ---------------------------------------------------------------------------
// Utilitaires
// ---------------------------------------------------------------------------

static float SmoothStep(float a, float b, float x) {
    float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static Color MixColor(Color a, Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        static_cast<unsigned char>(a.r + (b.r - a.r) * t),
        static_cast<unsigned char>(a.g + (b.g - a.g) * t),
        static_cast<unsigned char>(a.b + (b.b - a.b) * t),
        a.a
    };
}

static Color ShadeColor(Color c, float k) {
    auto m = [k](unsigned char v) {
        return static_cast<unsigned char>(std::clamp(v * k, 0.0f, 255.0f));
    };
    return { m(c.r), m(c.g), m(c.b), c.a };
}

static Vector3 Along(Vector3 origin, Vector3 dir, float k) {
    return Vector3Add(origin, Vector3Scale(dir, k));
}

static Vector3 RotateY(Vector3 v, float ang) {
    const float c = std::cos(ang), s = std::sin(ang);
    return { v.x * c - v.z * s, v.y, v.x * s + v.z * c };
}

// ---------------------------------------------------------------------------
// La rose : surface mathématique des pétales (spirale de phyllotaxie)
// ---------------------------------------------------------------------------

struct Petal {
    float angle;      // direction autour de l'axe
    float r0;         // rayon de la base
    float y0;         // hauteur de la base
    float len;        // longueur
    float halfWidth;  // demi-largeur max
    float tilt0;      // inclinaison à la base (degrés, 0 = vertical)
    float curl;       // courbure ajoutée jusqu'à la pointe (degrés)
    float cup;        // creux du pétale (bords qui remontent)
    float lip;        // bord de pétale retroussé
    float squeeze;    // pétale enroulé quand le bouton est fermé
    float f;          // 0 = coeur, 1 = pétale extérieur
    float open;       // ouverture de ce pétale (0..1)
    float phase;      // phase des ondulations
};

struct PetalFrame {
    Vector3 pos;
    Vector3 tangent;
    Vector3 side;
    Vector3 inward;   // face intérieure du pétale
};

static float PetalTilt(const Petal& p, float s) {
    return (p.tilt0 + p.curl * std::pow(s, 1.6f)) * DEG2RAD;
}

static PetalFrame PetalCenter(const Petal& p, float u) {
    const float ca = std::cos(p.angle), sa = std::sin(p.angle);
    constexpr int steps = 10;
    float radial = p.r0, height = p.y0;
    const float h = u * p.len / steps;
    for (int i = 0; i < steps; ++i) {
        const float t = PetalTilt(p, (i + 0.5f) / steps * u);
        radial += std::sin(t) * h;
        height += std::cos(t) * h;
    }
    const float t = PetalTilt(p, u);
    PetalFrame fr;
    fr.pos = { radial * ca, height, radial * sa };
    fr.tangent = { std::sin(t) * ca, std::cos(t), std::sin(t) * sa };
    fr.side = { -sa, 0.0f, ca };
    fr.inward = Vector3CrossProduct(fr.side, fr.tangent);
    return fr;
}

// Enveloppe de largeur : arrondie au sommet, étroite à la base.
static float PetalWidth(float u) {
    const float x = 0.06f + 0.94f * std::clamp(u, 0.0f, 1.0f);
    return std::sqrt(std::max(0.0f, std::sin(ROSE_PI * std::pow(x, 1.3f))));
}

static Vector3 PetalPointFrom(const Petal& p, const PetalFrame& fr, float u, float v) {
    const float w = PetalWidth(u) * p.halfWidth * p.squeeze;
    const float edge = v * v;
    const float cup = p.cup * p.halfWidth * edge * (0.45f + 0.55f * u);
    const float ruffle = 0.05f * p.lip * u * u * std::sin(4.0f * v + p.phase) * std::fabs(v);
    const float q = std::max(0.0f, (u - 0.72f) / 0.28f);
    const float lip = p.lip * 0.30f * p.halfWidth * q * q * (0.35f + 0.65f * std::fabs(v));
    const float lift = cup + ruffle - lip;
    Vector3 pos = Along(fr.pos, fr.side, v * w);
    return Along(pos, fr.inward, lift);
}

static Vector3 PetalPoint(const Petal& p, float u, float v) {
    return PetalPointFrom(p, PetalCenter(p, u), u, v);
}

static std::vector<Petal> BuildPetals(float bloom) {
    std::vector<Petal> petals;
    petals.reserve(PETAL_COUNT);

    for (int k = 0; k < PETAL_COUNT; ++k) {
        const float f = static_cast<float>(k) / (PETAL_COUNT - 1);

        // Les pétales extérieurs s'ouvrent d'abord, le coeur en dernier.
        const float delay = (1.0f - f) * 0.45f;
        const float open = SmoothStep(delay, delay + 0.55f, bloom);

        Petal p{};
        p.f = f;
        p.open = open;
        p.angle = k * GOLDEN_ANGLE + 0.35f;
        p.r0 = (0.12f + 0.50f * std::pow(f, 1.2f)) * (0.45f + 0.55f * open);
        p.y0 = -0.20f - 0.30f * f;
        p.len = (1.35f + 1.15f * std::pow(f, 1.5f)) * (0.62f + 0.38f * open);
        p.halfWidth = 0.30f + 0.62f * f;

        const float openTilt = 4.0f + 58.0f * std::pow(f, 1.1f);
        const float openCurl = Lerp(-35.0f, 50.0f, f); // le coeur se referme vers l'intérieur
        p.tilt0 = Lerp(3.0f, openTilt, open);
        p.curl = Lerp(-6.0f, openCurl, open);

        const float openCup = Lerp(0.75f, 0.22f, f);
        p.cup = Lerp(0.85f, openCup, open);
        p.lip = f * open;
        p.squeeze = 1.0f - 0.30f * (1.0f - open);
        p.phase = k * 1.7f;
        petals.push_back(p);
    }
    return petals;
}

struct RenderCtx {
    Camera3D camera;
    Vector3 forward;
    Font font;
    Vector2 measure10;  // taille du texte à fontSize = 10
    float wordWorld;    // longueur d'un mot dans le monde
    float pixelsK;      // hauteur écran / (2 tan(fov/2))
};

// Place uniquement les mots "I Love You" sur la surface mathématique du pétale.
static void DrawPetal2D(const Petal& p, const RenderCtx& ctx) {
    const PetalFrame mid = PetalCenter(p, 0.55f);
    const Vector3 toCam = Vector3Normalize(Vector3Subtract(ctx.camera.position, mid.pos));
    const bool front = Vector3DotProduct(mid.inward, toCam) >= 0.0f;
    const Vector3 n = front ? mid.inward : Vector3Scale(mid.inward, -1.0f);
    const Vector3 light = Vector3Normalize({ 0.35f, 1.0f, 0.45f });
    const float diffuse = std::max(0.0f, Vector3DotProduct(n, light));

    // Les mots seuls dessinent la forme du pétale.
    const char* phrase = "I Love You";
    const float lineSpacing = 0.155f;
    const float stepU = ctx.wordWorld * 1.12f / p.len;
    const Color textBase = MixColor({ 255, 120, 185, 255 }, { 255, 196, 224, 255 }, p.f);

    for (float u = 0.14f + stepU * 0.5f; u <= 0.95f; u += stepU) {
        const PetalFrame fr = PetalCenter(p, u);
        const float u2 = std::min(1.0f, u + 0.02f);
        const PetalFrame fr2 = PetalCenter(p, u2);
        const float env = PetalWidth(u) * p.halfWidth * p.squeeze;
        const int lines = std::max(1, static_cast<int>(1.6f * env / lineSpacing) + 1);

        for (int l = 0; l < lines; ++l) {
            const float offset = (l - (lines - 1) * 0.5f) * lineSpacing;
            const float v = env > 1e-4f ? offset / env : 0.0f;

            const Vector3 pos = PetalPointFrom(p, fr, u, v);
            const Vector3 pos2 = PetalPointFrom(p, fr2, u2, v);
            const Vector2 s1 = GetWorldToScreen(pos, ctx.camera);
            const Vector2 s2 = GetWorldToScreen(pos2, ctx.camera);

            const float dx = s2.x - s1.x, dy = s2.y - s1.y;
            float ang = (dx * dx + dy * dy > 0.01f) ? std::atan2(dy, dx) * RAD2DEG : 0.0f;
            if (ang > 90.0f || ang < -90.0f) ang += 180.0f; // texte toujours lisible

            const float depth = Vector3DotProduct(Vector3Subtract(pos, ctx.camera.position), ctx.forward);
            const float fs = std::clamp(WORD_FONT_WORLD * ctx.pixelsK / std::max(depth, 0.5f), 4.5f, 26.0f);
            const Vector2 m = { ctx.measure10.x * fs / 10.0f, ctx.measure10.y * fs / 10.0f };

            Color tc = ShadeColor(textBase, (0.70f + 0.45f * diffuse) * (0.90f + 0.20f * u));
            if (!front) tc.a = 100;

            DrawTextPro(ctx.font, phrase, s1, { m.x * 0.5f, m.y * 0.5f }, ang, fs, 0.5f, tc);
        }
    }
}

// ---------------------------------------------------------------------------
// La tige bleue, les épines, les feuilles et les sépales (3D)
// ---------------------------------------------------------------------------

static const float kLeafNodes[4] = { 0.14f, 0.30f, 0.48f, 0.66f };
static const float kLeafScale[4] = { 1.25f, 1.15f, 1.00f, 0.85f };

static Vector3 StemPoint(float s) {
    const float fall = std::pow(1.0f - s, 1.5f);
    return {
        std::sin(s * 4.4f + 0.4f) * fall,
        GROUND_Y + (STEM_TOP_Y - GROUND_Y) * s,
        0.6f * std::sin(s * 3.3f + 1.8f) * fall
    };
}

static float StemRadius(float s) {
    float r = 0.17f - 0.06f * s;
    for (float n : kLeafNodes) {              // renflement à chaque noeud
        const float d = (s - n) / 0.014f;
        r += 0.035f * std::exp(-d * d);
    }
    return r;
}

static void Tri3(Vector3 a, Vector3 b, Vector3 c, Color col) {
    DrawTriangle3D(a, b, c, col);
    DrawTriangle3D(a, c, b, col); // visible des deux côtés
}

static void DrawStemTube() {
    constexpr int rings = 72;
    constexpr int sides = 16;
    Vector3 points[rings + 1][sides];

    for (int i = 0; i <= rings; ++i) {
        const float s = static_cast<float>(i) / rings;
        const float before = std::max(0.0f, s - 1.0f / rings);
        const float after = std::min(1.0f, s + 1.0f / rings);
        const Vector3 center = StemPoint(s);
        const Vector3 tangent = Vector3Normalize(
            Vector3Subtract(StemPoint(after), StemPoint(before)));
        const Vector3 reference = { 0.0f, 0.0f, 1.0f };
        const Vector3 side = Vector3Normalize(Vector3CrossProduct(tangent, reference));
        const Vector3 normal = Vector3CrossProduct(tangent, side);
        const float radius = StemRadius(s);

        for (int j = 0; j < sides; ++j) {
            const float angle = 2.0f * ROSE_PI * j / sides;
            const Vector3 radial = Vector3Add(
                Vector3Scale(side, std::cos(angle)),
                Vector3Scale(normal, std::sin(angle)));
            points[i][j] = Along(center, radial, radius);
        }
    }

    for (int i = 0; i < rings; ++i) {
        const float s = (i + 0.5f) / rings;
        const Color color = MixColor({ 22, 66, 190, 255 }, { 90, 200, 255, 255 }, s);
        for (int j = 0; j < sides; ++j) {
            const int next = (j + 1) % sides;
            Tri3(points[i][j], points[i][next], points[i + 1][next], color);
            Tri3(points[i][j], points[i + 1][next], points[i + 1][j], color);
        }
    }
}

// Foliole : surface ovale pointue avec nervures.
static void DrawLeaflet(Vector3 o, Vector3 dir, float len, float halfW, float droop,
                        float fold, Color mid, Color edge) {
    dir = Vector3Normalize(dir);
    const Vector3 side = Vector3Normalize(Vector3CrossProduct({ 0.0f, 1.0f, 0.0f }, dir));
    const Vector3 nrm = Vector3CrossProduct(dir, side);

    constexpr int R = 8, C = 4;
    Vector3 g[R + 1][2 * C + 1];

    for (int i = 0; i <= R; ++i) {
        const float u = static_cast<float>(i) / R;
        const float w = halfW
            * std::pow(std::max(0.0f, std::sin(ROSE_PI * std::pow(u, 0.8f))), 0.85f)
            * (1.0f + 0.05f * std::sin(u * 46.0f)); // bord légèrement dentelé
        for (int j = 0; j <= 2 * C; ++j) {
            const float v = -1.0f + static_cast<float>(j) / C;
            Vector3 p = Along(o, dir, len * u);
            p = Along(p, side, v * w);
            p = Along(p, nrm, fold * std::fabs(v) * w);
            p.y -= droop * len * u * u;
            g[i][j] = p;
        }
    }

    for (int i = 0; i < R; ++i) {
        const float u = (i + 0.5f) / R;
        for (int j = 0; j < 2 * C; ++j) {
            const float vm = std::fabs(-1.0f + (j + 0.5f) / C);
            Color col = MixColor(mid, edge, std::pow(vm, 1.4f));
            col = ShadeColor(col, 0.85f + 0.25f * std::sin(ROSE_PI * u));
            Tri3(g[i][j], g[i + 1][j], g[i + 1][j + 1], col);
            Tri3(g[i][j], g[i + 1][j + 1], g[i][j + 1], col);
        }
    }

    // Nervures
    const Color vein = { 200, 240, 255, 150 };
    const Vector3 lift = Vector3Scale(nrm, 0.012f);
    for (int i = 0; i < R; ++i) {
        DrawLine3D(Vector3Add(g[i][C], lift), Vector3Add(g[i + 1][C], lift), vein);
        if (i >= 1) {
            DrawLine3D(Vector3Add(g[i][C], lift), Vector3Add(g[i + 1][1], lift), Fade(vein, 0.7f));
            DrawLine3D(Vector3Add(g[i][C], lift), Vector3Add(g[i + 1][2 * C - 1], lift), Fade(vein, 0.7f));
        }
    }
}

// Feuille composée de rosier : pétiole + 2 paires de folioles + foliole terminale.
static void DrawRoseLeaf(Vector3 node, float phi, float scale) {
    const Color stalk = { 48, 140, 235, 255 };
    const Color mid = { 60, 170, 255, 255 };
    const Color edge = { 18, 74, 185, 255 };

    const Vector3 out = { std::cos(phi), 0.0f, std::sin(phi) };
    constexpr int segs = 6;
    Vector3 q[segs + 1];
    Vector3 lastDir = out;
    q[0] = node;

    for (int i = 0; i < segs; ++i) {
        const float t = (i + 0.5f) / segs;
        lastDir = Vector3Normalize({ out.x, 0.62f - t, out.z });
        q[i + 1] = Along(q[i], lastDir, 1.25f * scale / segs);
        const float r0 = 0.04f * scale * (1.0f - 0.5f * i / segs);
        const float r1 = 0.04f * scale * (1.0f - 0.5f * (i + 1) / segs);
        DrawCylinderEx(q[i], q[i + 1], r0, r1, 6, stalk);
    }

    const Vector3 flat = Vector3Normalize({ out.x, 0.18f, out.z });
    const float spread[2] = { 1.05f, 0.80f };
    const int attach[2] = { 3, 5 };
    const float lens[2] = { 0.95f, 1.15f };
    const float widths[2] = { 0.34f, 0.40f };

    for (int k = 0; k < 2; ++k) {
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            const Vector3 d = RotateY(flat, sgn * spread[k]);
            DrawLeaflet(q[attach[k]], d, lens[k] * scale, widths[k] * scale,
                        0.30f, 0.35f, mid, edge);
        }
    }

    const Vector3 tipDir = Vector3Normalize({ lastDir.x, 0.05f + 0.3f * lastDir.y, lastDir.z });
    DrawLeaflet(q[segs], tipDir, 1.35f * scale, 0.46f * scale, 0.30f, 0.35f, mid, edge);
}

static void DrawStem(float elapsed) {
    const Vector3 ground = StemPoint(0.0f);

    // Ondes lumineuses au pied de la tige.
    for (int i = 0; i < 4; ++i) {
        const float r = 0.7f + 0.9f * i + 0.12f * std::sin(elapsed * 1.2f + i);
        DrawCircle3D({ ground.x, GROUND_Y - 0.02f, ground.z }, r,
                     { 1.0f, 0.0f, 0.0f }, 90.0f,
                     Fade({ 90, 170, 255, 255 }, 0.30f - 0.06f * i));
    }

    DrawStemTube();

    // Épines.
    for (int i = 0; i < 18; ++i) {
        const float s = 0.05f + i * 0.052f;
        const float phi = i * 2.17f;
        const Vector3 c = StemPoint(s);
        const float r = StemRadius(s);
        const Vector3 out = { std::cos(phi), 0.0f, std::sin(phi) };
        const Vector3 b = Along(c, out, r * 0.85f);
        Vector3 tip = Along(b, out, 0.22f);
        tip.y -= 0.07f;
        DrawCylinderEx(b, tip, 0.045f, 0.0f, 6, { 190, 230, 255, 255 });
    }

    // Feuilles.
    for (int i = 0; i < 4; ++i) {
        DrawRoseLeaf(StemPoint(kLeafNodes[i]), 0.6f + i * 2.4f, kLeafScale[i]);
    }

    // Réceptacle et sépales sous la fleur.
    const Vector3 recept = { 0.0f, STEM_TOP_Y - 0.02f, 0.0f };
    DrawSphere(recept, 0.34f, { 35, 110, 225, 255 });
    DrawSphereWires(recept, 0.345f, 8, 10, Fade({ 150, 215, 255, 255 }, 0.35f));

    for (int i = 0; i < 5; ++i) {
        const float a = i * (2.0f * ROSE_PI / 5.0f) + 0.3f;
        const Vector3 dir = { std::cos(a), -0.45f, std::sin(a) };
        DrawLeaflet({ 0.0f, STEM_TOP_Y + 0.05f, 0.0f }, dir, 1.9f, 0.24f, 0.30f, 0.50f,
                    { 55, 150, 250, 255 }, { 20, 80, 190, 255 });
    }
}

// ---------------------------------------------------------------------------

struct Sparkle {
    Vector2 screen;
    float depth;
    float alpha;
    float size;
    Color color;
};

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_W, SCREEN_H, "A rose made of I Love You");
    SetTargetFPS(60);

    Camera3D camera{};
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 42.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    // Police intégrée à raylib : aucun fichier externe requis.
    Font font = GetFontDefault();
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    const Vector2 measure10 = MeasureTextEx(font, "I Love You", 10.0f, 0.5f);
    const float wordWorld = WORD_FONT_WORLD * measure10.x / 10.0f;

    // Étoiles en coordonnées écran normalisées (x, y, phase).
    std::vector<Vector3> stars;
    for (int i = 0; i < 220; ++i) {
        stars.push_back({
            GetRandomValue(0, 1000) / 1000.0f,
            GetRandomValue(0, 1000) / 1000.0f,
            GetRandomValue(0, 628) / 100.0f
        });
    }

    float bloom = 0.0f;
    float elapsed = 0.0f;
    bool autoBloom = true;

    float yaw = 0.35f;
    float pitchUser = 0.0f;
    float zoom = 1.0f;

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();
        elapsed += dt;

        if (IsKeyPressed(KEY_SPACE)) autoBloom = !autoBloom;
        if (IsKeyPressed(KEY_R)) {
            bloom = 0.0f; elapsed = 0.0f; autoBloom = true;
            yaw = 0.35f; pitchUser = 0.0f; zoom = 1.0f;
        }
        if (autoBloom) bloom = std::min(1.0f, bloom + dt * 0.11f);

        // Souris : glisser pour tourner / incliner, molette pour zoomer.
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            const Vector2 d = GetMouseDelta();
            yaw -= d.x * 0.006f;
            pitchUser = std::clamp(pitchUser + d.y * 0.004f, -0.15f, 0.15f);
        } else {
            yaw += dt * 0.10f;
        }
        const bool zoomIn = IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD);
        const bool zoomOut = IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT);
        if (zoomIn != zoomOut) {
            zoom += (zoomOut ? 1.0f : -1.0f) * dt * 0.75f;
        }
        zoom -= GetMouseWheelMove() * 0.08f;
        zoom = std::clamp(zoom, 0.90f, 1.7f);

        // La caméra cadre toute la plante afin que la tige et la tête restent visibles.
        const float ease = SmoothStep(0.0f, 1.0f, bloom);
        const float elevation = std::clamp(
            Lerp(61.0f * DEG2RAD, 33.0f * DEG2RAD, ease) + pitchUser,
            0.25f, 0.75f);
        const float dist = Lerp(17.0f, 19.5f, ease) * zoom;
        camera.target = { 0.0f, -3.0f, 0.0f };
        camera.position = {
            camera.target.x + dist * std::cos(elevation) * std::sin(yaw),
            camera.target.y + dist * std::sin(elevation),
            camera.target.z + dist * std::cos(elevation) * std::cos(yaw)
        };

        const int sw = GetScreenWidth();
        const int sh = GetScreenHeight();

        RenderCtx ctx;
        ctx.camera = camera;
        ctx.forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
        ctx.font = font;
        ctx.measure10 = measure10;
        ctx.wordWorld = wordWorld;
        ctx.pixelsK = sh / (2.0f * std::tan(camera.fovy * 0.5f * DEG2RAD));

        auto DepthOf = [&](Vector3 p) {
            return Vector3DotProduct(Vector3Subtract(p, camera.position), ctx.forward);
        };

        // Pétales triés de l'arrière vers l'avant (algorithme du peintre).
        const std::vector<Petal> petals = BuildPetals(bloom);
        std::vector<std::pair<float, int>> order;
        order.reserve(petals.size());
        for (size_t i = 0; i < petals.size(); ++i) {
            const Vector3 c = PetalPoint(petals[i], 0.55f, 0.0f);
            order.push_back({ Vector3Distance(camera.position, c), static_cast<int>(i) });
        }
        std::sort(order.begin(), order.end(),
                  [](const auto& a, const auto& b) { return a.first > b.first; });

        // Lucioles qui montent autour de la rose et de la tige.
        const float flowerDepth = DepthOf({ 0.0f, 0.3f, 0.0f });
        std::vector<Sparkle> back, front;
        for (int i = 0; i < 120; ++i) {
            const float fr = std::fmod(i * 0.618f, 1.0f);
            const float a = i * GOLDEN_ANGLE + elapsed * 0.15f;
            const float radius = 1.8f + 2.8f * fr;
            const float travel = std::fmod(elapsed * (0.25f + 0.15f * fr) + i * 0.9f, 7.5f);
            const Vector3 p = { std::cos(a) * radius, -4.5f + travel, std::sin(a) * radius };
            Sparkle s;
            s.screen = GetWorldToScreen(p, camera);
            s.depth = DepthOf(p);
            s.alpha = std::sin(ROSE_PI * travel / 7.5f) * (0.35f + 0.35f * std::sin(elapsed * 2.0f + i));
            s.size = 1.2f + 1.3f * fr;
            s.color = (i % 3 == 0) ? Color{ 150, 215, 255, 255 } : Color{ 255, 150, 220, 255 };
            (s.depth > flowerDepth ? back : front).push_back(s);
        }
        auto DrawSparkles = [](const std::vector<Sparkle>& list) {
            for (const Sparkle& s : list) {
                DrawCircleV(s.screen, s.size * 3.0f, Fade(s.color, s.alpha * 0.12f));
                DrawCircleV(s.screen, s.size, Fade(s.color, s.alpha));
            }
        };

        BeginDrawing();

        // Fond dégradé + étoiles scintillantes.
        DrawRectangleGradientV(0, 0, sw, sh, { 12, 7, 34, 255 }, { 3, 2, 12, 255 });
        for (size_t i = 0; i < stars.size(); ++i) {
            const float twinkle = 0.55f + 0.45f * std::sin(elapsed * 1.7f + stars[i].z);
            DrawCircleV({ stars[i].x * sw, stars[i].y * sh }, 0.8f + twinkle,
                        Fade({ 220, 205, 255, 255 }, twinkle * 0.8f));
        }

        // Halo rose derrière la fleur, léger halo bleu autour de la tige.
        {
            const Vector2 fc = GetWorldToScreen({ 0.0f, 0.3f, 0.0f }, camera);
            const float R = 3.8f * ctx.pixelsK / std::max(flowerDepth, 0.5f);
            for (int i = 0; i < 12; ++i) {
                const float t = static_cast<float>(i) / 12.0f;
                DrawCircleV(fc, R * (1.0f - t), Fade({ 255, 60, 160, 255 }, 0.018f * ease + 0.004f));
            }
            const Vector3 sm = StemPoint(0.45f);
            const Vector2 sc = GetWorldToScreen(sm, camera);
            const float R2 = 2.6f * ctx.pixelsK / std::max(DepthOf(sm), 0.5f);
            for (int i = 0; i < 8; ++i) {
                const float t = static_cast<float>(i) / 8.0f;
                DrawCircleV(sc, R2 * (1.0f - t), Fade({ 60, 130, 255, 255 }, 0.014f));
            }
        }

        BeginMode3D(camera);
        DrawStem(elapsed);
        EndMode3D();

        DrawSparkles(back);

        // La rose : chaque pétale (fond + mots) de l'arrière vers l'avant.
        for (const auto& item : order) {
            DrawPetal2D(petals[item.second], ctx);
        }

        DrawSparkles(front);

        DrawText("ESPACE : pause/reprise    R : recommencer    "
                 "Souris : tourner    +/- : zoom",
                 20, sh - 34, 16, Fade(RAYWHITE, 0.65f));

        EndDrawing();
    }

    CloseWindow();
    return 0;
}