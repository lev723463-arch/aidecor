#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <algorithm>

using namespace geode::prelude;

static CCLabelTTF* text(std::string const& s, float size) {
    return CCLabelTTF::create(s.c_str(), "Arial", size);
}

class AIPopup : public geode::Popup {
    EditorUI* m_ui = nullptr;
    TextInput* m_input = nullptr;
    ScrollLayer* m_scroll = nullptr;
    async::TaskHolder<web::WebResponse> m_task;
    std::string m_prompt;

    void show_(std::string const& s) {
        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();
        auto label = CCLabelTTF::create(s.c_str(), "Arial", 12.f, {340.f, 0.f}, kCCTextAlignmentLeft);
        float h = std::max(62.f, label->getContentSize().height);
        content->setContentSize({350.f, h});
        label->setAnchorPoint({0.f, 1.f});
        label->setPosition({5.f, h});
        content->addChild(label);
        m_scroll->scrollToTop();
    }

    void button(std::string const& caption, CCPoint pos, geode::Function<void()> fn) {
        auto bg = CCScale9Sprite::create("GJ_button_01.png");
        bg->setContentSize({110.f, 30.f});
        auto label = text(caption, 13.f);
        label->setPosition({55.f, 16.f});
        bg->addChild(label);
        auto item = CCMenuItemExt::createSpriteExtra(bg, [fn = std::move(fn)](auto) mutable { fn(); });
        item->setPosition(pos);
        m_buttonMenu->addChild(item);
    }

    bool init(EditorUI* ui) {
        if (!Popup::init(380.f, 280.f)) return false;
        m_ui = ui;
        this->setTitle("AI Decor");

        m_input = TextInput::create(350.f, "Напиши запрос", "chatFont.fnt");
        m_input->setCommonFilter(CommonFilter::Text);
        m_input->setMaxCharCount(500);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Center, {0.f, 80.f});

        button("Вставить текст", {70.f, 152.f}, [this] {
            m_prompt = utils::clipboard::read();
            m_input->setString("");
            show_("Запрос из буфера:\n" + m_prompt);
        });
        button("Декорить", {190.f, 152.f}, [this] { ask(true); });
        button("Спросить", {310.f, 152.f}, [this] { ask(false); });
        button("Убрать декор", {310.f, 22.f}, [this] { clearDeco(); });
        button("Модерн", {70.f, 120.f}, [this] { preset(0); });
        button("Неон", {190.f, 120.f}, [this] { preset(1); });
        button("Пещера", {310.f, 120.f}, [this] { preset(2); });
        button("Вставить ключ", {70.f, 22.f}, [this] {
            auto key = utils::string::trim(utils::clipboard::read());
            Mod::get()->setSavedValue<std::string>("key", key);
            show_(key.empty() ? "Буфер пуст" : "Ключ сохранён");
        });

