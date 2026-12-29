#include "raylib.h"
#include "rlgl.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <future>
#include <vector>

// =============================================================================
// Rose 2D : la fleur est faite uniquement de mots dessines en traits.
//   - Rose   : "I LOVE YOU" (anglais) en rose
//   - Tige   : "AISHITERU" en japonais (kanji + hiragana) en bleu
//
// AUCUNE TEXTURE : pas de police raylib (donc pas d'atlas de texture), pas
// d'image, pas de surface remplie sous les mots. Chaque lettre / kanji est un
// ensemble de petits segments (DrawLineV / DrawLineEx). Les petales de devant
// "cachent" ceux de derriere en supprimant simplement les mots recouverts.
//
// Les traces japonais viennent de KanjiVG (c) Ulrich Apel, licence
// CC BY-SA 3.0 - http://kanjivg.tagaini.net
// =============================================================================

constexpr int SCREEN_W = 1920;
constexpr int SCREEN_H = 1080;
constexpr float PI_F = 3.14159265358979323846f;
constexpr float TAU_F = 2.0f * PI_F;
constexpr float GOLDEN_ANGLE = 2.39996323f;

// Repere du monde : l'origine est le centre de la tete de la rose, y vers le bas.
constexpr float STEM_TOP_Y = 120.0f;
constexpr float STEM_BOTTOM_Y = 560.0f;
constexpr float HEAD_SCREEN_Y = 0.36f;   // position verticale de la tete (fraction de l'ecran)
constexpr float FLOWER_START = 2.2f;
constexpr float FLOWER_OPEN_DURATION = 7.0f;

constexpr int RINGS = 6;
constexpr std::array<int, RINGS> RING_COUNT = { 10, 8, 7, 6, 5, 4 };
constexpr std::array<float, RINGS> RING_TIP = { 272.0f, 226.0f, 184.0f, 146.0f, 110.0f, 78.0f };
constexpr std::array<float, RINGS> RING_TEXT = { 6.9f, 6.7f, 6.4f, 6.0f, 5.6f, 5.2f };
constexpr float PETAL_SWIRL = 0.10f;
constexpr float PETAL_ASYM = 0.10f;

// Couleurs (modifie-les ici si tu veux)
constexpr Color NIGHT_BG = { 0, 0, 0, 255 };          // noir pur
constexpr Color ROSE_DARK = { 150, 8, 62, 255 };     // bordures des petales
constexpr Color ROSE_DEEP = { 214, 24, 98, 255 };
constexpr Color ROSE_LIGHT = { 238, 84, 142, 255 };
constexpr Color GREEN_DEEP = { 23, 113, 54, 255 };    // bordures des feuilles
constexpr Color GREEN_LIGHT = { 67, 193, 99, 255 };
constexpr Color BACKGROUND_BLUE = { 40, 116, 205, 255 };
struct Palette { Color stemDark, stemLight, background; };
constexpr std::array<Palette, 3> PALETTES = {{
    {{16, 52, 150, 255}, {40, 116, 205, 255}, {40, 116, 205, 255}},
    {{23, 113, 54, 255}, {67, 193, 99, 255}, {67, 193, 99, 255}},
    {GREEN_DEEP, GREEN_LIGHT, BACKGROUND_BLUE}
}};
static thread_local Palette activePalette = PALETTES[2];
static thread_local int activeStyle = 0;
static float FlowerStart(int style) { return style == 1 ? 0.0f : FLOWER_START; }
static float FlowerDuration(int style) { return style == 1 ? 4.0f : FLOWER_OPEN_DURATION; }

