#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "styles.hpp"
#include <string>

using namespace geode::prelude;

static constexpr int PIXEL = 211; // plain square object every shape is built from
static constexpr int GROUP = 9999; // marks our decorations
static constexpr int SUN_GROUP = 9998;

static ccColor3B rgb(unsigned c) { return {GLubyte(c >> 16), GLubyte(c >> 8), GLubyte(c)}; }
static unsigned styleColor(int style, int k) {
    return k == 0 ? STYLES[style].a : k == 1 ? STYLES[style].b : STYLES[style].c;
}
static bool inGroup(GameObject* obj, int group) {
    if (!obj->m_groups) return false;
    for (int i = 0; i < obj->m_groupCount; i++)
        if (obj->m_groups->at(i) == group) return true;
    return false;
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
        constexpr int pages = (STYLE_COUNT + 11) / 12;
        m_page = (page + pages) % pages;
        m_grid->removeAllChildren();
        for (int i = 0; i < 12 && m_page * 12 + i < STYLE_COUNT; i++) {
            int style = m_page * 12 + i;
            button(STYLES[style].name, {80.f + (i % 3) * 130.f, 122.f - (i / 3) * 25.f},
                [this, style] { m_index = style; redraw(); }, 126.f, m_grid);
        }
        handleTouchPriority(this);
    }

    // top frame: selected objects plus the chosen decoration
    void redraw() {
        m_preview->removeAllChildren();
        auto shapes = generate(m_items, m_index);
        if (shapes.empty()) return status("Сначала выдели блоки или шипы");
        status(fmt::format("{} / {}: {}", m_index + 1, STYLE_COUNT, STYLES[m_index].name));

        float x1 = 1e9f, y1 = 1e9f, x2 = -1e9f, y2 = -1e9f;
        for (auto const& r : shapes) {
            x1 = std::min(x1, r.x - 15); x2 = std::max(x2, r.x + 15);
            y1 = std::min(y1, r.y - 15); y2 = std::max(y2, r.y + 15);
        }
        float k = std::min({350.f / (x2 - x1), 108.f / (y2 - y1), 2.f});
        auto map = [&](float x, float y) {
            return ccp(210.f + (x - (x1 + x2) / 2) * k, 208.f + (y - (y1 + y2) / 2) * k);
        };
        auto sky = CCDrawNode::create();
        auto top = CCDrawNode::create();
        m_preview->addChild(sky, 0);
        for (size_t i = 0; i < m_items.size() && i < 300; i++) {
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
                p[i++] = map(r.x + u * r.w * c - v * r.h * s, r.y + u * r.w * s + v * r.h * c);
            auto col = ccc4FFromccc3B(rgb(styleColor(m_index, r.color)));
            (r.layer < 0 ? sky : top)->drawPolygon(p, 4, col, 0.f, col);
        }
        if (m_index == 2) drawSun(top, {370.f, 245.f}, 10.f);
    }

    void apply() {
        auto shapes = generate(m_items, m_index);
        if (shapes.empty()) return;
        if (shapes.size() > 8000) return status("Слишком большой участок, выдели меньше");

        auto editor = m_ui->m_editorLayer;
        int base = 700 + m_index * 3; // own colour channels for every style
        for (int k = 0; k < 3; k++) {
            if (auto action = editor->m_levelSettings->m_effectManager->getColorAction(base + k)) {
                action->m_color = rgb(styleColor(m_index, k));
                action->m_fromColor = rgb(styleColor(m_index, k));
            }
        }
        std::string level;
        for (auto const& r : shapes) {
            level += fmt::format("1,{},2,{:.2f},3,{:.2f},6,{:.1f},128,{:.3f},129,{:.3f},21,{},24,{},121,1,57,{};",
                PIXEL, r.x, r.y, r.rot, r.w / 30.f, r.h / 30.f, base + r.color, r.layer, GROUP);
        }
        // marker that turns on the sun while playing
        if (m_index == 2)
            level += fmt::format("1,{},2,{:.2f},3,{:.2f},128,0.01,129,0.01,121,1,57,{}.{};",
                PIXEL, m_items[0].x, m_items[0].y, GROUP, SUN_GROUP);

        auto created = editor->createObjectsFromString(level, true, true);
        if (!created || !created->count()) return status("Объекты не создались");
        status(fmt::format("Применено: {}", STYLES[m_index].name));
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
            bool spike = obj->m_objectType == GameObjectType::Hazard;
            if (inGroup(obj, GROUP) || (!spike && obj->m_objectType != GameObjectType::Solid)) continue;
            // editor y is 90 units above level-string y
            m_sources.push_back({obj->m_objectID, obj->getRotation(), obj->getScale()});
            m_items.push_back({obj->getPositionX(), obj->getPositionY() - 90.f, obj->getRotation(), spike});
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

        button("<", {35.f, 20.f}, [this] { showPage(m_page - 1); }, 34.f);
        button("Применить", {145.f, 20.f}, [this] { apply(); });
        button("Убрать декор", {275.f, 20.f}, [this] { clearDeco(); });
        button(">", {385.f, 20.f}, [this] { showPage(m_page + 1); }, 34.f);

        readSelection();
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
