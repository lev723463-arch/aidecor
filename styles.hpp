#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
// Pure generator (no Geode): every decoration is a rotated, stretched square.
struct Rect { float x, y, w, h, rot; int color; int layer; int order = 0; int part = 0; };
// colors: 0 main, 1 accent, 2 detail, 3 block fill, 4 glow, 5 background
// 6 soft glow, 7 strong glow (translucent, additive)
enum Kind { Block, Spike, Saw, Orb, Pad, Portal, Slope };
struct Item { float x, y, rot; int kind; float w = 30, h = 30; bool fx = false, fy = false; };
enum Shape { Frame, Drop, Smile, Bulbs, Bolt, Ring, Line, Leaf, Bubble, Wave, Crack, Icicle, Sign, Sand,
    Star, Crystal, Horns, Halo, Gear, Flame, Plank, Brick, Candy, Cube, Grid, Glitch, Moss, Flake, Flower,
    Glyph, Flask, Cross, Hex, Eye, Garland, Planet, Cloud, Rays, Orbit, Anchor };
struct Style { char const* name; unsigned a, b, c; Shape block, spike, sky, extra; };
inline Style const STYLES[] = {
 {"Чёрная дыра TON 618",0xffaa33,0xfff0c0,0x221133,Line,Star,Orbit,Star}, {"Кровавый",0xa01420,0xff3a2a,0xff8a30,Frame,Drop,Drop,Flame},
 {"Весёлый",0x55caff,0xffffff,0xffd23a,Smile,Smile,Cloud,Rays}, {"Безумное время",0xff2bd6,0x2bf0ff,0xfff02b,Bulbs,Star,Rays,Garland},
 {"Безумие 2",0x36cfff,0xffffff,0x6a3cff,Bolt,Bolt,Bolt,Cross}, {"Безумие 3",0xff4f4f,0x4fff7a,0x4f9bff,Ring,Ring,Wave,Orbit},
 {"Лимбо 1",0xa23cff,0xf0d8ff,0x3a44f0,Line,Line,Halo,Line}, {"Джунгли",0x2f9e48,0x8fe05a,0xfff27a,Leaf,Leaf,Leaf,Bulbs},
 {"Под водой",0x18b6dd,0xbff4ff,0xff7a9c,Flower,Bubble,Rays,Bubble}, {"Тайдал: глубина",0x1c8cff,0xd8fbff,0x1040b8,Wave,Bubble,Wave,Drop},
 {"Неон",0xff42b8,0x42f5ff,0x7a2bff,Frame,Frame,Grid,Star}, {"Лава",0xff6a1f,0xffc22b,0x4a1205,Crack,Flame,Flame,Drop},
 {"Лёд",0x9beaff,0xffffff,0x4a8fd0,Icicle,Icicle,Flake,Crystal}, {"Киберпанк",0xc94cff,0x2bffd5,0xfff02b,Sign,Line,Sign,Glitch},
 {"Пустыня",0xe7b05d,0xfbe3a8,0xa86a2c,Sand,Sand,Sand,Orbit}, {"Гроза",0x829aff,0xfff58a,0x3a4266,Frame,Bolt,Cloud,Bolt},
 {"Космос",0x9873ff,0xffffff,0xff9a5a,Star,Star,Planet,Star}, {"Кристаллы",0x77edff,0xff9cf0,0xffffff,Crystal,Crystal,Crystal,Star},
 {"Демон",0xe83739,0x4a0a2a,0xff8a1f,Horns,Horns,Flame,Eye}, {"Ангел",0xffdf84,0xffffff,0x9ad8ff,Halo,Halo,Halo,Leaf},
 {"Токсин",0xa1ed36,0xe4ff8a,0x2f6a12,Bubble,Drop,Bubble,Drop}, {"Завод",0xc39b71,0x8d96a3,0x4a3a2a,Gear,Gear,Gear,Grid},
 {"Вулкан",0xff5225,0x8a8078,0x2a1a16,Flame,Crack,Sand,Flame}, {"Закат",0xff9578,0xff5fa2,0xffd27a,Line,Flame,Orbit,Cloud},
 {"Полярное сияние",0x53f6b2,0x6ab8ff,0xc07aff,Frame,Crystal,Wave,Flake}, {"Глубоководье",0x4484d8,0x7affe8,0xd07aff,Bubble,Halo,Eye,Bubble},
 {"Пиратский",0xc68a52,0xe8e0c8,0x5a3a20,Plank,Cross,Anchor,Wave}, {"Замок",0x9c9eac,0xffa83a,0x4a4c5c,Brick,Flame,Brick,Flame},
 {"Призрачный",0xb1aaff,0xe8e8ff,0x55508a,Eye,Eye,Cloud,Eye}, {"Конфетный",0xff84bb,0xffffff,0x7ae0d0,Candy,Candy,Candy,Cloud},
 {"Игрушечный",0xffc94a,0x4ab0ff,0xff5a5a,Cube,Smile,Cube,Bulbs}, {"Ретро",0x55ff99,0x2a8a55,0xff55c0,Grid,Cube,Cube,Grid},
 {"Глитч",0xff36a4,0x36fff0,0xffffff,Glitch,Glitch,Glitch,Line}, {"Золото",0xffcf45,0xfff3b0,0xb07a10,Crystal,Star,Rays,Star},
 {"Серебро",0xc8d7e3,0xffffff,0x6a7a88,Plank,Frame,Crystal,Line}, {"Лес",0x3f8a4a,0x8a5a34,0xff5a4a,Moss,Leaf,Flower,Moss},
 {"Осень",0xe88a35,0xc0432a,0xffd04a,Leaf,Drop,Cloud,Leaf}, {"Зима",0xc7e9ff,0xffffff,0x6aa0d8,Moss,Icicle,Flake,Cloud},
 {"Пустота",0x7753a8,0xc08aff,0x120820,Crack,Crack,Orbit,Crack}, {"Радуга",0xff4f6a,0xffd23a,0x3ac8ff,Wave,Flower,Halo,Cloud},
 {"Самурай",0xf17d98,0xffd0da,0x2a2a30,Flower,Cross,Planet,Flower}, {"Египет",0xe7b74f,0x2aa0a0,0x8a5a20,Glyph,Glyph,Orbit,Glyph},
 {"Лаборатория",0x60e6cf,0xffffff,0x8a6aff,Sign,Flask,Flask,Bubble}, {"Лазеры",0xff405e,0x40ff80,0x4060ff,Cross,Line,Cross,Grid},
 {"Сны",0xb5a5ff,0xffd8f0,0xfff2a0,Halo,Star,Cloud,Star}, {"Чёрно-белый",0xffffff,0x888888,0x111111,Grid,Frame,Hex,Cross},
 {"Водопад",0x53caff,0xe0f8ff,0x2a7ac0,Icicle,Drop,Icicle,Wave}, {"Пчелиный",0xffc928,0xfff0a0,0x3a2a08,Hex,Drop,Hex,Flower},
 {"Космический ужас",0x9964ca,0x6aff6a,0x1a0a2a,Eye,Horns,Eye,Planet}, {"Праздничный",0xff4fa0,0x4affb0,0xffe14a,Garland,Bulbs,Garland,Star},
 {"Лимбо 2",0x1e8cff,0xd8fbff,0x20e0e0,Line,Line,Halo,Line},
 {"Лимбо 3",0xff2a2a,0xfff0d0,0xff8a1e,Line,Line,Halo,Line},
 {"Тайдал: пляж",0x1677d8,0xffffff,0xffdf4a,Wave,Bubble,Wave,Drop},
 {"Тайдал: закат",0x0f8f9a,0xfff6c0,0xffc11e,Wave,Bubble,Wave,Drop},
};
inline bool isSea(int i) { return i == 9 || i == 52 || i == 53; }
inline bool isLimbo(int i) { return i == 6 || i == 50 || i == 51; }
inline constexpr int STYLE_COUNT = 54;
static_assert(sizeof(STYLES) / sizeof(STYLES[0]) == STYLE_COUNT);

