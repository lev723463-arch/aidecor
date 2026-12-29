#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "styles.hpp"
#include <array>
#include <string>

using namespace geode::prelude;

static constexpr int PIXEL = 211; // plain square object every shape is built from
static constexpr int GROUP = 9999; // marks our decorations
static constexpr int SUN_GROUP = 9998;

static ccColor3B rgb(unsigned c) { return {GLubyte(c >> 16), GLubyte(c >> 8), GLubyte(c)}; }
static bool inGroup(GameObject* obj, int group) {
    if (!obj->m_groups) return false;
    for (int i = 0; i < obj->m_groupCount; i++)
        if (obj->m_groups->at(i) == group) return true;
    return false;
}
static int kindOf(GameObject* obj) {
    auto in = [id = obj->m_objectID](std::initializer_list<int> list) {
        return std::find(list.begin(), list.end(), id) != list.end();
    };
    if (in({88,89,98,397,398,399,1705,1706,1707,1708,1709,1710,1734,1735,1736})) return Saw;
    if (in({36,84,141,1022,1330,1333,1594,1704,1751,3004,3027})) return Orb;
    if (in({35,67,140,1332,3005})) return Pad;
    if (in({10,11,12,13,45,46,47,99,101,111,200,201,202,203,286,287,660,745,747,749,1331,1334,1933})) return Portal;
    if (obj->m_objectType == GameObjectType::Hazard) return Spike;
    if (obj->m_objectType == GameObjectType::Solid) return Block;
    if (obj->m_objectType == GameObjectType::Slope) return Slope;
    return -1;
}
static void drawSun(CCDrawNode* node, CCPoint c, float r) {
    ccColor4F ray{1.f, .9f, .3f, .7f}, body{1.f, .82f, .15f, 1.f}, face{.35f, .2f, 0.f, 1.f};
    for (int i = 0; i < 12; i++) {
        float a = i * .5236f;
        node->drawSegment(c, c + ccp(std::cos(a), std::sin(a)) * r * 1.8f, r * .06f, ray);
    }
    node->drawDot(c, r, body);
    node->drawDot(c + ccp(-r * .35f, r * .25f), r * .12f, face);
    node->drawDot(c + ccp(r * .35f, r * .25f), r * .12f, face);
    node->drawSegment(c + ccp(-r * .35f, -r * .3f), c + ccp(0, -r * .45f), r * .07f, face);
    node->drawSegment(c + ccp(0, -r * .45f), c + ccp(r * .35f, -r * .3f), r * .07f, face);
}

class DecorPopup : public geode::Popup {
    EditorUI* m_ui = nullptr;
    std::vector<Item> m_items;
    int m_index = 0;
    struct Source { int id; float rot, scale; };
    std::vector<Source> m_sources; // real textures of the selected objects
    CCNode* m_preview = nullptr;
    CCMenu* m_grid = nullptr;
    CCLabelTTF* m_name = nullptr;
    int m_page = 0;
    bool m_introTab = false;
    int m_intro = -1; // selected title card, -1 = decoration style
    CCPoint m_center;

    std::vector<Rect> build(std::vector<Item> const& items) {
        if (m_intro < 0) return generate(items, m_index);
        // anchor: the selected block the player runs on
        float x = m_center.x, y = m_center.y - 100;
        if (!items.empty()) { x = items[0].x; y = items[0].y; }
        float k = m_intro == 1 ? .7f : .55f; // small enough to sit at the top of the screen
        float cx = x + 105, cy = y + (m_intro == 1 ? 140.f : 145.f);
        auto card = m_intro == 1 ? tidalBanner(0, 0) : introCard(m_intro, 0, 0);
        for (auto& r : card) {
            r.x = cx + r.x * k; r.y = cy + r.y * k; r.w *= k; r.h *= k;
            r.layer = 9;
            if (m_intro != 1) { r.order += 45; r.part = 3; }
        }
        return card;
    }