        m_scroll = ScrollLayer::create({350.f, 62.f});
        m_scroll->setPosition({15.f, 40.f});
        m_mainLayer->addChild(m_scroll);
        show_("Стили работают без ключа: выдели блоки и нажми стиль.\n"
              "Для ИИ:\n1. Скопируй API-ключ и нажми «Вставить ключ».\n"
              "2. Выдели объекты в нужном месте.\n"
              "3. Напиши запрос в любом приложении, скопируй, нажми «Вставить текст», потом «Декорить».");
        return true;
    }

    void ask(bool decorate) {
        auto typed = m_input->getString();
        std::string request = typed.empty() ? m_prompt : std::string(typed);
        auto key = Mod::get()->getSavedValue<std::string>("key");
        if (key.empty()) return show_("Сначала вставь API-ключ");
        if (request.empty()) return show_("Сначала напиши запрос");
        if (m_task.isPending()) return show_("Подожди, я ещё думаю");

        auto selected = CCArray::create();
        if (auto many = m_ui->getSelectedObjects()) selected->addObjectsFromArray(many);
        if (selected->count() == 0 && m_ui->m_selectedObject) selected->addObject(m_ui->m_selectedObject);
        if (decorate && selected->count() == 0) return show_("Выдели объекты в месте, которое надо задекорить");

        // coordinates in level-string space (editor y is shifted by 90)
        std::string objects;
        float x1 = 1e9f, y1 = 1e9f, x2 = -1e9f, y2 = -1e9f;
        int listed = 0;
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            float x = obj->getPositionX(), y = obj->getPositionY() - 90.f;
            x1 = std::min(x1, x); x2 = std::max(x2, x);
            y1 = std::min(y1, y); y2 = std::max(y2, y);
            if (listed++ < 200) objects += fmt::format("[{},{:.0f},{:.0f}]", obj->m_objectID, x, y);
        }
        std::string context = selected->count() == 0 ? "Nothing is selected." :
            fmt::format("Area x {:.0f}..{:.0f}, y {:.0f}..{:.0f}. Selected objects [id,x,y]: {}", x1, x2, y1, y2, objects);

        std::string system = decorate ?
            "You decorate a Geometry Dash level. One block is 30 units. Reply with ONLY a JSON array, no markdown, "
            "at most 300 items: {\"id\":int,\"x\":num,\"y\":num,\"rot\":num,\"scale\":num,\"z\":int}. "
            "Allowed ids: 15,16,17 (rods, tall to short), 18,19,20,21 (ground thorn decorations), "
            "plus any decorative ids present in the selected objects (never triggers or portals). "
            "z is z-order. Stay within or right next to the area, follow the structure shape." :
            "You are a Geometry Dash building teacher and editor helper. Teach how to build and decorate (layout, structures, colors, glow, depth, sync) in short numbered steps, one small task at a time. "
            "Answer in the user's language. If unsure about an editor feature, say so.";

        matjson::Value body = matjson::makeObject({
            {"model", Mod::get()->getSettingValue<std::string>("model")},
            {"messages", std::vector<matjson::Value>{
                matjson::makeObject({{"role", "system"}, {"content", system}}),
                matjson::makeObject({{"role", "user"}, {"content", context + "\nRequest: " + request}}),
            }},
        });
        auto req = web::WebRequest();
        req.header("Authorization", "Bearer " + key);
        req.bodyJSON(body);
        req.timeout(asp::Duration::fromSecs(120));
        show_("Думаю... не закрывай это окно");
        m_task.spawn(req.post(Mod::get()->getSettingValue<std::string>("url")),
            [this, decorate](web::WebResponse res) { done(decorate, res); });
    }

    // Built-in styles: thin lines on open block edges, no AI needed
    void preset(int style) {
        std::vector<CCPoint> blocks;
        auto selected = CCArray::create();
        if (auto many = m_ui->getSelectedObjects()) selected->addObjectsFromArray(many);
        if (selected->count() == 0 && m_ui->m_selectedObject) selected->addObject(m_ui->m_selectedObject);
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            if (obj->m_objectType == GameObjectType::Solid)
                blocks.push_back({obj->getPositionX(), obj->getPositionY() - 90.f});
        }
        if (blocks.empty()) return show_("Выдели обычные блоки");

        auto has = [&](float x, float y) {
            return std::any_of(blocks.begin(), blocks.end(), [&](CCPoint p) {
                return std::abs(p.x - x) < 5.f && std::abs(p.y - y) < 5.f;
            });
        };
        std::string level;
        int count = 0;
        int color = 990 + style;
        auto add = [&](int id, float x, float y, float rot, float sx, float sy) {
            if (count++ >= 1500) return;
            level += fmt::format("1,{},2,{},3,{},6,{},128,{},129,{},21,{},24,3,121,1,57,9999;",
                id, x, y, rot, sx, sy, color);
        };
        for (auto p : blocks) {
            // dx, dy: direction of the four neighbours
            for (auto [dx, dy] : {std::pair{0, 1}, {0, -1}, {1, 0}, {-1, 0}}) {
                if (has(p.x + dx * 30.f, p.y + dy * 30.f)) continue;
                float sx = dx ? .08f : 1.f, sy = dy ? .08f : 1.f;
                add(1, p.x + dx * 13.8f, p.y + dy * 13.8f, 0, sx, sy);
                if (style == 1) add(1, p.x + dx * 8.f, p.y + dy * 8.f, 0, dx ? .04f : .6f, dy ? .04f : .6f);
                if (style == 2 && dy) add(18, p.x, p.y + dy * 23.f, dy > 0 ? 0.f : 180.f, 1.f, .6f);
            }
        }

        static constexpr ccColor3B colors[] = {{255, 255, 255}, {0, 255, 220}, {170, 110, 60}};
        auto editor = m_ui->m_editorLayer;
        if (auto action = editor->m_levelSettings->m_effectManager->getColorAction(color)) {
            action->m_color = colors[style];
            action->m_fromColor = colors[style];
        }
        auto created = editor->createObjectsFromString(level, true, true);
        if (!created || !created->count()) return show_("Объекты не создались");
        editor->addToUndoList(UndoObject::createWithArray(created, UndoCommand::Paste), false);
        show_(fmt::format("Готово, добавлено объектов: {}", created->count()));
    }

    void clearDeco() {
        auto editor = m_ui->m_editorLayer;
        std::vector<GameObject*> found;
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            if (!obj->m_groups) continue;
            for (int i = 0; i < obj->m_groupCount; i++) {
                if (obj->m_groups->at(i) == 9999) {
                    found.push_back(obj);
                    break;
                }
            }
        }
        m_ui->deselectAll();
        for (auto obj : found) editor->removeObject(obj, true);
        show_(fmt::format("Убрано объектов: {}", found.size()));
    }

    void done(bool decorate, web::WebResponse const& res) {
        if (!res.ok()) return show_(fmt::format("Ошибка {}: {}", res.code(), res.string().unwrapOr(std::string(res.errorMessage()))));
        auto json = res.json().unwrapOr(matjson::Value());
        auto answer = json["choices"][0]["message"]["content"].asString().unwrapOr("");
        if (answer.empty()) return show_("ИИ прислал пустой ответ");
        if (!decorate) return show_(answer);

        auto a = answer.find('['), b = answer.rfind(']');
        if (a == std::string::npos || b == std::string::npos || b < a) return show_("Не понял ответ ИИ:\n" + answer);
        auto parsed = matjson::parse(answer.substr(a, b - a + 1));
        if (!parsed) return show_("ИИ сломал JSON, нажми ещё раз");

        std::string level;
        int count = 0;
        for (auto const& o : parsed.unwrap()) {
            int id = static_cast<int>(o["id"].asInt().unwrapOr(0));
            auto x = o["x"].asDouble(), y = o["y"].asDouble();
            if (id <= 0 || !x || !y || count >= 300) continue;
            // 121 = NoTouch, so decoration never affects gameplay; 24 = Z layer (B2)
            level += fmt::format("1,{},2,{},3,{},6,{},32,{},24,1,25,{},121,1,57,9999;",
                id, x.unwrap(), y.unwrap(), o["rot"].asDouble().unwrapOr(0),
                std::clamp(o["scale"].asDouble().unwrapOr(1), 0.1, 4.0),
                o["z"].asInt().unwrapOr(0));
            count++;
        }
        if (!count) return show_("ИИ не предложил ни одного объекта");

        auto editor = m_ui->m_editorLayer;
        auto created = editor->createObjectsFromString(level, true, true);
        if (!created || !created->count()) return show_("Объекты не создались");
        editor->addToUndoList(UndoObject::createWithArray(created, UndoCommand::Paste), false);
        show_(fmt::format("Готово, добавлено объектов: {}. Не нравится - нажми отмену в редакторе.", created->count()));
    }

public:
    static AIPopup* create(EditorUI* ui) {
        auto ret = new AIPopup();
        if (ret->init(ui)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(AIEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto item = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("AI"), [this](auto) {
            AIPopup::create(this)->show();
        });
        auto win = CCDirector::get()->getWinSize();
        item->setPosition({win.width - 35.f, win.height / 2.f + 25.f});
        menu->addChild(item);
        menu->setID("ai-menu"_spr);
        this->addChild(menu, 100);
        return true;
    }
};