// -----------------------------------------------------------------------------
// Outils
// -----------------------------------------------------------------------------
static float SmoothStep(float a, float b, float x) {
    const float d = std::max(0.00001f, b - a);
    const float t = std::clamp((x - a) / d, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Multiplie l'opacite (Fade de raylib la remplace).
static Color Alpha(Color c, float k) {
    c.a = static_cast<unsigned char>(std::clamp(c.a * k, 0.0f, 255.0f));
    return c;
}

// -----------------------------------------------------------------------------
// Chronologie de l'animation pas a pas (en secondes) :
//   0-3 : la tige pousse      2-6 : les feuilles        5-7 : les sepales
//   6-15 : les petales, couche par couche              8-17 : la rose s'ouvre
//   apres 16 : coeur, onde de lumiere et petales qui tombent
// -----------------------------------------------------------------------------
static thread_local float g_time = 0.0f;   // temps de l'animation

static float Progress(float start, float duration) {
    return std::clamp((g_time - start) / duration, 0.0f, 1.0f);
}

// -----------------------------------------------------------------------------
// Police en traits (sans texture). Un glyphe = plusieurs polylignes dans une
// boite ou x va de 0 a "adv" et y de 0 (haut) a 1 (bas).
// -----------------------------------------------------------------------------
using Stroke = std::vector<Vector2>;

struct Glyph {
    float adv = 1.0f;
    std::vector<Stroke> strokes;
};

struct Phrase {
    std::vector<Glyph> glyphs;
    float width = 0.0f;   // largeur totale, en "hauteurs de texte"
};

struct Phrases {
    Phrase en;
    Phrase ja;
};

static Glyph LatinGlyph(char c) {
    Glyph g;
    auto S = [&g](std::initializer_list<Vector2> pts) { g.strokes.push_back(Stroke(pts)); };
    switch (c) {
    case 'I':
        g.adv = 0.32f;
        S({ { 0.16f, 0.0f }, { 0.16f, 1.0f } });
        S({ { 0.04f, 0.0f }, { 0.28f, 0.0f } });
        S({ { 0.04f, 1.0f }, { 0.28f, 1.0f } });
        break;
    case 'L':
        g.adv = 0.72f;
        S({ { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 0.52f, 1.0f } });
        break;
    case 'O': {
        g.adv = 0.84f;
        Stroke ring;
        for (int k = 0; k <= 14; ++k) {
            const float a = TAU_F * static_cast<float>(k) / 14.0f;
            ring.push_back({ 0.34f + 0.34f * std::cos(a), 0.5f + 0.5f * std::sin(a) });
        }
        g.strokes.push_back(ring);
        break;
    }
    case 'V':
        g.adv = 0.86f;
        S({ { 0.0f, 0.0f }, { 0.36f, 1.0f }, { 0.72f, 0.0f } });
        break;
    case 'E':
        g.adv = 0.74f;
        S({ { 0.54f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 0.54f, 1.0f } });
        S({ { 0.0f, 0.5f }, { 0.42f, 0.5f } });
        break;
    case 'Y':
        g.adv = 0.86f;
        S({ { 0.0f, 0.0f }, { 0.36f, 0.52f }, { 0.72f, 0.0f } });
        S({ { 0.36f, 0.52f }, { 0.36f, 1.0f } });
        break;
    case 'U': {
        g.adv = 0.82f;
        Stroke cup;
        cup.push_back({ 0.0f, 0.0f });
        for (int k = 0; k <= 8; ++k) {
            const float a = PI_F - PI_F * static_cast<float>(k) / 8.0f;
            cup.push_back({ 0.34f + 0.34f * std::cos(a), 0.70f + 0.30f * std::sin(a) });
        }
        cup.push_back({ 0.68f, 0.0f });
        g.strokes.push_back(cup);
        break;
    }
    default:   // espace
        g.adv = 0.42f;
        break;
    }
    return g;
}

// Traces japonais (KanjiVG, CC BY-SA 3.0) : AI (kanji), SHI, TE, RU, normalises dans [0,1].
static const std::vector<std::vector<Vector2>> JA_AI = {
    { {0.545f,0.080f}, {0.540f,0.091f}, {0.531f,0.100f}, {0.499f,0.119f}, {0.450f,0.140f}, {0.387f,0.162f}, {0.317f,0.182f} },
    { {0.295f,0.214f}, {0.341f,0.248f}, {0.371f,0.287f} },
    { {0.442f,0.205f}, {0.484f,0.236f}, {0.512f,0.271f} },
    { {0.696f,0.169f}, {0.695f,0.179f}, {0.690f,0.188f}, {0.664f,0.217f}, {0.624f,0.252f}, {0.571f,0.289f} },
    { {0.165f,0.351f}, {0.160f,0.395f}, {0.150f,0.445f}, {0.140f,0.480f} },
    { {0.168f,0.364f}, {0.236f,0.356f}, {0.311f,0.347f}, {0.393f,0.338f}, {0.477f,0.328f}, {0.563f,0.318f}, {0.646f,0.310f}, {0.726f,0.303f}, {0.799f,0.299f}, {0.850f,0.304f}, {0.861f,0.320f}, {0.846f,0.343f}, {0.819f,0.366f}, {0.792f,0.384f} },
    { {0.271f,0.430f}, {0.261f,0.475f}, {0.239f,0.527f} },
    { {0.365f,0.414f}, {0.395f,0.452f}, {0.430f,0.482f}, {0.474f,0.504f}, {0.528f,0.519f}, {0.598f,0.526f}, {0.686f,0.525f}, {0.725f,0.510f}, {0.708f,0.483f} },
    { {0.487f,0.392f}, {0.515f,0.425f}, {0.539f,0.421f} },
    { {0.669f,0.373f}, {0.709f,0.401f}, {0.743f,0.442f} },
    { {0.383f,0.555f}, {0.383f,0.570f}, {0.379f,0.584f}, {0.358f,0.622f}, {0.324f,0.667f}, {0.277f,0.713f}, {0.221f,0.755f} },
    { {0.391f,0.623f}, {0.403f,0.623f}, {0.420f,0.622f}, {0.476f,0.615f}, {0.534f,0.603f}, {0.594f,0.589f}, {0.628f,0.595f}, {0.624f,0.628f}, {0.600f,0.660f}, {0.565f,0.699f}, {0.519f,0.742f}, {0.463f,0.785f}, {0.400f,0.827f}, {0.331f,0.865f}, {0.257f,0.895f}, {0.179f,0.915f} },
    { {0.359f,0.672f}, {0.396f,0.684f}, {0.442f,0.705f}, {0.492f,0.733f}, {0.545f,0.765f}, {0.598f,0.797f}, {0.648f,0.828f}, {0.693f,0.854f}, {0.741f,0.877f}, {0.792f,0.890f} },
};
static const std::vector<std::vector<Vector2>> JA_SHI = {
    { {0.359f,0.161f}, {0.367f,0.206f}, {0.362f,0.255f}, {0.354f,0.316f}, {0.347f,0.377f}, {0.341f,0.437f}, {0.338f,0.497f}, {0.336f,0.555f}, {0.335f,0.613f}, {0.343f,0.697f}, {0.367f,0.761f}, {0.405f,0.805f}, {0.455f,0.831f}, {0.517f,0.840f}, {0.588f,0.832f}, {0.667f,0.809f}, {0.752f,0.772f} },
};
static const std::vector<std::vector<Vector2>> JA_TE = {
    { {0.188f,0.242f}, {0.219f,0.256f}, {0.263f,0.255f}, {0.333f,0.243f}, {0.397f,0.233f}, {0.454f,0.224f}, {0.508f,0.215f}, {0.560f,0.207f}, {0.612f,0.198f}, {0.666f,0.188f}, {0.722f,0.178f}, {0.787f,0.168f}, {0.810f,0.168f}, {0.790f,0.177f}, {0.726f,0.190f}, {0.665f,0.207f}, {0.608f,0.233f}, {0.556f,0.268f}, {0.509f,0.310f}, {0.471f,0.359f}, {0.441f,0.414f}, {0.423f,0.473f}, {0.416f,0.536f}, {0.423f,0.601f}, {0.444f,0.658f}, {0.476f,0.706f}, {0.518f,0.745f}, {0.567f,0.775f}, {0.621f,0.796f}, {0.679f,0.809f}, {0.739f,0.813f} },
};
static const std::vector<std::vector<Vector2>> JA_RU = {
    { {0.315f,0.187f}, {0.346f,0.202f}, {0.393f,0.201f}, {0.433f,0.190f}, {0.482f,0.176f}, {0.536f,0.158f}, {0.577f,0.151f}, {0.591f,0.165f}, {0.576f,0.197f}, {0.557f,0.223f}, {0.527f,0.262f}, {0.490f,0.310f}, {0.447f,0.363f}, {0.403f,0.417f}, {0.360f,0.467f}, {0.322f,0.509f}, {0.280f,0.552f}, {0.254f,0.578f}, {0.249f,0.587f}, {0.272f,0.574f}, {0.329f,0.539f}, {0.387f,0.510f}, {0.451f,0.489f}, {0.516f,0.480f}, {0.580f,0.483f}, {0.636f,0.502f}, {0.682f,0.536f}, {0.712f,0.589f}, {0.723f,0.662f}, {0.707f,0.731f}, {0.664f,0.782f}, {0.604f,0.818f}, {0.536f,0.838f}, {0.467f,0.843f}, {0.407f,0.835f}, {0.364f,0.812f}, {0.348f,0.778f}, {0.361f,0.736f}, {0.393f,0.714f}, {0.438f,0.708f}, {0.488f,0.718f}, {0.535f,0.741f}, {0.572f,0.774f} },
};


static Phrases MakePhrases() {
    Phrases p;
    for (const char* s = "I LOVE YOU"; *s; ++s) p.en.glyphs.push_back(LatinGlyph(*s));

    // Japonais : AI-SHI-TE-RU (kanji + hiragana)
    for (const auto* strokes : { &JA_AI, &JA_SHI, &JA_TE, &JA_RU }) {
        Glyph g;
        g.adv = 1.0f;
        g.strokes = *strokes;
        p.ja.glyphs.push_back(g);
    }
    for (const Glyph& g : p.en.glyphs) p.en.width += g.adv;
    for (const Glyph& g : p.ja.glyphs) p.ja.width += g.adv;
    return p;
}

struct Segment { Vector2 a, b; Color color; };
static thread_local std::vector<Segment>* segmentSink = nullptr;
static void Seg(Vector2 a, Vector2 b, Color c) {
    if (segmentSink) segmentSink->push_back({a, b, c});
}

// -----------------------------------------------------------------------------
// Texte courbe : chaque mot suit une ligne (path) qui epouse la forme.
// -----------------------------------------------------------------------------
struct Path {
    std::vector<Vector2> pts;
    std::vector<float> len;   // longueur cumulee
};

static Path MakePath(std::vector<Vector2> pts) {
    Path p;
    p.len.assign(pts.size(), 0.0f);
    for (size_t i = 1; i < pts.size(); ++i)
        p.len[i] = p.len[i - 1] + std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
    p.pts = std::move(pts);
    return p;
}

// Point a la distance d du debut ; "normal" pointe vers le bas des lettres.
static Vector2 PathAt(const Path& p, float d, Vector2& normal) {
    size_t i = 1;
    while (i + 1 < p.pts.size() && p.len[i] < d) ++i;
    const Vector2 a = p.pts[i - 1], b = p.pts[i];
    const float l = std::max(0.0001f, p.len[i] - p.len[i - 1]);
    const float f = (d - p.len[i - 1]) / l;
    normal = { -(b.y - a.y) / l, (b.x - a.x) / l };
    return { a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f };
}

struct Shape {
    std::vector<Vector2> poly;   // sert seulement a cacher le texte de derriere
    Rectangle box{};
    float draw = 1.0f;
};

struct Word {
    Path path;
    float height;
    Color color;
    bool japanese;
    int shape;       // -1 = fond
    float reveal;
};

struct Scene {
    std::vector<Shape> shapes;
    std::vector<Word> words;
};

static int AddShape(Scene& sc, std::vector<Vector2>&& poly, float draw) {
    Shape s;
    float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
    for (const Vector2& p : poly) {
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
    }
    s.box = { minX, minY, maxX - minX, maxY - minY };
    s.poly = std::move(poly);
    s.draw = draw;
    sc.shapes.push_back(std::move(s));
    return static_cast<int>(sc.shapes.size()) - 1;
}

static bool PointInPoly(Vector2 p, const std::vector<Vector2>& poly) {
    bool inside = false;
    for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
        const Vector2& a = poly[i];
        const Vector2& b = poly[j];
        if (((a.y > p.y) != (b.y > p.y)) &&
            (p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x))
            inside = !inside;
    }
    return inside;
}

static float Cover(const Scene& sc, Vector2 p, int fromShape) {
    float cover = 0.0f;
    for (size_t i = static_cast<size_t>(fromShape + 1); i < sc.shapes.size(); ++i) {
        const Shape& s = sc.shapes[i];
        if (s.draw <= cover) continue;
        if (p.x < s.box.x || p.x > s.box.x + s.box.width ||
            p.y < s.box.y || p.y > s.box.y + s.box.height) continue;
        if (PointInPoly(p, s.poly)) cover = s.draw;
        if (cover >= 1.0f) break;
    }
    return cover;
}

// Remplit toute une ligne courbe avec la phrase, mot apres mot.
static void TextAlong(Scene& sc, const Phrase& ph, const std::vector<Vector2>& line, bool flip,
                      float h, Color color, bool japanese, int shape, float start, float spread) {
    if (line.size() < 2) return;
    const Path full = MakePath(line);
    const float L = full.len.back();
    const float W = ph.width * h;
    const float gap = 0.6f * h;
    if (L < 0.45f * W) return;
    const int count = std::max(1, static_cast<int>((L + gap) / (W + gap)));
    const float wl = (L - gap * (count - 1)) / count;
    const float size = std::min(h, 1.15f * wl / ph.width);
    for (int m = 0; m < count; ++m) {
        constexpr int STEPS = 10;
        std::vector<Vector2> pts(STEPS + 1);
        Vector2 n;
        for (int k = 0; k <= STEPS; ++k)
            pts[k] = PathAt(full, m * (wl + gap) + wl * k / STEPS, n);
        if (flip) std::reverse(pts.begin(), pts.end());   // jamais a l'envers
        sc.words.push_back({ MakePath(std::move(pts)), size, color, japanese, shape,
                             Progress(start + spread * m / count, 0.6f) });
    }
}

// Ecrit un mot courbe trait par trait ; les lettres cachees sont sautees.
static void DrawWord(const Scene& sc, const Phrase& ph, const Word& w, std::vector<Vector2>& tips) {
    int total = 0;
    for (const Glyph& g : ph.glyphs)
        for (const Stroke& s : g.strokes) total += static_cast<int>(s.size()) - 1;
    float left = w.reveal * total;
    const float sx = w.path.len.back() / ph.width;
    float xo = 0.0f;
    Vector2 n;
    for (const Glyph& g : ph.glyphs) {
        if (left <= 0.0f) return;
        const Vector2 mid = PathAt(w.path, (xo + 0.45f * g.adv) * sx, n);
        const float cover = g.strokes.empty() ? 1.0f : Cover(sc, mid, w.shape);
        const Color col = Alpha(w.color, 1.0f - cover);
        for (const Stroke& stroke : g.strokes) {
            for (size_t i = 1; i < stroke.size() && left > 0.0f; ++i) {
                const float k = std::min(1.0f, left);
                left -= 1.0f;
                if (cover > 0.5f) continue;
                const Vector2 a = stroke[i - 1];
                const Vector2 d = { (stroke[i].x - a.x) * k, (stroke[i].y - a.y) * k };
                // Les grands traits sont decoupes pour pouvoir se courber.
                const int parts = 1 + static_cast<int>(std::hypot(d.x, d.y) / 0.3f);
                Vector2 prev{};
                for (int q = 0; q <= parts; ++q) {
                    const float u = static_cast<float>(q) / parts;
                    const Vector2 base = PathAt(w.path, (xo + a.x + d.x * u) * sx, n);
                    const float ly = (a.y + d.y * u - 0.5f) * w.height;
                    const Vector2 p = { base.x + n.x * ly, base.y + n.y * ly };
                    if (q > 0) Seg(prev, p, col);
                    prev = p;
                }
                if (w.reveal < 1.0f && left <= 0.0f) tips.push_back(prev);
            }
        }
        xo += g.adv;
    }
}

// -----------------------------------------------------------------------------
// Tige : trois colonnes de texte japonais
// -----------------------------------------------------------------------------
static Vector2 StemPoint(float s, float t) {
    const float sway = 6.0f * std::sin(t * 0.8f + s * 2.0f);
    return { 38.0f * std::sin(s * 3.0f + 0.5f) * s + sway * s,
             STEM_TOP_Y + (STEM_BOTTOM_Y - STEM_TOP_Y) * s };
}

static float StemHalfW(float s) { return 17.0f - 4.0f * s; }

static void BuildStem(Scene& sc, const Phrase& ja, float t) {
    constexpr int N = 30;
    std::vector<Vector2> poly;
    for (int i = 0; i <= N; ++i) {
        const float s = static_cast<float>(i) / N;
        const Vector2 p = StemPoint(s, t);
        poly.push_back({ p.x + StemHalfW(s), p.y });
    }
    for (int i = N; i >= 0; --i) {
        const float s = static_cast<float>(i) / N;
        const Vector2 p = StemPoint(s, t);
        poly.push_back({ p.x - StemHalfW(s), p.y });
    }
    const int idx = AddShape(sc, std::move(poly), Progress(0.0f, 1.8f));

    for (int col = -1; col <= 1; ++col) {
        std::vector<Vector2> line;   // du bas vers le haut : la tige pousse
        for (int i = N; i >= 0; --i) {
            const float s = static_cast<float>(i) / N;
            const Vector2 p = StemPoint(s, t);
            line.push_back({ p.x + col * 0.72f * StemHalfW(s), p.y });
        }
        TextAlong(sc, ja, line, false, 7.0f, col == 0 ? activePalette.stemLight : activePalette.stemDark, true, idx, 0.0f, 1.6f);
    }
}

// -----------------------------------------------------------------------------
// Feuilles et sepales
// -----------------------------------------------------------------------------
static float LeafShape(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return std::pow(std::max(0.0f, std::sin(PI_F * std::pow(u, 0.8f))), 0.75f);
}

static void BuildLeaf(Scene& sc, const Phrase& ja, Vector2 base, float a0, float length,
                      float halfW, float bend, float h, float start, bool synchronized = false) {
    constexpr int N = 28;
    std::array<Vector2, N + 1> axis{}, nrm{};
    axis[0] = base;
    for (int i = 0; i <= N; ++i) {
        const float a = a0 + bend * static_cast<float>(i) / N;
        nrm[i] = { -std::sin(a), std::cos(a) };
        if (i < N) axis[i + 1] = { axis[i].x + std::cos(a) * length / N, axis[i].y + std::sin(a) * length / N };
    }
    auto side = [&](int i, float v) {
        return Vector2{ axis[i].x + nrm[i].x * v, axis[i].y + nrm[i].y * v };
    };
    auto width = [&](int i) { return halfW * LeafShape(static_cast<float>(i) / N); };

    std::vector<Vector2> poly;
    for (int i = 0; i <= N; ++i) poly.push_back(side(i, width(i)));
    for (int i = N; i >= 0; --i) poly.push_back(side(i, -width(i)));
    const int idx = AddShape(sc, std::move(poly), Progress(start, synchronized ? 1.8f : 1.2f));
    const float spread = synchronized ? 1.6f : 1.5f;

    const bool flip = std::cos(a0) < 0.0f;
    // La bordure : du texte qui suit le contour.
    for (float v : { -0.90f, 0.90f }) {
        std::vector<Vector2> line;
        for (int i = 1; i < N; ++i) line.push_back(side(i, v * width(i)));
        TextAlong(sc, ja, line, flip, h, activePalette.stemDark, true, idx, start, spread);
    }
    // L'interieur : des lignes qui suivent la courbure de la feuille.
    const float rowSp = 1.25f * h;
    const int maxR = static_cast<int>(halfW / rowSp);
    for (int r = -maxR; r <= maxR; ++r) {
        std::vector<Vector2> line;
        for (int i = 0; i <= N; ++i)
            if (width(i) * 0.90f - 1.1f * h >= std::fabs(r * rowSp)) line.push_back(side(i, r * rowSp));
        TextAlong(sc, ja, line, flip, h, activePalette.stemLight, true, idx, start + (synchronized ? 0.0f : 0.3f), spread);
    }
}

// -----------------------------------------------------------------------------
// Tete de la rose : bordures et arcs de texte anglais
// -----------------------------------------------------------------------------
static float PetalShape(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    const float s = std::sin(PI_F * std::pow(u, 0.75f));
    return std::pow(std::max(0.0f, s), 0.55f);
}

static void BuildHead(Scene& sc, const Phrase& en, float bloom, float t, float breath) {
    constexpr int K = 16;
    for (int ring = 0; ring < RINGS; ++ring) {
        const int n = RING_COUNT[ring];
        const float open = SmoothStep(0.0f, 0.78f, bloom);
        const float Te = RING_TIP[ring] * (0.40f + 0.60f * open) * breath;
        const float b = 0.12f * Te;
        const float span = Te - b;
        const float r66 = b + span * 0.62f;
        const float hw = std::min(1.22f * PI_F * r66 / static_cast<float>(n), 0.62f * Te)
                       * (0.62f + 0.38f * open);
        const float h = 0.90f * RING_TEXT[ring];
        const float offset = 0.31f + 0.57f * static_cast<float>(ring);
        const Color inner = (ring % 2 == 0) ? ROSE_DEEP : ROSE_LIGHT;

        for (int j = 0; j < n; ++j) {
            const float theta0 = offset + TAU_F * static_cast<float>(j) / static_cast<float>(n);
            const float theta = theta0 + 0.012f * std::sin(t * 0.7f + j * 1.9f + ring);
            const Vector2 d = { std::cos(theta), std::sin(theta) };
            const Vector2 nr = { -d.y, d.x };

            auto center = [&](float u) {
                const float r = b + span * u;
                const float lat = PETAL_SWIRL * Te * u * u;
                return Vector2{ d.x * r + nr.x * lat, d.y * r + nr.y * lat };
            };
            auto edgePoint = [&](float u, float v) {
                const Vector2 c = center(u);
                const float w = v * hw * PetalShape(u) * (1.0f + PETAL_ASYM * v);
                return Vector2{ c.x + nr.x * w, c.y + nr.y * w };
            };

            std::vector<Vector2> poly;
            for (int q = 0; q <= K; ++q)
                poly.push_back(edgePoint(0.5f - 0.5f * std::cos(PI_F * q / K), -1.0f));
            for (int q = K - 1; q >= 1; --q)
                poly.push_back(edgePoint(0.5f - 0.5f * std::cos(PI_F * q / K), 1.0f));
            const float start = FlowerStart(activeStyle) + (activeStyle == 2 ? 1.25f * ring + 0.09f * j : 0.0f);
            const int idx = AddShape(sc, std::move(poly), Progress(start, 5.5f));

            // La bordure : du texte qui fait le tour du petale.
            std::vector<Vector2> rim;
            for (int q = 2; q <= 2 * K - 2; ++q) {
                const bool first = q <= K;
                const float u = 0.5f - 0.5f * std::cos(PI_F * (first ? q : 2 * K - q) / K);
                rim.push_back(edgePoint(u, first ? -0.90f : 0.90f));
            }
            TextAlong(sc, en, rim, std::sin(theta0) > 0.0f, h, ROSE_DARK, false, idx, start, 5.5f);

            // L'interieur : des arcs courbes autour du coeur.
            const bool flip = std::sin(theta0) > 0.0f;
            for (float s = 0.20f * span; s < 0.90f * span; s += 1.25f * h) {
                const float u = s / span;
                const float half = hw * PetalShape(u) * 0.90f - 1.1f * h;
                if (half <= 0.0f) continue;
                const Vector2 c = center(u);
                const float R = std::max(1.0f, std::hypot(c.x, c.y));
                const float phi = std::atan2(c.y, c.x);
                std::vector<Vector2> arc;
                for (int q = 0; q <= 8; ++q) {
                    const float a = phi + half * (q / 4.0f - 1.0f) / R;
                    arc.push_back({ R * std::cos(a), R * std::sin(a) });
                }
                TextAlong(sc, en, arc, flip, h, inner, false, idx, start, 5.5f);
            }
        }
    }
}

// -----------------------------------------------------------------------------
// Fond : grands cercles de texte pale autour de la rose
// -----------------------------------------------------------------------------
static void BuildBackground(Scene& sc, const Phrases& ph, float t) {
    int ring = 0;
    for (float R = 315.0f; R < 900.0f; R += 34.0f, ++ring) {
        const bool japanese = (ring % 2) == 1;
        const Phrase& p = japanese ? ph.ja : ph.en;
        const Color c = Alpha(japanese ? activePalette.background : ROSE_LIGHT, 0.45f);
        const float turn = t * 0.012f * (japanese ? -1.0f : 1.0f);   // les cercles tournent
        constexpr int ARCS = 12;
        for (int a = 0; a < ARCS; ++a) {
            std::vector<Vector2> line;
            for (int q = 0; q <= 10; ++q) {
                const float ang = turn + TAU_F * (a + 0.95f * q / 10.0f) / ARCS;
                line.push_back({ R * std::cos(ang), R * std::sin(ang) });
            }
            const bool flip = std::sin(TAU_F * (a + 0.5f) / ARCS + turn) > 0.0f;
            TextAlong(sc, p, line, flip, 10.0f, c, japanese, -1, 0.15f * ring, 1.5f);
        }
    }
}

struct LeafSpec {
    float s, angle, length, halfW, bend;
};

static constexpr std::array<LeafSpec, 3> LEAVES = { {
    { 0.40f, -0.21f, 215.0f, 44.0f, 0.80f },
    { 0.62f, 3.35f, 190.0f, 40.0f, -0.80f },
    { 0.84f, -0.14f, 130.0f, 30.0f, 0.70f }
} };

static void BuildScene(Scene& sc, const Phrases& ph, float bloom, float t) {
    sc.shapes.clear();
    sc.words.clear();

    const float breath = 1.0f + 0.012f * std::sin(t * 1.3f);

    BuildBackground(sc, ph, t);
    BuildStem(sc, ph.ja, t);
    int leafNo = 0;
    for (const LeafSpec& L : LEAVES) {
        BuildLeaf(sc, ph.ja, StemPoint(L.s, t), L.angle + 0.04f * std::sin(t * 0.9f + leafNo),
                  L.length, L.halfW, L.bend, 8.0f, 0.0f, true);
        ++leafNo;
    }

    const float open0 = SmoothStep(0.18f, 0.96f, bloom);
    const float outer = RING_TIP[0] * (0.40f + 0.60f * open0) * breath;
    constexpr std::array<float, 5> SEPAL_DEG = { 45.0f, 67.5f, 90.0f, 112.5f, 135.0f };
    for (size_t i = 0; i < SEPAL_DEG.size(); ++i) {
        const float a = SEPAL_DEG[i] * PI_F / 180.0f;
        const float bend = (SEPAL_DEG[i] < 85.0f) ? -0.55f : (SEPAL_DEG[i] > 95.0f ? 0.55f : 0.0f);
        const float len = outer * 0.55f;
        const Vector2 base = { std::cos(a) * outer * 0.60f, std::sin(a) * outer * 0.60f };
        BuildLeaf(sc, ph.ja, base, a, len, 0.17f * len, bend, 6.0f, FlowerStart(activeStyle), true);
    }

    BuildHead(sc, ph.en, bloom, t, breath);

    // A la fin, des mots courbes tombent comme des petales.
    const float appear = Progress(16.0f, 3.0f);
    if (appear <= 0.0f) return;
    const int top = static_cast<int>(sc.shapes.size()) - 1;
    for (int i = 0; i < 24; ++i) {
        const float fr = std::fmod(i * 0.6180339f, 1.0f);
        const float life = std::fmod((t - 16.0f) * (0.05f + 0.04f * fr) + i * 0.291f, 1.0f);
        const float x = (std::fmod(i * 0.7548777f, 1.0f) * 2.0f - 1.0f) * 460.0f
                      + 40.0f * std::sin(t * 0.8f + i);
        const float y = -360.0f + life * 960.0f;
        const float spin = 0.6f * std::sin(t * (0.6f + fr) + i);
        std::vector<Vector2> line;
        for (int q = 0; q <= 8; ++q) {
            const float a = spin - 2.2f + 1.3f * (q / 8.0f);
            line.push_back({ x + 38.0f * std::cos(a), y + 38.0f * std::sin(a) });
        }
        TextAlong(sc, ph.en, line, false, 6.5f, Alpha(ROSE_DEEP, appear), false, top, 16.0f, 0.0f);
    }
}

static void DrawDot(Vector2 p, float r, Color c) {
    DrawCircleSector(p, r, 0.0f, 360.0f, 12, c);
}

struct FrameGeometry {
    std::vector<Segment> segments;
    std::vector<Vector2> tips;
};

static FrameGeometry CompileFrame(const Phrases& phrases, float time, float bloom, float elapsed, int theme = 2, int style = 0) {
    g_time = time;
    activePalette = PALETTES[theme];
    activeStyle = style;
    FrameGeometry frame;
    Scene scene;
    scene.shapes.reserve(128);
    scene.words.reserve(5000);
    frame.segments.reserve(150000);
    segmentSink = &frame.segments;
    BuildScene(scene, phrases, bloom, elapsed);
    for (const Word& w : scene.words) {
        if (w.reveal > 0.0f) DrawWord(scene, w.japanese ? phrases.ja : phrases.en, w, frame.tips);
    }
    segmentSink = nullptr;
    return frame;
}

static void DrawGeometry(const FrameGeometry& frame, bool thin) {
    rlBegin(thin ? RL_LINES : RL_QUADS);
    for (const Segment& s : frame.segments) {
        rlColor4ub(s.color.r, s.color.g, s.color.b, s.color.a);
        if (thin) {
            rlVertex2f(s.a.x, s.a.y); rlVertex2f(s.b.x, s.b.y);
        } else {
            const float dx = s.b.x-s.a.x, dy = s.b.y-s.a.y;
            const float length = std::max(0.0001f, std::hypot(dx, dy));
            const float nx = -dy/length*0.625f, ny = dx/length*0.625f;
            rlVertex2f(s.a.x+nx, s.a.y+ny); rlVertex2f(s.b.x+nx, s.b.y+ny);
            rlVertex2f(s.b.x-nx, s.b.y-ny); rlVertex2f(s.a.x-nx, s.a.y-ny);
        }
    }
    rlEnd();
    for (const Vector2& p : frame.tips) DrawDot(p, 1.6f, ROSE_DARK);
}

enum class Action { Pause, Replay, Open, Close, Auto, Theme, Style };
struct Control { Rectangle bounds; const char* label; Action action; };

static std::array<Control, 7> Controls(int width, int height, bool paused, int theme, int style) {
    const float margin = 10.0f;
    const float gap = 6.0f;
    const float w = std::max(28.0f, (width - 2 * margin - 6 * gap) / 7.0f);
    const float y = static_cast<float>(height) - 48.0f;
    return {{
        {{margin, y, w, 36}, paused ? "Reprendre" : "Pause", Action::Pause},
        {{margin + (w+gap), y, w, 36}, "Rejouer", Action::Replay},
        {{margin + 2*(w+gap), y, w, 36}, "Ouvrir", Action::Open},
        {{margin + 3*(w+gap), y, w, 36}, "Fermer", Action::Close},
        {{margin + 4*(w+gap), y, w, 36}, "Auto", Action::Auto},
        {{margin + 5*(w+gap), y, w, 36}, theme == 0 ? "Bleue" : theme == 1 ? "Verte" : "Mixte", Action::Theme},
        {{margin + 6*(w+gap), y, w, 36}, style == 0 ? "Suite" : style == 1 ? "Ensemble" : "Etages", Action::Style}
    }};
}

static void DrawControls(const std::array<Control, 7>& controls, bool autoBloom, int width, int height, Vector2 origin) {
    const Vector2 rawMouse = GetMousePosition();
    const Vector2 mouse = {rawMouse.x-origin.x, rawMouse.y-origin.y};
    DrawRectangle(static_cast<int>(origin.x), static_cast<int>(origin.y)+height-60, width, 60, Color{24, 13, 23, 245});
    for (const Control& c : controls) {
        const bool hover = CheckCollisionPointRec(mouse, c.bounds);
        const bool active = c.action == Action::Auto && autoBloom;
        Rectangle bounds = c.bounds;
        bounds.x += origin.x; bounds.y += origin.y;
        DrawRectangleRounded(bounds, 0.22f, 8, hover || active ? Color{115, 39, 67, 255} : Color{61, 25, 43, 255});
        const int font = std::clamp(static_cast<int>(c.bounds.width / 7.5f), 10, 18);
        const int tw = MeasureText(c.label, font);
        DrawText(c.label, static_cast<int>(bounds.x + (bounds.width-tw)/2),
                 static_cast<int>(bounds.y + (bounds.height-font)/2), font, RAYWHITE);
    }
}

int RoseMain() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Rose 2D verte - I LOVE YOU / Aishiteru");
    if (!IsWindowReady()) return 1;
    // Use the display's native pixels without changing its video mode.
    ToggleBorderlessWindowed();
    SetTargetFPS(60);

    const Phrases phrases = MakePhrases();

    TraceLog(LOG_INFO, "Commandes : ESPACE pause | FLECHE DROITE accelerer | O ouvrir | F fermer | A auto | R recommencer");
    TraceLog(LOG_INFO, "Souris gauche : deplacer | Molette ou +/- : zoom | S : capture d'ecran");

    float bloom = 0.0f;
    float bloomTarget = 1.0f;
    float elapsed = 0.0f;
    float zoom = 1.0f;
    Vector2 pan = { 0.0f, 0.0f };
    std::array<Vector2, 110> stars{};
    for (size_t i = 0; i < stars.size(); ++i) {
        const float index = static_cast<float>(i + 1);
        stars[i] = {
            std::fmod(index * 0.6180339f, 1.0f),
            std::fmod(index * 0.7548777f, 1.0f)
        };
    }
    bool autoBloom = true;
    bool paused = false;
    int theme = 2;
    int style = 0;
    FrameGeometry geometry;
    std::future<FrameGeometry> pending;
    SetWindowMinSize(400, 400);
    RenderTexture2D canvas{};
    int canvasW = 0, canvasH = 0;
    bool redraw = true;
    bool compileNeeded = true;
    bool previousPaused = false;

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();
        bool keyPause = false, keyReplay = false, keyOpen = false, keyClose = false, keyAuto = false, keyShot = false, keyTheme = false, keyStyle = false;
        for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed()) {
            keyPause |= key == KEY_SPACE; keyReplay |= key == KEY_R;
            keyOpen |= key == KEY_O; keyClose |= key == KEY_F;
            keyAuto |= key == KEY_A; keyShot |= key == KEY_S;
            keyTheme |= key == KEY_C;
            keyStyle |= key == KEY_T;
        }
        const int screenW = GetScreenWidth(), screenH = GetScreenHeight();
        const int unit = std::max(1, std::min(screenW / 16, screenH / 9));
        const int sw = 16 * unit, sh = 9 * unit;
        const Vector2 origin = {static_cast<float>((screenW-sw)/2), static_cast<float>((screenH-sh)/2)};
        const auto controls = Controls(sw, sh, paused, theme, style);
        const Vector2 rawMouse = GetMousePosition();
        const Vector2 mouse = {rawMouse.x-origin.x, rawMouse.y-origin.y};
        const bool insideView = mouse.x >= 0 && mouse.x < sw && mouse.y >= 0 && mouse.y < sh;
        bool overControls = insideView && mouse.y >= sh - 60;
        bool changed = false;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && overControls) {
            for (const Control& c : controls) {
                if (!CheckCollisionPointRec(mouse, c.bounds)) continue;
                changed = true;
                switch (c.action) {
                case Action::Pause: paused = !paused; break;
                case Action::Replay:
                    elapsed = g_time = bloom = 0.0f; bloomTarget = 1.0f;
                    zoom = 1.0f; pan = {0, 0}; autoBloom = true; paused = false; break;
                case Action::Open: case Action::Close:
                    autoBloom = false; paused = false; g_time = std::max(g_time, 17.0f);
                    bloomTarget = c.action == Action::Open ? 1.0f : 0.0f; break;
                case Action::Auto: autoBloom = true; paused = false; break;
                case Action::Theme: theme = (theme + 1) % PALETTES.size(); break;
                case Action::Style: keyStyle = true; break;
                }
                break;
            }
        }
        if (keyPause) paused = !paused;
        if (keyTheme) { theme = (theme + 1) % PALETTES.size(); changed = true; }
        if (keyStyle) { style = (style + 1) % 3; keyReplay = true; }
        if (keyOpen) { autoBloom = false; paused = false; g_time = std::max(g_time, 17.0f); bloomTarget = 1.0f; }
        if (keyClose) { autoBloom = false; paused = false; g_time = std::max(g_time, 17.0f); bloomTarget = 0.0f; }
        if (keyAuto) { autoBloom = true; paused = false; bloomTarget = 1.0f; }
        if (keyReplay) {
            elapsed = 0.0f; g_time = 0.0f; bloom = 0.0f; bloomTarget = 1.0f;
            zoom = 1.0f; pan = { 0.0f, 0.0f };
            autoBloom = true; paused = false;
        }
        if (keyShot) TakeScreenshot("rose2d.png");

        if (!paused) {
            constexpr float ANIMATION_SPEED = 1.35f;
            elapsed += dt * ANIMATION_SPEED;
            g_time += dt * ANIMATION_SPEED * (IsKeyDown(KEY_RIGHT) ? 5.0f : 1.0f);
            if (autoBloom) bloom = Progress(FlowerStart(style), FlowerDuration(style));
            else {
                const float speed = dt * 0.20f * ANIMATION_SPEED;
                if (bloom < bloomTarget) bloom = std::min(bloomTarget, bloom + speed);
                else bloom = std::max(bloomTarget, bloom - speed);
            }
        }

        const bool zoomIn = IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD);
        const bool zoomOut = IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT);
        if (zoomIn != zoomOut) zoom *= 1.0f + (zoomIn ? 1.0f : -1.0f) * dt * 1.2f;
        const float wheel = !insideView || overControls ? 0.0f : GetMouseWheelMove();
        zoom *= 1.0f + wheel * 0.10f;
        zoom = std::clamp(zoom, 0.45f, 8.0f);

        Camera2D cam{};
        cam.zoom = (static_cast<float>(std::min(sw, sh)) / 1000.0f) * zoom;
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && insideView && !overControls && !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            const Vector2 delta = GetMouseDelta();
            pan.x -= delta.x / cam.zoom;
            pan.y -= delta.y / cam.zoom;
        }
        cam.offset = { sw * 0.5f, sh * HEAD_SCREEN_Y };
        cam.target = pan;
        if (canvasW != sw || canvasH != sh) {
            if (canvas.id != 0) UnloadRenderTexture(canvas);
            canvas = LoadRenderTexture(sw, sh);
            canvasW = sw; canvasH = sh; changed = true;
        }
        if (pending.valid() && pending.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            geometry = pending.get();
            redraw = true;
        }
        if (changed || paused != previousPaused || keyReplay || keyOpen || keyClose || keyAuto) compileNeeded = true;
        previousPaused = paused;
        if (!pending.valid() && (!paused || compileNeeded)) {
            const float timeSnapshot = g_time, bloomSnapshot = bloom, elapsedSnapshot = elapsed;
            const int themeSnapshot = theme, styleSnapshot = style;
            pending = std::async(std::launch::async, [&phrases, timeSnapshot, bloomSnapshot, elapsedSnapshot, themeSnapshot, styleSnapshot] {
                return CompileFrame(phrases, timeSnapshot, bloomSnapshot, elapsedSnapshot, themeSnapshot, styleSnapshot);
            });
            compileNeeded = false;
        }
        if (changed || IsMouseButtonDown(MOUSE_BUTTON_LEFT) || wheel != 0.0f ||
            zoomIn || zoomOut || IsWindowResized()) redraw = true;
        if (redraw && canvas.id != 0) {
        redraw = false;
        BeginTextureMode(canvas);
        ClearBackground(NIGHT_BG);
        for (size_t i = 0; i < stars.size(); ++i) {
            const float twinkle = 0.60f + 0.40f * (0.5f + 0.5f * std::sin(elapsed * 2.0f + i * 2.4f));
            const float radius = (i % 9 == 0) ? 1.5f : 0.8f;
            DrawCircleV({ stars[i].x * sw, stars[i].y * sh }, radius, Fade(RAYWHITE, twinkle));
        }

        BeginMode2D(cam);

        DrawGeometry(geometry, cam.zoom <= 1.04f);

        EndMode2D();
        EndTextureMode();
        }
        BeginDrawing();
        ClearBackground(NIGHT_BG);
        DrawTextureRec(canvas.texture, Rectangle{0, 0, static_cast<float>(canvasW), -static_cast<float>(canvasH)}, origin, WHITE);
        DrawControls(controls, autoBloom, sw, sh, origin);
        EndDrawing();
    }

    if (pending.valid()) pending.wait();
    if (canvas.id != 0) UnloadRenderTexture(canvas);
    CloseWindow();
    return 0;
}

#ifndef ROSE_GUI_SUBSYSTEM
int main() { return RoseMain(); }
#endif