    void button(char const* text, CCPoint pos, std::function<void()> fn, float w = 110.f, CCMenu* menu = nullptr) {
        auto bg = CCScale9Sprite::create("GJ_button_01.png");
        bg->setContentSize({w, 22.f});
        auto label = CCLabelTTF::create(text, "Arial", 10.f);
        label->setPosition({w / 2.f, 11.f});
        bg->addChild(label);
        auto item = CCMenuItemExt::createSpriteExtra(bg, [fn](auto) { fn(); });
        item->setPosition(pos);
        (menu ? menu : m_buttonMenu)->addChild(item);
    }

    void status(std::string const& text) { m_name->setString(text.c_str()); }

    // bottom grid: 12 styles per page
    void showPage(int page) {
        int count = m_introTab ? INTRO_COUNT : STYLE_COUNT;
        int pages = (count + 11) / 12;
        m_page = (page + pages) % pages;
        m_grid->removeAllChildren();
        for (int i = 0; i < 12 && m_page * 12 + i < count; i++) {
            int at = m_page * 12 + i;
            int n = m_introTab || at <= 6 ? at : at <= 8 ? at + 43 : at <= 11 ? at - 2 : at <= 13 ? at + 40 : at - 4;
            button(m_introTab ? INTROS[n].title : STYLES[n].name, {80.f + (i % 3) * 130.f, 122.f - (i / 3) * 25.f},
                [this, n] {
                    m_intro = m_introTab ? n : -1;
                    m_index = m_introTab ? INTROS[n].style : n;
                    redraw();
                }, 126.f, m_grid);
        }
        handleTouchPriority(this);
    }

    // top frame: selected objects plus the chosen decoration
    void redraw() {
        m_preview->removeAllChildren();
        // the preview shows only the start of a long selection, so the menu stays fast
        auto part = std::vector<Item>(m_items.begin(), m_items.begin() + std::min<size_t>(m_items.size(), 25));
        auto shapes = build(part);
        if (shapes.empty()) return status("Сначала выдели объекты");
        if (m_intro < 0) status(fmt::format("{} / {}: {}", m_index + 1, STYLE_COUNT, STYLES[m_index].name));
        else status(fmt::format("Заставка {} {}", INTROS[m_intro].title, INTROS[m_intro].author));

        // zoom on the selected objects; the background is clipped to the frame
        float x1 = 1e9f, y1 = 1e9f, x2 = -1e9f, y2 = -1e9f;
        for (auto const& i : part) {
            x1 = std::min(x1, i.x - 45); x2 = std::max(x2, i.x + 45);
            y1 = std::min(y1, i.y - 30); y2 = std::max(y2, i.y + 130);
        }
        if (m_intro >= 0) {
            x1 = y1 = 1e9f; x2 = y2 = -1e9f;
            for (auto const& r : shapes) {
                x1 = std::min(x1, r.x - r.w / 2); x2 = std::max(x2, r.x + r.w / 2);
                y1 = std::min(y1, r.y - r.h / 2); y2 = std::max(y2, r.y + r.h / 2);
            }
        }
        float k = std::min({360.f / (x2 - x1), 112.f / (y2 - y1), 1.6f});
        auto map = [&](float x, float y) {
            return ccp(210.f + (x - (x1 + x2) / 2) * k, 208.f + (y - (y1 + y2) / 2) * k);
        };
        std::stable_sort(shapes.begin(), shapes.end(), [](Rect const& a, Rect const& b) {
            return a.layer != b.layer ? a.layer < b.layer : a.order < b.order;
        });
        auto sky = CCDrawNode::create();
        auto top = CCDrawNode::create();
        m_preview->addChild(sky, 0);
        for (size_t i = 0; m_intro < 0 && i < part.size(); i++) {
            auto obj = GameObject::createWithKey(m_sources[i].id);
            if (!obj) continue;
            obj->setPosition(map(m_items[i].x, m_items[i].y));
            obj->setScale(k * m_sources[i].scale);
            obj->setRotation(m_sources[i].rot);
            m_preview->addChild(obj, 1);
        }
        m_preview->addChild(top, 2);
        for (auto const& r : shapes) {
            float a = -r.rot * .0174533f, c = std::cos(a), s = std::sin(a);
            CCPoint p[4];
            int i = 0;
            for (auto [u, v] : {std::pair{-.5f, -.5f}, {.5f, -.5f}, {.5f, .5f}, {-.5f, .5f}})
                {
                p[i] = map(r.x + u * r.w * c - v * r.h * s, r.y + u * r.w * s + v * r.h * c);
                p[i] = ccp(std::clamp(p[i].x, 25.f, 395.f), std::clamp(p[i].y, 149.f, 267.f));
                i++;
            }
            auto col = ccc4FFromccc3B(rgb(colorOf(m_index, r.color)));
            if (r.color == 6 || r.color == 7) col.a = r.color == 6 ? .18f : .45f;
            (r.layer < 0 ? sky : top)->drawPolygon(p, 4, col, 0.f, col);
        }
        if (m_intro < 0 && m_index == 2) drawSun(top, {370.f, 245.f}, 10.f);
    }