// Draws shapes inside a box of half-size s around (cx, cy), rotated with the object.
struct Painter {
    std::vector<Rect>& out; float cx, cy, turn, s; int layer; int order = 0;
    void rect(float x, float y, float w, float h, int c, float rot = 0) {
        float t = -turn * 0.0174533f, X = x * s, Y = y * s;
        out.push_back({cx + X * std::cos(t) - Y * std::sin(t), cy + X * std::sin(t) + Y * std::cos(t), w * s, h * s, turn + rot, c, layer, order});
    }
    void line(float x1, float y1, float x2, float y2, int c, float w = .12f) {
        rect((x1 + x2) / 2, (y1 + y2) / 2, std::hypot(x2 - x1, y2 - y1), w, c, -std::atan2(y2 - y1, x2 - x1) * 57.29578f);
    }
    void arc(float x, float y, float rx, float ry, int c, float from = 0, float to = 360, int n = 8) {
        for (int i = 0; i < n; i++) {
            float a = (from + (to - from) * i / n) * .0174533f, b = (from + (to - from) * (i + 1) / n) * .0174533f;
            line(x + rx * std::cos(a), y + ry * std::sin(a), x + rx * std::cos(b), y + ry * std::sin(b), c);
        }
    }
    void path(std::initializer_list<float> p, int c, float w = .12f) {
        for (auto i = p.begin(); i + 3 < p.end(); i += 2) line(i[0], i[1], i[2], i[3], c, w);
    }
    void dot(float x, float y, float r, int c) { rect(x, y, r * 2, r * 2, c); rect(x, y, r * 2, r * 2, c, 45); }
    void shape(Shape k) {
        switch (k) {
        case Frame: path({-.9f,-.9f,.9f,-.9f,.9f,.9f,-.9f,.9f,-.9f,-.9f}, 0); path({-.5f,0,0,.5f,.5f,0,0,-.5f,-.5f,0}, 1, .07f); break;
        case Drop: rect(0,.9f,1.8f,.2f,0); for (float x : {-.6f,0.f,.55f}) { float e = x == 0 ? -.4f : .2f; line(x,.9f,x,e,1,.16f); dot(x,e,.16f,1); } break;
        case Smile: dot(-.35f,.25f,.13f,2); dot(.35f,.25f,.13f,2); arc(0,0,.55f,.55f,2,210,330,5); break;
        case Bulbs: for (int i = 0; i < 4; i++) { float x = (i % 2) ? .65f : -.65f, y = (i / 2) ? .65f : -.65f; dot(x,y,.2f,i%3); } dot(0,0,.25f,2); break;
        case Bolt: path({.2f,.95f,-.35f,.05f,.2f,.05f,-.25f,-.95f}, 1, .18f); path({-.9f,.5f,-.6f,.2f,-.9f,-.1f}, 0); break;
        case Ring: arc(0,0,.8f,.8f,0); arc(0,0,.5f,.5f,1); dot(0,0,.15f,2); break;
        case Line: path({-.9f,.75f,.9f,.75f}, 0, .06f); path({-.9f,-.75f,.9f,-.75f}, 0, .06f); path({-.4f,-.75f,.4f,.75f}, 1, .05f); break;
        case Leaf: path({-.9f,.9f,-.2f,.3f,.1f,-.4f,0,-.9f}, 0); rect(-.55f,.2f,.55f,.25f,1,35); rect(.4f,0,.55f,.25f,1,-35); rect(-.3f,-.6f,.45f,.2f,1,40); break;
        case Bubble: arc(-.3f,-.3f,.4f,.4f,0); arc(.4f,.35f,.25f,.25f,1,0,360,6); dot(.1f,.8f,.1f,1); break;
        case Wave: for (int row = 0; row < 2; row++) { float y = .35f - row * .7f; path({-.95f,y,-.5f,y+.3f,0,y,.5f,y+.3f,.95f,y}, row, .15f); } break;
        case Crack: path({-.9f,.6f,-.3f,.2f,-.45f,-.2f,.2f,-.35f,.35f,-.9f}, 1); path({-.3f,.2f,.3f,.45f,.9f,.3f}, 0); break;
        case Icicle: rect(0,.85f,1.9f,.3f,1); for (float x : {-.65f,-.1f,.5f}) { float e = x == -.1f ? -.5f : .05f; path({x-.2f,.75f,x,e,x+.2f,.75f}, 0); } break;
        case Sign: path({-.7f,-.4f,.7f,-.4f,.7f,.5f,-.7f,.5f,-.7f,-.4f}, 0); rect(-.15f,.2f,.8f,.12f,1); rect(.15f,-.1f,.6f,.12f,2); line(0,-.4f,0,-.95f,0); break;
        case Sand: arc(-.4f,-.8f,.7f,.5f,0,0,180,6); arc(.45f,-.85f,.55f,.35f,1,0,180,5); path({-.7f,.4f,.2f,.55f,.6f,.35f}, 1, .06f); break;
        case Star: path({-.7f,0,.7f,0}, 1); path({0,-.7f,0,.7f}, 1); path({-.35f,-.35f,.35f,.35f}, 0, .08f); path({-.35f,.35f,.35f,-.35f}, 0, .08f); break;
        case Crystal: path({0,.95f,.55f,0,0,-.95f,-.55f,0,0,.95f}, 0); path({0,.95f,.15f,0,0,-.95f}, 1, .07f); dot(-.75f,.7f,.1f,2); break;
        case Horns: path({-.4f,.3f,-.8f,.6f,-.75f,1.15f}, 0, .2f); path({.4f,.3f,.8f,.6f,.75f,1.15f}, 0, .2f); dot(0,-.1f,.2f,2); break;
        case Halo: arc(0,.7f,.65f,.2f,0); path({-.4f,0,-1,.45f,-.85f,-.2f,-.45f,-.2f}, 1); path({.4f,0,1,.45f,.85f,-.2f,.45f,-.2f}, 1); break;
        case Gear: arc(0,0,.55f,.55f,0); for (int i = 0; i < 4; i++) rect(0,0,1.7f,.2f,1,i*45.f); dot(0,0,.3f,2); break;
        case Flame: path({-.55f,-.8f,-.6f,-.1f,-.2f,-.3f,0,.9f,.3f,0,.55f,.3f,.55f,-.8f}, 0, .18f); dot(0,-.55f,.28f,1); break;
        case Plank: for (float y : {-.6f,0.f,.6f}) { rect(0,y,1.8f,.45f,y == 0 ? 2 : 0); dot(-.7f,y,.08f,1); dot(.7f,y,.08f,1); } break;
        case Brick: for (float y : {-.6f,0.f,.6f}) rect(0,y-.3f,1.9f,.08f,2); rect(-.3f,.6f,.08f,.6f,2); rect(.3f,0,.08f,.6f,2); rect(-.3f,-.6f,.08f,.6f,2); rect(0,.9f,1.9f,.1f,0); break;
        case Candy: arc(0,.25f,.5f,.5f,0); arc(0,.25f,.25f,.25f,1,0,360,6); line(0,-.25f,0,-.95f,1); path({-.3f,-.6f,.3f,-.4f}, 2); break;
        case Cube: path({-.7f,-.7f,.3f,-.7f,.3f,.3f,-.7f,.3f,-.7f,-.7f}, 0); path({-.7f,.3f,-.3f,.7f,.7f,.7f,.7f,-.3f,.3f,-.7f}, 1); line(.3f,.3f,.7f,.7f,1); break;
        case Grid: for (float v : {-.6f,0.f,.6f}) { rect(v,0,.06f,1.9f,1); rect(0,v,1.9f,.06f,1); } rect(-.3f,.3f,.45f,.45f,0); break;
        case Glitch: rect(-.2f,.55f,1.4f,.2f,0); rect(.35f,.15f,1.1f,.12f,1); rect(-.4f,-.2f,.7f,.3f,2); rect(.15f,-.65f,1.5f,.1f,0); break;
        case Moss: rect(0,.85f,1.95f,.28f,0); for (float x : {-.7f,-.2f,.45f}) rect(x,.62f,.25f,.3f,0); rect(.55f,1.15f,.12f,.35f,1); rect(.55f,1.35f,.5f,.18f,2); break;
        case Flake: for (int i = 0; i < 3; i++) rect(0,0,1.5f,.1f,1,i*60.f); arc(0,0,.4f,.4f,0,0,360,6); break;
        case Flower: for (int i = 0; i < 5; i++) { float a = i * 1.2566f; dot(.38f*std::cos(a),.38f*std::sin(a),.2f,i%2); } dot(0,0,.18f,2); break;
        case Glyph: arc(0,.5f,.28f,.3f,0,0,360,6); line(0,.2f,0,-.85f,0); line(-.45f,0,.45f,0,0); path({-.9f,-.5f,-.6f,-.3f,-.9f,-.1f}, 1); path({.6f,-.6f,.9f,-.6f,.75f,-.2f,.6f,-.6f}, 1); break;
        case Flask: path({-.2f,.85f,-.2f,.25f,-.65f,-.75f,.65f,-.75f,.2f,.25f,.2f,.85f}, 1); rect(0,-.55f,.85f,.3f,0); dot(0,0,.1f,2); break;
        case Cross: path({-.9f,-.9f,.9f,.9f}, 0, .1f); path({-.9f,.9f,.9f,-.9f}, 1, .1f); dot(0,0,.2f,2); break;
        case Hex: arc(0,0,.85f,.85f,0,0,360,6); arc(0,0,.45f,.45f,1,0,360,6); break;
        case Eye: arc(0,0,.8f,.45f,0); dot(0,0,.25f,1); rect(0,0,.1f,.45f,2); break;
        case Garland: path({-.95f,.85f,-.3f,.45f,.3f,.45f,.95f,.85f}, 1, .06f); dot(-.6f,.5f,.16f,0); dot(0,.25f,.16f,2); dot(.6f,.5f,.16f,1); break;
        case Planet: dot(0,0,.45f,2); arc(0,0,.95f,.25f,0); dot(.75f,.65f,.1f,1); break;
        case Cloud: dot(-.45f,0,.28f,1); dot(0,.2f,.4f,1); dot(.45f,0,.28f,1); rect(0,-.15f,1.3f,.3f,1); break;
        case Rays: for (int i = 0; i < 5; i++) { float x = -.8f + i * .4f; line(0,1,x*1.4f,-1,i%2?1:2,.07f); } break;
        case Orbit: dot(0,0,.35f,2); arc(0,0,1,.3f,0,0,360,14); arc(0,0,.75f,.2f,1,0,360,12); arc(0,0,.5f,.5f,0,0,360,10); break;
        case Anchor: arc(0,.65f,.2f,.2f,1,0,360,6); line(0,.45f,0,-.7f,1); line(-.4f,.2f,.4f,.2f,1); arc(0,-.15f,.65f,.6f,1,200,340,6); break;
        }
    }
};

