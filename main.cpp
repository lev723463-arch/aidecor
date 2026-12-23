#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
using namespace geode::prelude;

// OpenRouter model IDs can change. A custom ID in mod settings overrides this list.
static char const* models[] = {
 "google/gemini-2.5-flash", "google/gemini-2.5-pro",
 "anthropic/claude-sonnet-4", "anthropic/claude-opus-4",
 "openai/gpt-4.1", "deepseek/deepseek-chat", "x-ai/grok-3",
 "qwen/qwen3-235b-a22b", "mistralai/mistral-large", "meta-llama/llama-3.3-70b-instruct"
};
static constexpr int modelCount = sizeof(models)/sizeof(models[0]);
static int modelIndex() { return std::clamp(Mod::get()->getSavedValue<int>("model-index", 0), 0, modelCount-1); }
static std::string currentModel() {
 auto custom = Mod::get()->getSettingValue<std::string>("model");
 return custom.empty() ? models[modelIndex()] : custom;
}
static CCLabelTTF* text(std::string const& s, float size) { return CCLabelTTF::create(s.c_str(), "Arial", size); }
class AIPopup : public geode::Popup {
 EditorUI* m_ui = nullptr;
 TextInput* m_input = nullptr;
 ScrollLayer* m_scroll = nullptr;
 async::TaskHolder<web::WebResponse> m_task;
 std::string m_prompt;
 void show_(std::string const& s) {
  auto c = m_scroll->m_contentLayer; c->removeAllChildren();
  auto l = CCLabelTTF::create(s.c_str(), "Arial", 12.f, {340.f, 0.f}, kCCTextAlignmentLeft);
  float h = std::max(62.f, l->getContentSize().height); c->setContentSize({350.f,h});
  l->setAnchorPoint({0,1}); l->setPosition({5,h}); c->addChild(l); m_scroll->scrollToTop();
 }
 void button(std::string const& caption, CCPoint pos, geode::Function<void()> fn) {
  auto bg = CCScale9Sprite::create("GJ_button_01.png"); bg->setContentSize({110,28});
  auto l = text(caption, 12); l->setPosition({55,14}); bg->addChild(l);
  auto item = CCMenuItemExt::createSpriteExtra(bg,[fn=std::move(fn)](auto) mutable { fn(); });
  item->setPosition(pos); m_buttonMenu->addChild(item);
 }
 void status() {
  auto model=currentModel(); auto key="limit-"+model;
  auto st=Mod::get()->getSavedValue<std::string>(key, "");
  show_("Model: " + model + "\n" + (st.empty() ? "Limit: unknown" : st));
 }
 void nextModel() {
  Mod::get()->setSavedValue<int>("model-index", (modelIndex()+1)%modelCount);
  status();
 }
 bool init(EditorUI* ui) {
  if (!Popup::init(380,300)) return false; m_ui=ui; setTitle("AI Decor");
  m_input=TextInput::create(350,"Prompt", "chatFont.fnt"); m_input->setCommonFilter(CommonFilter::Text);
  m_input->setMaxCharCount(500); m_mainLayer->addChildAtPosition(m_input,Anchor::Center,{0,85});
  button("Paste text",{70,163},[this]{m_prompt=utils::clipboard::read(); m_input->setString(""); show_(m_prompt);});
  button("Decorate",{190,163},[this]{ask(true);});
  button("Ask",{310,163},[this]{ask(false);});
  button("Next model",{70,130},[this]{nextModel();});
  button("Limit",{190,130},[this]{status();});
  button("Save key",{310,130},[this]{auto k=utils::string::trim(utils::clipboard::read()); if(k.empty()) return show_("Clipboard empty"); Mod::get()->setSavedValue<std::string>("key",k); show_("Key saved");});
  button("Clear decor",{190,18},[this]{clearDeco();});
  m_scroll=ScrollLayer::create({350,82}); m_scroll->setPosition({15,37}); m_mainLayer->addChild(m_scroll);
  status(); return true;
 }
 void ask(bool decorate) {
  std::string request=m_input->getString(); if(request.empty()) request=m_prompt;
  auto key=Mod::get()->getSavedValue<std::string>("key");
  if(key.empty()) return show_("Save API key first");
  if(request.empty()) return show_("Enter a prompt");
  if(m_task.isPending()) return show_("Request in progress");
  auto selected=CCArray::create();
  if(auto many=m_ui->getSelectedObjects()) selected->addObjectsFromArray(many);
  if(!selected->count() && m_ui->m_selectedObject) selected->addObject(m_ui->m_selectedObject);
  if(decorate && !selected->count()) return show_("Select objects first");
  float x1=1e9f,y1=1e9f,x2=-1e9f,y2=-1e9f; std::string objects;
  int n=0;
  for(auto obj:CCArrayExt<GameObject*>(selected)) {
   float x=obj->getPositionX(),y=obj->getPositionY()-90.f;
   x1=std::min(x1,x); x2=std::max(x2,x); y1=std::min(y1,y); y2=std::max(y2,y);
   if(n++<300) objects+=fmt::format("[{},{:.1f},{:.1f}] ",obj->m_objectID,x,y);
  }
  std::string context=selected->count()?fmt::format("Bounds x {}..{}, y {}..{}. Objects [id,x,y]: {}",x1,x2,y1,y2,objects):"No selection.";
  std::string system=decorate?
   "Decorate the selected Geometry Dash area in a coherent style. Include spikes, saws, portals, orbs, pads, blocks, background and glow where appropriate. Do not replace or move gameplay objects. One block = 30 units. Return ONLY a JSON array of decorative objects: {\"id\":int,\"x\":number,\"y\":number,\"rot\":number,\"scale\":number,\"z\":int}. Use known GD decorative object IDs only; do not create gameplay objects or triggers. At most 300 objects. Stay near the selected area. Use glow and detail where possible. Do not invent IDs if unsure.":
   "You are a Geometry Dash editor teacher. Explain building and decoration in short practical steps. Answer in the user's language.";
  auto model=currentModel();
  auto body=matjson::makeObject({{"model",model},{"messages",std::vector<matjson::Value>{
   matjson::makeObject({{"role","system"},{"content",system}}),
   matjson::makeObject({{"role","user"},{"content",context+"\nRequest: "+request}})}}});
  auto req=web::WebRequest(); req.header("Authorization","Bearer "+key); req.bodyJSON(body); req.timeout(asp::Duration::fromSecs(120));
  show_("Thinking... "+model);
  m_task.spawn(req.post(Mod::get()->getSettingValue<std::string>("url")),[this,decorate,model](web::WebResponse res){done(decorate,model,res);});
 }
 void done(bool decorate,std::string const& model,web::WebResponse const& res) {
  if(res.code()==429) { Mod::get()->setSavedValue<std::string>("limit-"+model,"Rate limit reached (HTTP 429)"); return show_("Limit reached. Choose another model."); }
  if(!res.ok()) return show_(fmt::format("HTTP {}: {}",res.code(),res.string().unwrapOr(std::string(res.errorMessage()))));
  Mod::get()->setSavedValue<std::string>("limit-"+model,"");
  auto json=res.json().unwrapOr(matjson::Value());
  auto answer=json["choices"][0]["message"]["content"].asString().unwrapOr("");
  if(answer.empty()) return show_("Empty response"); if(!decorate) return show_(answer);
  auto a=answer.find('['),b=answer.rfind(']'); if(a==std::string::npos || b<a) return show_("Invalid JSON response");
  auto parsed=matjson::parse(answer.substr(a,b-a+1)); if(!parsed) return show_("Invalid JSON response");
  std::string level; int count=0;
  for(auto const& o:parsed.unwrap()) {
   int id=static_cast<int>(o["id"].asInt().unwrapOr(0)); auto x=o["x"].asDouble(),y=o["y"].asDouble();
   // Restrict to known decorative IDs from the original project. Never spawn AI-specified gameplay IDs.
   if((id<15 || id>21) || !x || !y || count>=300) continue;
   double xx=x.unwrap(), yy=y.unwrap(); if(!std::isfinite(xx)||!std::isfinite(yy)||std::abs(xx)>1000000||std::abs(yy)>1000000) continue;
   level+=fmt::format("1,{},2,{},3,{},6,{},32,{},24,1,25,0,121,1,57,9999;",id,xx,yy,o["rot"].asDouble().unwrapOr(0),std::clamp(o["scale"].asDouble().unwrapOr(1),0.1,4.0)); count++;
  }
  if(!count) return show_("No supported decorative IDs returned");
  auto editor=m_ui->m_editorLayer; auto created=editor->createObjectsFromString(level,true,true);
  if(!created || !created->count()) return show_("Could not create objects");
  editor->addToUndoList(UndoObject::createWithArray(created,UndoCommand::Paste),false);
  show_(fmt::format("Added {} objects. Use Undo to revert.",created->count()));
 }
 void clearDeco() {
  auto editor=m_ui->m_editorLayer; std::vector<GameObject*> found;
  for(auto obj:CCArrayExt<GameObject*>(editor->m_objects)) {
   if(!obj->m_groups) continue;
   for(int i=0;i<obj->m_groupCount;i++) if(obj->m_groups->at(i)==9999) {found.push_back(obj);break;}
  }
  m_ui->deselectAll(); for(auto obj:found) editor->removeObject(obj,true);
  show_(fmt::format("Removed {} objects",found.size()));
 }
public:
 static AIPopup* create(EditorUI* ui) { auto p=new AIPopup(); if(p->init(ui)){p->autorelease();return p;} delete p;return nullptr; }
};
class $modify(AIEditorUI, EditorUI) {
 bool init(LevelEditorLayer* editor) {
  if(!EditorUI::init(editor)) return false;
  auto menu=CCMenu::create(); menu->setPosition({0,0});
  auto item=CCMenuItemExt::createSpriteExtra(ButtonSprite::create("AI"),[this](auto){if(auto p=AIPopup::create(this)) p->show();});
  auto win=CCDirector::get()->getWinSize(); item->setPosition({win.width-35,win.height/2+25});
  menu->addChild(item); menu->setID("ai-menu"_spr); this->addChild(menu,100); return true;
 }
};