    void apply() {
        auto shapes = build(m_items);
        if (shapes.empty()) return status("Сначала выдели объекты");

        auto editor = m_ui->m_editorLayer;
        int base = 200 + m_index * 8; // own colour channels for every style
        auto effects = editor->m_levelSettings->m_effectManager;
        auto setColor = [&](int channel, unsigned c) {
            if (auto action = effects->getColorAction(channel)) {
                action->m_color = rgb(c);
                action->m_fromColor = rgb(c);
            }
        };
        for (int k = 0; k < 8; k++) setColor(base + k, colorOf(m_index, k));
        for (int k = 10; k < 16; k++) setColor(590 + k, colorOf(m_index, k));
        for (int k : {6, 7}) { // real translucent glow
            if (auto action = effects->getColorAction(base + k)) {
                float a = k == 6 ? .18f : .45f;
                action->m_blending = true;
                action->m_currentOpacity = a;
                action->m_fromOpacity = a;
                action->m_toOpacity = a;
            }
        }
        setColor(1000, colorOf(m_index, 5)); // game background
        setColor(1001, colorOf(m_index, 4)); // ground

        std::string level;
        float x1 = 0, x2 = -1;
        if (m_intro < 0) x1 = x2 = m_items[0].x;
        if (m_intro < 0) for (auto const& i : m_items) { x1 = std::min(x1, i.x); x2 = std::max(x2, i.x); }
        bool intro = m_intro >= 0;
        float trigger = 0;
        int group = 9100;
        bool limbo = !intro && isLimbo(m_index);
        if (intro || limbo) {
            trigger = std::max(30.f, m_items.empty() ? m_center.x : m_items[0].x);
            // find 36 free group numbers
            auto taken = [&](int first) {
                for (auto obj : CCArrayExt<GameObject*>(editor->m_objects))
                    for (int g = first; g < first + 36; g++)
                        if (inGroup(obj, g)) return true;
                return false;
            };
            while (group < 9900 && taken(group)) group += 36;
        }
        // part 1 comes from the left, part 2 from the right, part 3 from above
        for (auto const& r : shapes) {
            float px = r.x + (r.part == 1 ? -700 : r.part == 2 ? 700 : 0);
            float py = r.y + (r.part == 3 ? 500 : 0);
            std::string groups = std::to_string(GROUP);
            if (r.part) groups += "." + std::to_string(group + r.part - 1);
            level += fmt::format("1,{},2,{:.2f},3,{:.2f},6,{:.1f},128,{:.3f},129,{:.3f},21,{},24,{},25,{},121,1,57,{};",
                PIXEL, px, py, r.rot, r.w / 30.f, r.h / 30.f,
                r.color >= 10 ? 590 + r.color : base + r.color, r.layer, r.order, groups);
        }
        std::vector<int> parts;
        if (m_intro == 1) parts = {1, 2};
        else if (intro) parts = {3};
        for (int part : parts) {
            int g = group + part - 1, row = 450 + part * 120;
            int dx = part == 1 ? 700 : part == 2 ? -700 : 0, dy = part == 3 ? -500 : 0;
            auto alpha = [&](float x, int y, int opacity) {
                level += fmt::format("1,1007,2,{:.0f},3,{},10,0,35,{},51,{},57,{};", x, y, opacity, g, GROUP);
            };
            auto move = [&](float x, int y, int mx, int my) {
                level += fmt::format("1,901,2,{:.0f},3,{},28,{},29,{},10,0.6,30,3,85,2,51,{},57,{};", x, y, mx, my, g, GROUP);
            };
            alpha(0, row, 0);        // hidden from the start
            alpha(trigger, row, 1);  // show
            move(trigger, row + 30, dx, dy); // slide in
            // follow the player while the intro is on screen
            level += fmt::format("1,901,2,{:.0f},3,{},28,0,29,0,10,3.4,51,{},58,1,57,{};", trigger + 2, row + 60, g, GROUP);
            move(trigger + 800, row, -dx, -dy); // slide out
            alpha(trigger + 1010, row + 30, 0);
        }
        // limbo: decoys twitch and swell on the beat, the right path lights up for 1 second
        if (limbo) {
            float bpm = Mod::get()->getSettingValue<int64_t>("bpm");
            float beat = 311.58f * 60.f / std::clamp(bpm, 40.f, 300.f);
            int n = 0;
            for (float x = std::max(30.f, x1 - 300); x <= x2 && n < 1500; x += beat, n++) {
                for (int g = 0; g < 2; g++) {
                    int dx = (g ? -1 : 1) * (n % 2 ? 7 : -7), dy = n % 4 < 2 ? 6 : -6;
                    for (int back = 0; back < 2; back++)
                        level += fmt::format("1,901,2,{:.1f},3,{},28,{},29,{},10,{},51,{},57,{};",
                            x + back * 20, 600 + g * 60 + back * 30, back ? -dx : dx, back ? -dy : dy,
                            back ? 0.12f : 0.04f, group + 3 + g, GROUP);
                }
                level += fmt::format("1,1007,2,{:.1f},3,720,10,0,35,1,51,{},57,{};", x, group + 5, GROUP);
                level += fmt::format("1,1007,2,{:.1f},3,750,10,0.2,35,0,51,{},57,{};", x + 20, group + 5, GROUP);
                if (n % 4 == 3)
                    level += fmt::format("1,1520,2,{:.1f},3,780,10,0.25,75,2,84,0.03,57,{};", x, GROUP);
            }
            level += fmt::format("1,1007,2,0,3,810,10,0,35,0,51,{},57,{};", group + 5, GROUP);

            unsigned right = m_index == 6 ? 0x30ff60 : m_index == 50 ? 0xff2020 : 0xffe620;
            setColor(670, right);
            if (auto action = effects->getColorAction(670)) { // soft highlight, not a lamp
                action->m_currentOpacity = .45f;
                action->m_fromOpacity = .45f;
                action->m_toOpacity = .45f;
            }
            float chunk = std::max(300.f, (x2 - x1 + 1) / 29.f);
            for (auto const& it : m_items) {
                int g = group + 6 + int((it.x - x1) / chunk);
                // frame and tint drawn over the real object
                for (auto [ox, oy, w, h] : std::initializer_list<std::array<float, 4>>{{0.f, 13.5f, 30.f, 3.f}, {0.f, -13.5f, 30.f, 3.f},
                                            {13.5f, 0.f, 3.f, 30.f}, {-13.5f, 0.f, 3.f, 30.f}, {0.f, 0.f, 14.f, 14.f}})
                    level += fmt::format("1,{},2,{:.2f},3,{:.2f},128,{:.3f},129,{:.3f},21,670,24,9,121,1,57,{}.{};",
                        PIXEL, it.x + ox, it.y + oy, w / 30.f, h / 30.f, GROUP, g);
            }
            for (int c = 0; c <= int((x2 - x1) / chunk); c++) {
                float on = std::max(1.f, x1 + c * chunk - 400);
                auto alpha = [&](float x, int y, int opacity, float time) {
                    level += fmt::format("1,1007,2,{:.0f},3,{},10,{},35,{},51,{},57,{};", x, y, time, opacity, group + 6 + c, GROUP);
                };
                alpha(0, 1200, 0, 0.f);
                alpha(on, 1230, 1, 0.f);
                alpha(on + 311, 1260, 0, 0.15f);
            }
        }

        // screen effects: soft flicker, breathing glow, shake; at most one flash per ~1.7 s
        if (!intro && !limbo && Mod::get()->getSettingValue<bool>("effects")) {
            float bpm = Mod::get()->getSettingValue<int64_t>("bpm");
            float beat = 311.58f * 60.f / std::clamp(bpm, 40.f, 180.f);
            bool storm = m_index == 15 || m_index == 4, heart = m_index == 1 || m_index == 18;
            bool quake = heart || m_index == 11 || m_index == 16;
            auto paint = [&](float x, int y, int channel, unsigned c, float time, char const* extra) {
                level += fmt::format("1,899,2,{:.1f},3,{},7,{},8,{},9,{},10,{},23,{}{},57,{};",
                    x, y, (c >> 16) & 255, (c >> 8) & 255, c & 255, time, channel, extra, GROUP);
            };
            unsigned back = colorOf(m_index, 5), lit = mix(colorOf(m_index, storm ? 1 : 0), back, storm ? .45f : .65f);
            int n = 0;
            for (float x = std::max(30.f, x1); x <= x2 && n < 400; x += beat * 4, n++) {
                paint(x, 1300, 1000, lit, .05f, "");
                paint(x + 25, 1330, 1000, back, .5f, "");
                if (heart) { // double heartbeat
                    paint(x + beat, 1360, 1000, lit, .05f, "");
                    paint(x + beat + 25, 1390, 1000, back, .35f, "");
                }
                paint(x + beat * 2, 1420, base + 7, colorOf(m_index, 0), .4f, ",17,1,35,0.75");
                paint(x + beat * 3, 1450, base + 7, colorOf(m_index, 0), .4f, ",17,1,35,0.3");
                if (quake && n % 2)
                    level += fmt::format("1,1520,2,{:.1f},3,1480,10,0.3,75,2,84,0.03,57,{};", x, GROUP);
            }
        }

        // colour triggers: the colours shift while the player moves forward
        int step = 0;
        for (float x = x1 + 120; !isSea(m_index) && m_index != 1 && !(m_index >= 0 && isLimbo(m_index) && intro) && x <= x2 && step < 2000; x += 150, step++) { // the sea stays blue
            for (int k : {0, 1, 4, 6, 7}) {
                unsigned c = k == 4 ? mix(colorOf(m_index, (step + 1) % 3), 0x05050c, .45f)
                                    : colorOf(m_index, (step + 1 + (k >= 6 ? 0 : k)) % 3);
                // limbo swings between its two colours
                if (isLimbo(m_index) && k < 6) {
                    bool blue = step % 2 == 0;
                    c = k == 1 ? colorOf(m_index, 1) : k == 0 ? colorOf(m_index, blue ? 2 : 0) : mix(colorOf(m_index, blue ? 2 : 0), 0x05050c, .45f);
                }
                if (isLimbo(m_index) && k >= 6) c = colorOf(m_index, step % 2 == 0 ? 2 : 0);
                // colour triggers must repeat opacity and blending, or the glow turns solid
                auto glow = k == 6 ? ",17,1,35,0.18" : k == 7 ? ",17,1,35,0.45" : "";
                level += fmt::format("1,899,2,{:.0f},3,{},7,{},8,{},9,{},10,0.6,23,{},57,{}{};",
                    x, 400 + k * 30, (c >> 16) & 255, (c >> 8) & 255, c & 255, base + k, GROUP, glow);
            }
        }
        // marker that turns on the sun while playing
        if (m_intro < 0 && m_index == 2)
            level += fmt::format("1,{},2,{:.2f},3,{:.2f},128,0.01,129,0.01,121,1,57,{}.{};",
                PIXEL, m_items[0].x, m_items[0].y, GROUP, SUN_GROUP);

        auto created = editor->createObjectsFromString(level, true, true);
        if (!created || !created->count()) return status("Объекты не создались");
        status(fmt::format("Применено: {}", STYLES[m_index].name));
    }