inline unsigned mix(unsigned x, unsigned y, float t) {
    unsigned r = 0;
    for (int sh : {16, 8, 0}) r |= unsigned(((x >> sh) & 255) * (1 - t) + ((y >> sh) & 255) * t) << sh;
    return r;
}
inline unsigned colorOf(int style, int k) {
    // 10+: fixed banner palette: white, turquoise, sand, night, sky, sea
    static constexpr unsigned banner[] = {0xffffff, 0x25d9d0, 0xffdd8a, 0x07102e, 0x6fd0ff, 0x0b6fb8};
    if (k >= 10) return banner[k - 10];
    auto const& s = STYLES[style];
    if (style == 1 && k >= 3 && k <= 5) return k == 3 ? 0x060102 : k == 4 ? 0x33060a : 0x0c0203; // near black
    if (style == 9 && k >= 3 && k <= 5) return k == 3 ? 0x06205a : k == 4 ? 0x0a3a90 : 0x03103a;
    if (style == 52 && k >= 3 && k <= 5) return k == 3 ? 0xc8f2ff : k == 4 ? 0x43bdee : 0x8ee6ff; // bright day
    if (style == 53 && k >= 3 && k <= 5) return k == 3 ? 0x1c5a66 : k == 4 ? 0xe8862a : 0xf6c24a; // golden evening
    if (k == 0 || k >= 6) return s.a;
    if (k == 1) return s.b;
    if (k == 2) return s.c;
    if (k == 3) return mix(s.a, 0x05050c, .72f);
    if (k == 4) return mix(s.a, 0x05050c, .45f);
    if (style == 9) return 0x03103a; // deep sea
    if (style == 6) return 0x0e0426; // violet night
    if (style == 50) return 0x031030;
    if (style == 51) return 0x1e0404;
    if (style == 2) return 0x2a8fe0; // blue sky for the cheerful style
    return mix(s.c, 0x05050c, .82f);
}

