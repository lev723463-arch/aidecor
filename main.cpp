#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
using namespace geode::prelude;

// Offline presets. Patterns are original procedural interpretations, not level copies.
struct Style { char const* name; unsigned rgb; int motif; };
static Style const styles[] = {
 {"TON 618",0xffaa55,0},{"Кровавый",0xb81838,1},{"Весёлый",0x55caff,2},
 {"Crazy Time",0xf653ff,3},{"Crazy 2",0x36cfff,4},{"Crazy 3",0xff70ba,5},
 {"Лимбо",0x819bb9,6},{"Джунгли",0x48bf60,7},{"Под водой",0x18b6dd,8},{"Тидал Вейв",0x36e4d3,9},
 {"Неон",0xff42b8,3},{"Лава",0xff6929,1},{"Лёд",0x9beaff,6},{"Киберпанк",0xc94cff,4},
 {"Пустыня",0xe7b05d,9},{"Гроза",0x829aff,4},{"Космос",0x9873ff,0},{"Кристаллы",0x77edff,6},
 {"Демон",0xe83739,1},{"Ангел",0xffdf84,0},{"Токсин",0xa1ed36,8},{"Завод",0xc39b71,4},
 {"Вулкан",0xff5225,1},{"Закат",0xff9578,9},{"Полярное сияние",0x53f6b2,5},{"Глубоководье",0x4484d8,8},
 {"Пиратский",0xc68a52,7},{"Замок",0x9c9eac,6},{"Призрачный",0xb1aaff,0},{"Конфетный",0xff84bb,5},
 {"Игрушечный",0xffc94a,3},{"Ретро",0x55ff99,4},{"Глитч",0xff36a4,4},{"Золото",0xffcf45,6},
 {"Серебро",0xc8d7e3,6},{"Лес",0x6bb56c,7},{"Осень",0xe88a35,7},{"Зима",0xc7e9ff,6},
 {"Пустота",0x7753a8,0},{"Радуга",0xff66a9,5},{"Самурай",0xf17d98,7},{"Египет",0xe7b74f,6},
 {"Лаборатория",0x60e6cf,4},{"Лазеры",0xff405e,4},{"Сны",0xb5a5ff,0},{"Чёрно-белый",0xd0d0d0,3},
 {"Водопад",0x53caff,9},{"Пчелиный",0xffc928,6},{"Космический ужас",0x9964ca,0},{"Праздничный",0xff78d3,5}
};
static constexpr int countStyles = sizeof(styles)/sizeof(styles[0]);
static ccColor3B tint(unsigned c) { return {(GLubyte)(c>>16),(GLubyte)(c>>8),(GLubyte)c}; }
static CCLabelTTF* label(std::string const& s,float size) { return CCLabelTTF::create(s.c_str(),"Arial",size); }
struct Area { float x=0,y=0,w=0,h=0; bool valid=false; };
static Area selection(EditorUI* ui) {
 auto a=CCArray::create(); if(auto many=ui->getSelectedObjects()) a->addObjectsFromArray(many);
 if(!a->count() && ui->m_selectedObject) a->addObject(ui->m_selectedObject);
 Area r; float x2=0,y2=0;
 for(auto o:CCArrayExt<GameObject*>(a)) { float x=o->getPositionX(), y=o->getPositionY();
  if(!r.valid){r.x=x2=x;r.y=y2=y;r.valid=true;} else {r.x=std::min(r.x,x);r.y=std::min(r.y,y);x2=std::max(x2,x);y2=std::max(y2,y);} }
 if(r.valid){r.w=x2-r.x;r.h=y2-r.y;} return r;
}
class DecorPopup : public geode::Popup {
 EditorUI* ui=nullptr; Area area; int index=0; CCNode* preview=nullptr; CCLabelTTF* title=nullptr;
 void btn(char const* name, CCPoint pos, std::function<void()> fn) {
  auto bg=CCScale9Sprite::create("GJ_button_01.png"); bg->setContentSize({88,27});
  auto l=label(name,12); l->setPosition({44,13.5f}); bg->addChild(l);
  auto item=CCMenuItemExt::createSpriteExtra(bg,[fn](auto){fn();}); item->setPosition(pos); m_buttonMenu->addChild(item);
 }
 void redraw() {
  title->setString(fmt::format("{} / {}: {}",index+1,countStyles,styles[index].name).c_str());
  preview->removeAllChildren();
  auto bg=CCLayerColor::create({18,22,34,255},320,100); preview->addChild(bg);
  auto const& s=styles[index];
  // Schematic preview of the selected bounds and procedural motif.
  for(int i=0;i<16;i++) { auto p=CCLayerColor::create({tint(s.rgb).r,tint(s.rgb).g,tint(s.rgb).b,100},12,12);
   p->setPosition({8.f+(i%8)*38.f,12.f+(i/8)*35.f}); bg->addChild(p); }
  auto mark=label(s.motif==2?"☀  ☁  ☀":s.motif==0?"✦  ◉  ✦":s.motif==1?"◆  ◆  ◆":s.motif==4?"▦  ▦  ▦":"✧  ✧  ✧",22);
  mark->setColor(tint(s.rgb));mark->setPosition({160,78});bg->addChild(mark);
 }
 void apply() {
  if(!area.valid) return;
  // Use only the original project's allowed object IDs. Group 9999 identifies generated objects.
  // The placement is bounded and deterministic; never deletes selected objects.
  std::string objects; int n=0; auto const& s=styles[index];
  int cols=std::clamp((int)(area.w/30)+1,1,80), rows=std::clamp((int)(area.h/30)+1,1,40);
  for(int y=0;y<rows && n<300;y++) for(int x=0;x<cols && n<300;x++) {
   int id=15+((s.motif+x*3+y*5+index)%7);
   float px=area.x+x*30.f, py=area.y+y*30.f;
   objects+=fmt::format("1,{},2,{:.1f},3,{:.1f},6,0,32,0.5,24,1,25,0,57,9999;",id,px,py); n++;
  }
  auto editor=ui->m_editorLayer; auto created=editor->createObjectsFromString(objects,true,true);
  if(created && created->count()) editor->addToUndoList(UndoObject::createWithArray(created,UndoCommand::Paste),false);
  this->onClose(nullptr);
 }
 bool init(EditorUI* u) {
  if(!Popup::init(380,290)) return false; ui=u; area=selection(ui); setTitle("AI Decor — офлайн");
  title=label("",15);title->setPosition({190,231});m_mainLayer->addChild(title);
  preview=CCNode::create();preview->setPosition({30,104});m_mainLayer->addChild(preview);
  btn("Назад",{68,88},[this]{index=(index+countStyles-1)%countStyles;redraw();});
  btn("Далее",{190,88},[this]{index=(index+1)%countStyles;redraw();});
  btn("Применить",{125,42},[this]{apply();});
  btn("Отмена",{250,42},[this]{this->onClose(nullptr);});
  if(!area.valid) title->setString("Сначала выдели объекты"); else redraw();
  return true;
 }
public:
 static DecorPopup* create(EditorUI* ui){auto p=new DecorPopup();if(p->init(ui)){p->autorelease();return p;}delete p;return nullptr;}
};
class $modify(OfflineEditorUI, EditorUI) {
 bool init(LevelEditorLayer* editor) {
  if(!EditorUI::init(editor)) return false;
  auto menu=CCMenu::create();menu->setPosition({0,0});
  auto item=CCMenuItemExt::createSpriteExtra(ButtonSprite::create("Decor"),[this](auto){if(auto p=DecorPopup::create(this))p->show();});
  auto win=CCDirector::get()->getWinSize();item->setPosition({win.width-35,win.height/2+25});menu->addChild(item);menu->setID("ai-menu"_spr);this->addChild(menu,100);return true;
 }
};