    // Fakes: swarms of copies of the selected objects (no touch) that drift around.
    // The real objects get their own steady glow so they can be told apart.
    void fakes() {
        if (m_items.empty()) return status("Сначала выдели объекты");
        auto editor = m_ui->m_editorLayer;
        constexpr int groups = 6;
        int group = 9100;
        auto used = [&](int first) {
            for (auto obj : CCArrayExt<GameObject*>(editor->m_objects))
                for (int g = first; g < first + groups + 30; g++)
                    if (inGroup(obj, g)) return true;
            return false;
        };
        while (group < 9900 && used(group)) group += groups + 30;

        float x1 = 1e9f, x2 = -1e9f, y1 = 1e9f, y2 = -1e9f;
        for (auto const& it : m_items) {
            x1 = std::min(x1, it.x); x2 = std::max(x2, it.x);
            y1 = std::min(y1, it.y); y2 = std::max(y2, it.y);
        }
        float low = std::max(15.f, y1 - 60), high = y2 + 180, width = x2 - x1 + 180;

        std::string level;
        unsigned seed = 12345;
        auto rnd = [&](float range) {
            seed = seed * 1103515245u + 12345u;
            return ((seed >> 16) % 1000) / 1000.f * range;
        };
        // few fake blocks, more fake portals/orbs/spikes, all on a tidy grid away from real ones
        std::vector<size_t> pool;
        int blocks = 0;
        for (size_t i = 0; i < m_items.size(); i++) {
            bool solid = m_items[i].kind == Block || m_items[i].kind == Slope;
            if (solid) { if (blocks++ % 4 == 0) pool.push_back(i); }
            else { pool.push_back(i); pool.push_back(i); }
        }
        int count = 0;
        int wanted = std::min(200, std::max(12, int(pool.size())));
        std::vector<CCPoint> taken;
        for (int n = 0; !pool.empty() && n < wanted * 8 && count < wanted; n++) {
            size_t i = pool[count % pool.size()];
            float x = x1 - 90 + int(rnd(width) / 60) * 60.f, y = low + int(rnd(high - low) / 60) * 60.f;
            bool busy = std::any_of(m_items.begin(), m_items.end(), [&](Item const& it) {
                float gap = it.kind == Block || it.kind == Slope ? 45.f : 90.f;
                return std::abs(it.x - x) < gap && std::abs(it.y - y) < gap;
            });
            for (auto const& p : taken) busy = busy || (std::abs(p.x - x) < 45 && std::abs(p.y - y) < 45);
            if (busy) continue;
            taken.push_back(ccp(x, y));
            level += fmt::format("1,{},2,{:.2f},3,{:.2f},4,{},5,{},6,{:.1f},32,{:.3f},21,{},22,{},121,1,57,{}.{};",
                m_sources[i].id, x, y, m_items[i].fx ? 1 : 0, m_items[i].fy ? 1 : 0,
                m_sources[i].rot, m_sources[i].scale, 650, 650, GROUP, group + count % groups);
            count++;
        }
        // glow behind every real object, in a colour the fakes never use; shown for 1 second
        float chunk = std::max(300.f, (x2 - x1 + 1) / 29.f);
        for (auto const& it : m_items) {
            float size = it.kind == Portal ? 66.f : it.kind == Saw ? 58.f : 40.f;
            for (float turn : {0.f, 45.f})
                level += fmt::format("1,{},2,{:.2f},3,{:.2f},6,{},128,{:.3f},129,{:.3f},21,660,24,-1,121,1,57,{}.{};",
                    PIXEL, it.x, it.y, turn, size / 30.f, size / 30.f, GROUP, group + groups + int((it.x - x1) / chunk));
        }

        auto effects = editor->m_levelSettings->m_effectManager;
        auto setColor = [&](int channel, unsigned c, float opacity, bool blend) {
            if (auto action = effects->getColorAction(channel)) {
                action->m_color = rgb(c);
                action->m_fromColor = rgb(c);
                action->m_blending = blend;
                action->m_currentOpacity = opacity;
                action->m_fromOpacity = opacity;
                action->m_toOpacity = opacity;
            }
        };
        setColor(650, colorOf(m_index, 0), 1.f, false);
        setColor(660, 0x40ff90, .5f, true); // real ones glow green

        for (int g = 0; g < groups; g++)
            level += fmt::format("1,1007,2,0,3,{},10,0,35,0.6,51,{},57,{};", 700 + g * 30, group + g, GROUP);
        // 1 second at normal speed is about 311 units
        for (int c = 0; c <= int((x2 - x1) / chunk); c++) {
            float on = std::max(1.f, x1 + c * chunk - 400);
            int g = group + groups + c;
            auto alpha = [&](float x, int y, int opacity, float time) {
                level += fmt::format("1,1007,2,{:.0f},3,{},10,{},35,{},51,{},57,{};", x, y, time, opacity, g, GROUP);
            };
            alpha(0, 1200, 0, 0.f);
            alpha(on, 1230, 1, 0.f);
            alpha(on + 311, 1260, 0, 0.15f);
        }
        int step = 0;
        for (float x = std::max(30.f, x1 - 300); x <= x2 && step < 600; x += 150, step++) {
            for (int g = 0; g < groups; g++) {
                // every swarm goes its own way and comes back on the next step
                int dx = (g % 3 - 1) * 30, dy = g < 3 ? 30 : -30;
                if (step % 2) { dx = -dx; dy = -dy; }
                level += fmt::format("1,901,2,{:.0f},3,{},28,{},29,{},10,0.5,30,1,85,2,51,{},57,{};",
                    x + g * 6, 900 + g * 30, dx, dy, group + g, GROUP);
            }
            unsigned c = colorOf(m_index, step % 2 ? 2 : 0);
            level += fmt::format("1,899,2,{:.0f},3,1100,7,{},8,{},9,{},10,0.4,23,650,57,{};",
                x, (c >> 16) & 255, (c >> 8) & 255, c & 255, GROUP);
        }
        auto created = editor->createObjectsFromString(level, true, true);
        if (!created || !created->count()) return status("Объекты не создались");
        status(fmt::format("Фейков добавлено: {}", count));
    }