// Own compositions in the mood of the two levels: deep-sea foam, and neon squares.
// One Limbo piece; real objects and decoys use the very same drawing.
inline void limboPiece(std::vector<Rect>& out, float x, float y, float rot, int type, int v, int layer) {
    // few squares per piece: the editor and the game choke on thousands of tiny parts
    Painter p{out, x, y, rot, 15, layer};
    int c = v % 3 == 0 ? 2 : 0;
    switch (type) {
    case 0: // tile: coloured square, dark middle, icon
        p.rect(0, 0, 1.95f, 1.95f, c); p.order = 1; p.rect(0, 0, 1.6f, 1.6f, 3); p.order = 2;
        switch (v % 4) {
        case 0: p.line(-.5f,-.5f,.5f,.5f, 1, .18f); break;
        case 1: p.line(-.5f,-.5f,.5f,.5f, 1, .16f); p.line(-.5f,.5f,.5f,-.5f, 1, .16f); break;
        case 2: p.rect(0,0,.6f,.6f, 1); break;
        default: p.rect(0,.2f,.22f,.7f, 1); p.rect(0,-.55f,.22f,.22f, 1); break;
        }
        break;
    case 1: // spike
        p.order = 2; p.path({-.9f,-.9f,0,.9f,.9f,-.9f,-.9f,-.9f}, c, .2f); p.rect(0, -.35f, .25f, .25f, 1); break;
    case 2: // ring
        p.rect(0,0,1.25f,1.25f, c); p.rect(0,0,1.25f,1.25f, c, 45); p.order = 1; p.rect(0,0,.8f,.8f, 3, 22); p.order = 2; p.rect(0,0,.35f,.35f, 1, 45); break;
    case 3: // gear
        p.rect(0,0,1.9f,.35f, c); p.rect(0,0,.35f,1.9f, c); p.order = 1; p.rect(0,0,1.05f,1.05f, c, 45); p.order = 2; p.rect(0,0,.4f,.4f, 1); break;
    default: // shard
        p.path({-.7f,-.5f,0,.7f,.7f,-.3f,-.7f,-.5f}, c, .2f); break;
    }
}
inline void themedBackground(std::vector<Rect>& out, bool sea, float left, float low, float high, int columns) {
    float tall = high - low;
    for (int n = 0; n < columns; n++) {
        float x = left + n * 150 + 75;
        out.push_back({x, (low + high) / 2, 151, tall, 0, 5, -3, -40});
        if (sea) {
            out.push_back({x - 40, (low + high) / 2, 34, tall, 0, 6, -3, -30}); // light column
            out.push_back({x - 40, (low + high) / 2, 8, tall, 0, 6, -3, -29});
        }
        if (sea) {
            // flower gears
            for (int f = 0; f < 2; f++) {
                float r = f ? 17.f : 30.f;
                Painter g{out, x + (f ? -45.f : 30.f), low + tall * (f ? .74f : .27f) + (n % 3) * 9, 0, r, -3, -15};
                for (int k = 0; k < 6; k++) g.rect(0, 0, 2.2f, .34f, 4, k * 30.f);
                g.order = -14; g.arc(0, 0, .65f, .65f, 0, 0, 360, 10);
                g.order = -13; g.dot(0, 0, .3f, 3); g.dot(0, 0, .12f, 1);
            }
            // foam along the floor and the ceiling
            for (int k = 0; k < 8; k++) {
                float fx = x - 66 + k * 19.f, h = 10.f + ((n * 3 + k * 5) % 4) * 5;
                for (float edge : {low, high}) {
                    out.push_back({fx, edge, h + 6, h + 6, 45, 0, -1, -6});
                    out.push_back({fx + 5, edge, h, h, 45, 1, -1, -5});
                }
                out.push_back({fx + 8, low + 30 + (k * 37 + n * 17) % 50, 4, 4, 45, 1, -3, -8});
            }
        } else {
            // almost every cell is filled, so the real path hides in the crowd
            for (int col = 0; col < 4; col++) for (int row = 0; low + 15 + row * 32 < high; row++) {
                int h = (n * 131 + col * 57 + row * 29 + col * row * 13) % 97;
                if (h % 23 == 0) continue;
                float px = x - 75 + 18.75f + col * 37.5f, py = low + 15 + row * 32.f;
                int type = h % 11 < 5 ? 0 : 1 + h % 4;
                size_t first = out.size();
                limboPiece(out, px, py, type == 1 || type == 4 ? (h % 4) * 90.f : 0, type, h, -1);
                for (size_t i = first; i < out.size(); i++) out[i].part = 4 + h % 2;
                if (h % 9 == 0) {
                    Painter big{out, px, py, 0, 21, -1, 5};
                    first = out.size();
                    big.path({-1,-1,1,-1,1,1,-1,1,-1,-1}, 1, .14f);
                    for (size_t i = first; i < out.size(); i++) out[i].part = 6;
                }
            }
        }
    }
}
inline void themedBlock(std::vector<Rect>& out, bool sea, float x, float y, int variant) {
    Painter p{out, x, y, 0, 15, 5, 3};
    p.rect(0, 0, 1.56f, 1.56f, 3); // clean plate over the generic ornament
    p.order = 4;
    if (sea) {
        p.path({-.6f,-.6f,.6f,-.6f,.6f,.6f,-.6f,.6f,-.6f,-.6f}, 0, .14f);
        if (variant % 2) p.path({-.45f,-.2f,0,.3f,.45f,-.2f}, 1, .16f);
        else { p.dot(0, 0, .2f, 0); p.dot(0, 0, .08f, 1); }
        return;
    }
    p.path({-.66f,-.66f,.66f,-.66f,.66f,.66f,-.66f,.66f,-.66f,-.66f}, variant % 2 ? 2 : 0, .14f);
    switch (variant % 4) {
    case 0: p.line(-.4f, -.4f, .4f, .4f, 1, .14f); break;
    case 1: p.path({-.38f,-.3f,.38f,-.3f,0,.4f,-.38f,-.3f}, 1, .1f); break;
    case 2: p.rect(0, 0, .5f, .5f, 0); p.dot(0, 0, .09f, 1); break;
    default: p.path({-.4f,0,.4f,0}, 1, .12f); p.path({0,-.4f,0,.4f}, 1, .12f); break;
    }
}

// Filled blocks with glowing edges, filled spikes, rings around saws/orbs/portals and a background.
inline std::vector<Rect> generate(std::vector<Item> const& items, int index) {
    std::vector<Rect> out;
    if (items.empty() || index < 0 || index >= STYLE_COUNT) return out;
    auto const& st = STYLES[index];
    float x1 = items[0].x, x2 = x1, y1 = items[0].y, y2 = y1;
    for (auto const& i : items) {
        x1 = std::min(x1, i.x); x2 = std::max(x2, i.x);
        y1 = std::min(y1, i.y); y2 = std::max(y2, i.y);
    }
    float left = x1 - 150, right = x2 + 150, low = std::max(0.f, y1 - 90), high = y2 + 180;
    bool sea = isSea(index), limbo = isLimbo(index), blood = index == 1;
    if (limbo) { low = 0; high = std::max(y2 + 210, 330.f); }
    int columns = int((right - left) / 150) + 1;
    auto put = [&](float x, float y, float w, float h, int c, int layer, int order, float rot = 0) {
        out.push_back({x, y, w, h, rot, c, layer, order});
    };
    if (limbo) themedBackground(out, false, left, low, high, columns);
    // colours 10 white, 12 sand, 13 night are the fixed banner palette
    for (int n = 0; sea && n < columns; n++) {
        float x = left + n * 150 + 75, tall = high - low, mid = low + tall / 2;
        put(x, mid, 151, tall, 5, -3, -40);
        auto mine = [&](float px, float py, float r, int body) { // spiky sea mine
            for (int k = 0; k < 3; k++) put(px, py, r * 1.5f, r * 1.5f, body, -3, -14, k * 30.f);
            put(px, py, r * .8f, r * .8f, 0, -3, -13, 45);
            put(px, py, r * .3f, r * .3f, 1, -3, -12, 45);
        };
        auto panel = [&](float px, float py, float h, int face) { // ornamented pillar
            put(px, py, 30, h, 0, -3, -18); put(px, py, 24, h - 6, face, -3, -17);
            for (float dy = -h / 2 + 16; dy < h / 2 - 8; dy += 24) put(px, py + dy, 10, 10, 2, -3, -16, 45);
            put(px, py + h / 2 + 8, 16, 16, 1, -3, -19, 45);
        };
        if (index == 9) {
            // waterfall of light every third column
            if (n % 3 == 1) {
                put(x + 20, mid, 30, tall, 6, -3, -30); put(x + 20, mid, 16, tall, 1, -3, -29);
                for (int k = 0; k < int(tall / 34); k++) put(x + 20, low + 20 + k * 34, 17, 17, 0, -3, -28, 45);
            }
            panel(x - 40, low + 45 + (n * 37) % 90, 70 + (n * 23) % 40, 3);
            mine(x + 52, high - 55 - (n * 41) % 70, 26, 4);
            // black coral on the floor and the ceiling
            for (int k = 0; k < 5; k++) {
                float a = 22.f + (n * 29 + k * 41) % 30, px = x - 60 + k * 30.f;
                put(px, low + 4, a, a, 13, -1, -7, 45);
                put(px + 12, high - 4, a + 6, a + 6, 13, -1, -7, 45);
                if (k % 2 == 0) put(px, low + a * .7f + 8, 3, 3, 1, -1, -6, 45);
            }
        } else if (index == 52) {
            put(x, low + tall * .28f, 151, tall * .2f, 4, -3, -36);        // sea
            put(x, low + tall * .38f, 151, 4, 10, -3, -35);                // horizon foam
            put(x, low + 18, 151, 40, 12, -3, -34);                        // sand
            for (int k = 0; k < 3; k++) put(x - 50 + k * 50.f, low + 34, 36, 36, 12, -3, -33, 45);
            if (n % 2 == 0) for (int k = 0; k < 3; k++) put(x - 25 + k * 25.f, high - 40 - (k == 1) * 8, 30, 20, 10, -3, -25);
            if (n % 4 == 1) for (int k = 0; k < 4; k++) put(x + 30, high - 75, 40, 40, 2, -3, -24, k * 22.5f);
            panel(x - 35, low + 60 + (n * 31) % 80, 80 + (n * 17) % 40, 3);
            mine(x + 40, low + tall * .55f + (n * 43) % 50 - 25, 24, 13);
        } else {
            put(x, low + tall * .78f, 151, tall * .24f, 12, -3, -37);      // glow bands
            put(x, low + tall * .3f, 151, tall * .3f, 4, -3, -36);
            if (n % 2 == 0) for (int k = 0; k < 4; k++) put(x + 10, high - 70, 52, 52, 10, -3, -30, k * 22.5f); // low sun
            panel(x - 30, low + 55 + (n * 47) % 90, 75, 3);
            mine(x + 42, high - 60 - (n * 29) % 80, 25, 3);
            for (int k = 0; k < 4; k++) { // dark reef with golden crystals
                float a = 34.f + (n * 29 + k * 41) % 24, px = x - 56 + k * 38.f;
                put(px, low + 2, a, a, 13, -1, -7, 45);
                if (k % 2 == n % 2) { put(px, low + a * .7f + 10, 10, 26, 2, -1, -6); put(px, low + a * .7f + 24, 8, 8, 1, -1, -5, 45); }
            }
        }
        for (int k = 0; k < 3; k++)
            put(x - 70 + (n * 53 + k * 41) % 140, low + 50 + (n * 29 + k * 67) % int(tall - 60), 5, 5, 10, -3, -9, 45);
    }
    for (int n = 0; !sea && !limbo && n < columns; n++) {
        float x = left + n * 150 + 75, tall = high - low;
        put(x, (low + high) / 2, 151, tall, 5, -3, -40);
        if (!blood) {
        float beam = tall * (.35f + .1f * ((n * 7 + index) % 5));
        put(x - 35, high - beam / 2, 26, beam, 6, -3, -30);
        put(x - 35, high - beam / 2, 6, beam, 4, -3, -29);
        // two rows of jagged mountains for depth
        for (int k = 0; k < 2; k++) {
            float h = 50.f + ((n * 37 + k * 53 + index * 11) % 80);
            float px = x - 40 + k * 75.f;
            put(px, low + h / 2 - 15, h * .7f, h * .7f, k ? 3 : 4, -3, -26 + k, 45);
            put(px, low + h / 2 - 15 + h * .35f, 8, 8, k ? 0 : 1, -3, -20, 45);
        }
        for (int k = 0; k < 3; k++) {
            float size = 4.f + k * 2;
            put(x - 70 + ((n * 53 + k * 41) % 140), low + 70 + ((n * 29 + k * 67 + index) % int(tall - 80)), size, size, k % 2 ? 1 : 2, -3, -10, 45);
        }
        }
        if (blood) {
            // red backlight behind black silhouettes
            if (n % 2 == 0) for (float size : {150.f, 95.f}) put(x, low + tall * .55f, size, size, 6, -3, -35, 45);
            // thorns grow from the ceiling and the floor, uneven on purpose
            put(x, high - 6, 151, 16, 3, -1, -8);
            put(x, low + 2, 151, 10, 3, -1, -8);
            for (int k = 0; k < 5; k++) {
                float a = 24.f + ((n * 29 + k * 41) % 34), b = 14.f + ((n * 43 + k * 23) % 24), px = x - 60 + k * 30.f;
                put(px, high - 12, a, a, 3, -1, -7, 45);
                put(px + 9, low + 6, b, b, 3, -1, -7, 45);
            }
            // thin hanging blades with a dim tip
            for (int k = 0; k < 2; k++) {
                float len = 50.f + ((n * 37 + k * 61) % 90), px = x - 42 + k * 70.f;
                put(px, high - len / 2, 9, len, 3, -3, -22);
                put(px - 5, high - len / 2, 1.5f, len, 4, -3, -21);
                put(px + 5, high - len / 2, 1.5f, len, 4, -3, -21);
                put(px, high - len, 11, 11, 0, -3, -20, 45);
            }
            // embers
            for (int k = 0; k < 4; k++) {
                float px = x - 70 + ((n * 53 + k * 41) % 140), py = low + 40 + ((n * 29 + k * 67) % int(tall - 60));
                put(px, py, 3.5f, 3.5f, k % 2 ? 2 : 1, -3, -9, 45);
                put(px, py, 13, 13, 6, -3, -10, 45);
            }
            // a demon watching from the dark
            if (n % 4 == 1) {
                float hy = low + tall * .62f;
                put(x, hy, 74, 58, 3, -3, -15); put(x, hy - 28, 52, 52, 3, -3, -15, 45);
                for (int side : {-1, 1}) {
                    put(x + side * 40, hy + 34, 12, 52, 3, -3, -15, side * 35.f);
                    put(x + side * 17, hy + 6, 17, 7, 1, -3, -12, side * -18.f);
                    put(x + side * 17, hy + 6, 30, 22, 6, -3, -13);
                    put(x + side * 17, hy + 6, 7, 3, 2, -3, -11, side * -18.f);
                }
                for (int k = -2; k <= 2; k++) put(x + k * 11.f, hy - 22, 7, 7, 4, -3, -14, 45);
            }
                } else {
            Painter p{out, x, y2 + (n % 2 ? 135.f : 105.f), 0, 30, -3, -5};
            p.shape(n % 2 ? st.extra : st.sky);
        }
    }
    auto hasBlock = [&](float x, float y) {
        return std::any_of(items.begin(), items.end(), [&](Item const& i) {
            return i.kind == Block && std::abs(i.x - x) < 8 && std::abs(i.y - y) < 8;
        });
    };
    for (auto const& i : items) {
        int column = int(std::abs(i.x) / 30), look = column * 7 + int(std::abs(i.y) / 30) * 3;
        if (limbo && (i.kind == Block || i.kind == Spike)) {
            limboPiece(out, i.x, i.y, i.rot, i.kind == Spike, look, 5);
            continue;
        }
        if (sea && i.kind == Block) {
            put(i.x, i.y, 30.2f, 30.2f, 3, 5, 0);
            if (look % 2) { put(i.x, i.y, 17, 17, 0, 5, 1, 45); put(i.x, i.y, 9, 9, index == 9 ? 1 : 2, 5, 2, 45); }
            else { put(i.x, i.y, 20, 20, 4, 5, 1); put(i.x, i.y, 8, 8, 1, 5, 2, 45); }
            for (auto [dx, dy] : {std::pair{0, 1}, {0, -1}, {1, 0}, {-1, 0}}) {
                if (hasBlock(i.x + dx * 30.f, i.y + dy * 30.f)) continue;
                put(i.x + dx * 13.5f, i.y + dy * 13.5f, dx ? 3.f : 30.f, dy ? 3.f : 30.f, 1, 5, 4);
                put(i.x + dx * 16.5f, i.y + dy * 16.5f, dx ? 4.f : 30.f, dy ? 4.f : 30.f, 0, 5, 3);
                put(i.x + dx * 21.f, i.y + dy * 21.f, dx ? 8.f : 30.f, dy ? 8.f : 30.f, 6, -1, -2);
            }
            continue;
        }
        if (blood && i.kind == Block) {
            put(i.x, i.y, 30.2f, 30.2f, 3, 5, 0);
            if (look % 4 == 0) { put(i.x, i.y, 16, 16, 4, 5, 1, 45); put(i.x, i.y, 9, 9, 3, 5, 2, 45); }
            else if (look % 4 == 2) put(i.x, i.y, 30, 2.2f, 4, 5, 1, -45);
            for (auto [dx, dy] : {std::pair{0, 1}, {0, -1}, {1, 0}, {-1, 0}}) {
                if (hasBlock(i.x + dx * 30.f, i.y + dy * 30.f)) continue;
                put(i.x + dx * 14.f, i.y + dy * 14.f, dx ? 2.f : 30.f, dy ? 2.f : 30.f, 0, 5, 3);
                put(i.x + dx * 17.f, i.y + dy * 17.f, dx ? 9.f : 30.f, dy ? 9.f : 30.f, 6, -1, -2);
                if (dy == -1 && column % 3 == 1) { put(i.x, i.y - 24, 2, 18, 0, 5, 3); put(i.x, i.y - 34, 5, 5, 1, 5, 4, 45); }
            }
            continue;
        }
        if (blood && i.kind == Spike) {
            Painter p{out, i.x, i.y, i.rot, 15, 5};
            for (int row = 0; row < 4; row++) p.rect(0, -.72f + row * .46f, 1.65f - row * .44f, .48f, 3);
            p.order = 2; p.path({-.95f,-.95f,0,.95f,.95f,-.95f}, 0, .14f); p.rect(0, -.3f, .22f, .22f, 1, 45);
            p.layer = -1; p.order = -2; p.rect(0, -.1f, 1.5f, 1.5f, 6, 45);
            continue;
        }
        if (i.kind == Block) {
            Painter p{out, i.x, i.y, i.rot, 15, 5};
            p.rect(0, 0, 2, 2, 3);
            p.order = 1; p.rect(0, -.35f, 1.75f, 1.05f, 4); p.rect(-.2f, .55f, 1.2f, .14f, 1);
            p.order = 2;
            if (look % 3 == 0) { p.s = 8; p.shape(st.block); p.s = 15; }
            else if (look % 3 == 1) { p.rect(0, 0, .8f, .8f, 6, 45); p.rect(0, 0, .42f, .42f, 0, 45); }
            else { p.rect(-.55f, -.55f, .2f, .2f, 1, 45); p.rect(.55f, -.55f, .2f, .2f, 1, 45); p.rect(0, -.1f, 1.1f, .14f, 0, -35); }
            for (auto [dx, dy] : {std::pair{0, 1}, {0, -1}, {1, 0}, {-1, 0}}) {
                if (hasBlock(i.x + dx * 30.f, i.y + dy * 30.f)) continue;
                Painter edge{out, i.x, i.y, 0, 15, 5, 5};
                edge.rect(dx * .9f, dy * .9f, dx ? .2f : 2, dy ? .2f : 2, 0);
                edge.layer = -1; edge.order = -2; edge.rect(dx * 1.25f, dy * 1.25f, dx ? .5f : 2, dy ? .5f : 2, 6);
                // blood runs down from open bottoms, small crystals grow on open tops
                if (dy == -1 && blood) {
                    float len = .4f + (column % 3) * .45f;
                    edge.layer = 5; edge.rect(.3f, -1 - len / 2, .22f, len, 0); edge.rect(.3f, -1 - len, .36f, .36f, 1, 45);
                } else if (dy == 1 && column % 2 == 0) {
                    edge.rect(-.3f, 1.25f, .34f, .34f, 1, 45);
                }
            }
        } else if (i.kind == Spike) {
            Painter p{out, i.x, i.y, i.rot, 15, 5};
            for (int row = 0; row < 4; row++) p.rect(0, -.72f + row * .46f, 1.65f - row * .44f, .48f, row < 2 ? 4 : 3);
            p.order = 2;
            p.path({-.95f,-.95f,0,.95f,.95f,-.95f}, 0, .2f);
            p.line(-.95f, -.95f, .95f, -.95f, 1, .14f);
            p.rect(0, .95f, .26f, .26f, 1, 45);
            p.layer = -1; p.order = -2; p.rect(0, -.1f, 1.7f, 1.7f, 6, 45);
        } else if (i.kind == Slope) {
            float hw = i.w / 2, hh = i.h / 2, mx = i.fx ? -1.f : 1.f, my = i.fy ? -1.f : 1.f;
            Painter p{out, i.x, i.y, i.rot, 1, 5};
            auto seg = [&](float ax, float ay, float bx, float by, int c, float width) {
                p.line(ax * mx, ay * my, bx * mx, by * my, c, width);
            };
            int n = std::max(5, int(i.w / 6));
            for (int k = 0; k < n; k++) {
                float cw = i.w / n, x = -hw + cw * (k + .5f), h = i.h * (k + .5f) / n;
                p.rect(x * mx, (-hh + h / 2) * my, cw + .3f, h, 3);
            }
            p.order = 3; seg(-hw, -hh, hw, hh, 0, 3.2f); seg(-hw, -hh, hw, -hh, 0, 1.8f); seg(hw, -hh, hw, hh, 0, 1.8f);
            p.order = 4; seg(-hw + 3, -hh + .5f, hw - .5f, hh - 3, 1, 1.2f);
            p.layer = -1; p.order = -2; seg(-hw, -hh, hw, hh, 7, 9);
        } else if (i.kind == Pad) {
            Painter p{out, i.x, i.y, i.rot, 15, -1};
            p.rect(0, .3f, 2.2f, 1.6f, 6);
            p.order = 1; p.rect(0, -.3f, 2.3f, .16f, 0);
            for (int k = 0; k < 2; k++) p.path({-.6f, .6f + k * .6f, 0, 1.f + k * .6f, .6f, .6f + k * .6f}, k, .14f);
        } else {
            float r = i.kind == Saw ? 34 : i.kind == Portal ? 46 : 22;
            Painter p{out, i.x, i.y, 0, r, -1};
            p.rect(0, 0, 1.45f, 1.45f, 6, 45);
            p.order = 1; p.arc(0, 0, 1.05f, 1.05f, 0, 0, 360, 10);
            for (int k = 0; k < 4; k++) {
                float a = k * 1.5708f + .7854f;
                p.rect(1.3f * std::cos(a), 1.3f * std::sin(a), .2f, .2f, k % 2 ? 2 : 1, 45);
            }
        }
    }
    return out;
}