    void clearDeco() {
        auto editor = m_ui->m_editorLayer;
        std::vector<GameObject*> found;
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects))
            if (inGroup(obj, GROUP)) found.push_back(obj);
        m_ui->deselectAll();
        for (auto obj : found) editor->removeObject(obj, true);
        status(fmt::format("Убрано объектов: {}", found.size()));
    }

    void readSelection() {
        auto selected = CCArray::create();
        if (auto many = m_ui->getSelectedObjects()) selected->addObjectsFromArray(many);
        if (!selected->count() && m_ui->m_selectedObject) selected->addObject(m_ui->m_selectedObject);
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            int kind = kindOf(obj);
            if (inGroup(obj, GROUP) || kind < 0) continue;
            // editor y is 90 units above level-string y
            m_sources.push_back({obj->m_objectID, obj->getRotation(), obj->getScale()});
            m_items.push_back({obj->getPositionX(), obj->getPositionY() - 90.f, obj->getRotation(), kind,
                (obj->getContentSize().width > 45 ? 60.f : 30.f) * obj->getScale(), 30.f * obj->getScale(),
                obj->isFlipX(), obj->isFlipY()});
        }
    }

    bool init(EditorUI* ui) {
        if (!Popup::init(420.f, 300.f)) return false;
        m_ui = ui;
        auto frame = CCLayerColor::create({18, 22, 34, 255}, 370.f, 118.f);
        frame->setPosition({25.f, 149.f});
        m_mainLayer->addChild(frame);
        m_preview = CCNode::create();
        m_mainLayer->addChild(m_preview);
        m_name = CCLabelTTF::create("", "Arial", 13.f);
        m_name->setPosition({210.f, 282.f});
        m_mainLayer->addChild(m_name);
        m_grid = CCMenu::create();
        m_grid->setPosition({0.f, 0.f});
        m_grid->setContentSize(m_mainLayer->getContentSize());
        m_mainLayer->addChild(m_grid);

        button("Фейки", {366.f, 282.f}, [this] { fakes(); }, 62.f);
        button("<", {34.f, 20.f}, [this] { showPage(m_page - 1); }, 30.f);
        button("Применить", {104.f, 20.f}, [this] { apply(); }, 96.f);
        button("Стили / Заставки", {210.f, 20.f}, [this] { m_introTab = !m_introTab; showPage(0); }, 104.f);
        button("Убрать декор", {316.f, 20.f}, [this] { clearDeco(); }, 96.f);
        button(">", {386.f, 20.f}, [this] { showPage(m_page + 1); }, 30.f);

        // centre of the editor view in level coordinates, for title cards without a selection
        auto win = CCDirector::get()->getWinSize();
        auto view = m_ui->m_editorLayer->m_objectLayer->convertToNodeSpace(ccp(win.width / 2, win.height / 2));
        m_center = ccp(view.x, std::max(120.f, view.y - 90.f));
        readSelection();
        std::vector<size_t> order(m_items.size());
        for (size_t i = 0; i < order.size(); i++) order[i] = i;
        std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return m_items[a].x < m_items[b].x; });
        auto items = m_items; auto sources = m_sources;
        for (size_t i = 0; i < order.size(); i++) { m_items[i] = items[order[i]]; m_sources[i] = sources[order[i]]; }
        showPage(0);
        redraw();
        return true;
    }

public:
    static DecorPopup* create(EditorUI* ui) {
        auto ret = new DecorPopup();
        if (ret->init(ui)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(DecorEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto item = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("Decor"), [this](auto) {
            if (auto popup = DecorPopup::create(this)) popup->show();
        });
        auto win = CCDirector::get()->getWinSize();
        item->setPosition({win.width - 35.f, win.height / 2.f + 25.f});
        menu->addChild(item);
        menu->setID("decor-menu"_spr);
        this->addChild(menu, 100);
        return true;
    }
};

// The sun stays in the sky on screen, so it follows the player through the level.
class $modify(SunPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
            if (!inGroup(obj, SUN_GROUP)) continue;
            auto sun = CCDrawNode::create();
            auto win = CCDirector::get()->getWinSize();
            drawSun(sun, {0.f, 0.f}, 22.f);
            sun->setPosition({win.width * .8f, win.height - 60.f});
            sun->runAction(CCRepeatForever::create(CCSequence::create(
                CCMoveBy::create(1.f, {0.f, 6.f}), CCMoveBy::create(1.f, {0.f, -6.f}), nullptr)));
            this->addChild(sun, 5);
            break;
        }
    }
};