// Title cards inspired by popular levels (own designs, not copies of their art).
struct Intro { char const* title; char const* author; int style; Shape motif; };
inline Intro const INTROS[] = {
    {"LIMBO", "MindCap", 6, Cross}, {"TIDAL WAVE", "OniLink", 9, Wave}, {"TON 618", "", 0, Orbit},
    {"CRAZY II", "DavJT", 4, Bolt}, {"CRAZY III", "DavJT", 5, Ring}, {"BLOODBATH", "Riot", 1, Drop},
    {"SLAUGHTERHOUSE", "icedcave", 18, Horns}, {"ACHERON", "ryamu", 28, Eye},
};
inline constexpr int INTRO_COUNT = 8;

// 5x7 pixel letters, one row per number
inline int const* glyph(char c) {
    static constexpr char const* keys = "ABCDEGHILMNORSTUVWYZ168";
    static constexpr int rows[][7] = {
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},
        {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},
        {17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
        {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
        {4,12,4,4,4,4,14},{14,16,16,30,17,17,14},{14,17,17,14,17,17,14},
    };
    for (int i = 0; keys[i]; i++) if (keys[i] == c) return rows[i];
    return nullptr;
}

inline std::vector<Rect> introCard(int index, float x, float y) {
    std::vector<Rect> out;
    if (index < 0 || index >= INTRO_COUNT) return out;
    auto const& in = INTROS[index];
    int len = 0; while (in.title[len]) len++;
    float cell = std::min(9.f, 400.f / (len * 6)), width = len * 6 * cell - cell;
    auto put = [&](float px, float py, float w, float h, int c, int layer, int order, float rot = 0) {
        out.push_back({x + px, y + py, w, h, rot, c, layer, order});
    };
    put(0, 0, 480, 240, 5, -3, -40);
    for (int k = 0; k < 16; k++) put(0, 0, 440, 3, 6, -3, -30, k * 11.25f); // burst
    for (float side : {-1.f, 1.f}) {
        put(0, side * 52, width + 50, 4, 0, 5, 1); put(0, side * 52, width + 50, 14, 6, -1, 0);
        put(0, side * 60, width - 30, 2, 1, 5, 1);
    }
    put(0, 0, width + 30, 80, 3, -1, 2);
    for (int n = 0; n < len; n++) {
        auto g = glyph(in.title[n]);
        if (!g) continue;
        for (int row = 0; row < 7; row++) for (int col = 0; col < 5; col++) {
            if (!(g[row] & (16 >> col))) continue;
            float px = -width / 2 + (n * 6 + col + .5f) * cell, py = (3 - row) * cell;
            put(px, py, cell * 2, cell * 2, 6, -1, 3);
            put(px + 2, py - 2, cell, cell, 4, 5, 2);
            put(px, py, cell, cell, row < 3 ? 1 : 0, 5, 3);
        }
    }
    for (int k = 0; k < 8; k++) { // eight ornaments around the title
        float a = (k + .5f) * .7854f;
        Painter p{out, x + 205 * std::cos(a), y + 95 * std::sin(a), 0, 17, 5};
        p.order = -1; p.shape(in.motif);
        p.layer = -1; p.order = -2; p.dot(0, 0, 1.1f, 6);
    }
    return out;
}

// Two halves that slide in from opposite sides (part 1: top, part 2: bottom).
inline std::vector<Rect> tidalBanner(float x, float y) {
    std::vector<Rect> out;
    int part = 1;
    auto put = [&](float px, float py, float w, float h, int c, int order, float rot = 0) {
        out.push_back({x + px, y + py, w, h, rot, c, 9, order, part});
    };
    auto disc = [&](float px, float py, float r, int c, int order) {
        for (int k = 0; k < 4; k++) put(px, py, r * 1.7f, r * 1.7f, c, order, k * 22.5f);
    };
    auto word = [&](char const* t, float py, int color, int shadow) {
        float cell = 9, width = 0;
        for (auto c = t; *c; c++) width += 6 * cell;
        for (int n = 0; t[n]; n++) {
            auto g = glyph(t[n]);
            for (int row = 0; g && row < 7; row++) for (int col = 0; col < 5; col++) {
                if (!(g[row] & (16 >> col))) continue;
                float px = -(width - cell) / 2 + (n * 6 + col + .5f) * cell, qy = py + (3 - row) * 8.f;
                put(px + 4, qy - 4, 9, 8, shadow, 20);
                put(px, qy, 9, 8, color, 21);
            }
        }
    };
    auto waves = [&](float py, int c, int order) {
        for (int n = 0; n < 16; n++) {
            put(-225 + n * 30.f, py, 20, 7, c, order, -22);
            put(-210 + n * 30.f, py, 20, 7, c, order, 22);
        }
    };
    // top: night sea with moon and stars
    put(0, 50, 480, 100, 13, 1);
    disc(-190, 72, 17, 10, 2); disc(-182, 77, 15, 13, 3);
    for (int n = 0; n < 18; n++) put(-230 + (n * 83) % 465, 12 + (n * 47) % 82, 4, 4, n % 3 ? 10 : 11, 4, 45);
    word("TIDAL", 52, 10, 11);
    for (float side : {-1.f, 1.f}) for (int k = 0; k < 3; k++) {
        float px = side * (158 + k * 24.f);
        put(px, 60, 22, 6, 11, 10, 35 * side); put(px, 44, 22, 6, 11, 10, -35 * side);
    }
    waves(4, 11, 12);
    // bottom: sunset beach
    part = 2;
    put(0, -50, 480, 100, 14, 1);
    disc(170, -22, 24, 12, 2);
    put(0, -62, 480, 44, 15, 5);
    waves(-40, 10, 7); waves(-72, 11, 8);
    put(0, -90, 480, 20, 12, 9);
    put(-200, -55, 8, 68, 13, 10, 8);
    for (int k = 0; k < 5; k++) put(-206 + (k - 2) * 13.f, -20 - std::abs(k - 2) * 5.f, 26, 7, 13, 11, (k - 2) * 24.f);
    word("WAVE", -48, 11, 13);
    return out;
}
