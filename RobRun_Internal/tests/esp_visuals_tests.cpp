#include "esp_visuals.h"
#include "esp_preview_fixtures.h"
#include "renderer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace {
enum class Kind { Line, Fill, Outline, Circle, Text, Icon };
struct Call { Kind kind; float x = 0,y = 0,w = 0,h = 0,weight = 0; uint32_t color = 0; std::string text; };
std::vector<Call> calls;
int checks = 0;
void Check(bool value, const char* label) {
    ++checks; if (!value) { std::fprintf(stderr,"FAIL: %s\n",label); std::exit(1); }
}
bool Near(float a,float b) { return std::fabs(a - b) < 0.001f; }
size_t Count(Kind kind) { return static_cast<size_t>(std::count_if(calls.begin(),calls.end(),[=](const Call& c) { return c.kind == kind; })); }
bool HasText(const char* text) {
    return std::any_of(calls.begin(),calls.end(),[=](const Call& c) { return c.kind == Kind::Text && c.text.find(text) != std::string::npos; });
}
float TextHeightFor(const char* text) {
    for (const auto& call : calls) if (call.kind == Kind::Text && call.text == text) return call.h;
    return -1;
}
std::vector<Call> Icons() {
    std::vector<Call> result;
    for (const auto& call : calls) if (call.kind == Kind::Icon) result.push_back(call);
    return result;
}
void CheckIconBounds(float width, float height) {
    for (const auto& call : calls) if (call.kind == Kind::Icon)
        Check(std::isfinite(call.x) && std::isfinite(call.y) && call.w > 0 && call.h > 0 &&
            call.x >= 0 && call.y >= 0 && call.x + call.w <= width + 0.01f && call.y + call.h <= height + 0.01f,
            "weapon icons remain finite and fully inside the viewport");
}
rr::Config Bare() {
    rr::Config c{}; c.espBoxes = c.espSkeleton = c.espArmorBar = c.espHealthBar = c.espHeadDot = c.espSnaplines = false;
    c.espRoleTag = c.espDistance = c.espWeaponName = c.espWeaponIcon = c.espWeaponTier = false;
    c.espOutline = false; return c;
}
rr::esp_visuals::FrameStats Draw(const rr::esp_visuals::Character& c,const rr::Config& cfg,int w = 640,int h = 480) {
    calls.clear(); return rr::esp_visuals::DrawFrame(std::span<const rr::esp_visuals::Character>(&c,1),w,h,cfg);
}
}

namespace rr::renderer {
void DrawTriangleFilled(float, float, float, float, float, float, uint32_t) {}
void DrawLine(float x,float y,float bx,float by,float weight,uint32_t color) { calls.push_back({Kind::Line,x,y,bx,by,weight,color,{}}); }
void DrawRectFilled(float x,float y,float w,float h,uint32_t color) { calls.push_back({Kind::Fill,x,y,w,h,0,color,{}}); }
void DrawRectOutline(float x,float y,float w,float h,float weight,uint32_t color) { calls.push_back({Kind::Outline,x,y,w,h,weight,color,{}}); }
void DrawCircleFilled(float x,float y,float radius,uint32_t color,int) { calls.push_back({Kind::Circle,x,y,radius,0,0,color,{}}); }
float MeasureTextWidth(const char* text,float scale) { return static_cast<float>(std::strlen(text)) * 7 * scale; }
float GetTextHeight(float scale) { return 14 * scale; }
void DrawText(float x,float y,uint32_t color,const char* text,float scale) { calls.push_back({Kind::Text,x,y,MeasureTextWidth(text,scale),GetTextHeight(scale),0,color,text}); }
void DrawTextShadowed(float x,float y,uint32_t color,const char* text,float scale) { DrawText(x,y,color,text,scale); }
}
namespace rr::weapon_esp {
Snapshot DescribeId(const char* id) {
    Snapshot s{}; if (!id) return s;
    std::snprintf(s.id.data(),s.id.size(),"%s",id); std::snprintf(s.name.data(),s.name.size(),"KL 545");
    std::snprintf(s.baseName.data(),s.baseName.size(),"KL 545"); std::snprintf(s.family.data(),s.family.size(),"kl545");
    const char* tier = std::strstr(id,"_m"); s.tier = static_cast<uint8_t>(tier ? tier[2] - '0' : 0);
    s.tierKnown = tier && s.tier >= 1 && s.tier <= 3; s.iconIndex = 0; s.valid = true; return s;
}
bool IconSize(const Snapshot& s,float maxW,float maxH,float& w,float& h) {
    w = h = 0; if (!s.valid || s.iconIndex < 0) return false;
    w = (std::min)(maxW,maxH * 2.7f); h = w / 2.7f; return true;
}
bool DrawIcon(const Snapshot& s,float x,float y,float w,float h,uint32_t color) {
    if (!s.valid) return false; calls.push_back({Kind::Icon,x,y,w,h,0,color,{}}); return true;
}
}

int main() {
    using namespace rr; using namespace rr::esp_visuals;
    auto c = test::EspCharacter(260,80,220,1); Config cfg = Bare();
    Check(Draw(c,cfg,0,480).characters == 0 && calls.empty(),"invalid viewport produces no draw calls");
    c.boxLeft = std::numeric_limits<float>::quiet_NaN();
    Check(Draw(c,cfg).characters == 0 && calls.empty(),"nonfinite copied bounds fail closed");
    c = test::EspCharacter(260,80,220,1);
    cfg.espSkeleton = true; cfg.espDeclutter = false;
    using J = pose::Joint;
    c.jointMask = pose::Bit(J::Head) | pose::Bit(J::Neck) | pose::Bit(J::Chest) | pose::Bit(J::Spine) | pose::Bit(J::Pelvis);
    auto stats = Draw(c,cfg);
    Check(stats.skeletons == 1 && Count(Kind::Line) == 4,"five real central joints produce exactly four skeleton links");
    Check(Near(calls[0].x,c.joints[static_cast<size_t>(J::Head)].x) && Near(calls[0].y,c.joints[static_cast<size_t>(J::Head)].y),"skeleton retains copied joint coordinates");
    Check((calls[0].color & 255u) > 200 && ((calls[0].color >> 8) & 255u) > 200 && (calls[0].color >> 24) == 191,
        "skeleton uses neutral light ink at configured opacity");
    cfg.espOutline = true; Draw(c,cfg);
    Check(Count(Kind::Line) == 8 && Near(calls[0].weight,calls[1].weight + 2),"skeleton outline adds a dark stroke without changing geometry");
    cfg = Bare(); cfg.espBoxes = true; cfg.espCornerBox = false; cfg.espOutline = true;
    Draw(c,cfg); Check(Count(Kind::Outline) == 2,"full box retains native outline primitives");
    Check(Near(calls[0].x,c.boxLeft) && Near(calls[0].w,c.boxRight - c.boxLeft) && Near(calls[1].weight,cfg.espBoxThickness),
        "full box and outline retain exact copied bounds and user weight");
    cfg = Bare(); cfg.espHealthBar = true; c.health = 25; c.maxHealth = 100;
    Draw(c,cfg); Check(Count(Kind::Fill) == 2 && Near(calls[1].h,55) && Near(calls[1].w,2),"health is a slim continuous proportion of character height");
    cfg.espArmorBar = true;
    Draw(c, cfg);
    Check(Count(Kind::Fill) == 2, "unknown armor omits the second bar");
    c.armor = 120; c.maxArmor = 80;
    Draw(c, cfg);
    Check(calls.size() == 4 && Near(calls[3].h, 220) && Near(calls[3].x, calls[1].x - 5),
        "armor fills independently beside health and clamps to its maximum");
    cfg.espHealthBar = false;
    c.armor = 20;
    Draw(c, cfg);
    Check(calls.size() == 2 && Near(calls[1].h, 55) && Near(calls[1].x, c.boxLeft - 5),
        "armor alone uses the inner lane and its own maximum");
    c.armor = 0;
    Draw(c, cfg);
    Check(calls.size() == 1, "depleted armor draws an empty track");
    c.maxArmor = 0;
    Draw(c, cfg);
    Check(calls.empty(), "missing armor capacity omits the track");
    cfg = Bare(); cfg.espHeadDot = true; c.headX = 12; c.headY = 13;
    Draw(c,cfg); Check(Count(Kind::Circle) == 1 && Near(calls[0].x,c.joints[static_cast<size_t>(J::Head)].x) && calls[0].w <= 1.5f,
        "small head marker uses real head joint before fallback coordinates");
    cfg = Bare(); cfg.espRoleTag = cfg.espDistance = cfg.espWeaponIcon = cfg.espWeaponName = cfg.espWeaponTier = true;
    c = test::EspCharacter(655,-8,190,1,"kl545_m2"); cfg.espDeclutter = false;
    stats = Draw(c,cfg);
    Check(stats.labels == 2 && HasText("MK II") && Count(Kind::Icon) == 1,"equipment row includes actual icon and verified ASCII tier badge");
    const float weaponLabelHeight = TextHeightFor("KL 545"), tierLabelHeight = TextHeightFor("MK II");
    cfg.espWeaponScale = 0.5f; Draw(c,cfg);
    Check(weaponLabelHeight > 0 && tierLabelHeight > 0 && Near(TextHeightFor("KL 545"),weaponLabelHeight) &&
        Near(TextHeightFor("MK II"),tierLabelHeight),"icon scale does not shrink weapon or tier text");
    cfg.espWeaponScale = 0.85f; Draw(c,cfg);
    for (const auto& call : calls) if (call.kind == Kind::Text || call.kind == Kind::Icon || call.kind == Kind::Fill)
        Check(call.x >= 0 && call.y >= 0 && call.x + call.w <= 640.01f && call.y + call.h <= 480.01f,"edge label and icon blocks remain inside viewport");
    c = test::EspCharacter(260,80,220,1); c.weapon.tierKnown = false;
    Draw(c,cfg); Check(!HasText("MK "),"unverified weapon variants never invent a tier badge");
    cfg.espDeclutter = true;
    std::array<Character,2> overlap{test::EspCharacter(260,80,220,8),test::EspCharacter(260,80,220,2)};
    overlap[0].role = 2; overlap[0].distanceM = 90; overlap[1].role = 3; overlap[1].distanceM = 20;
    calls.clear(); stats = DrawFrame(overlap,640,480,cfg);
    Check(stats.characters == 2 && Count(Kind::Icon) == 2 && stats.collisionSuppressed > 0 && HasText("COP") && !HasText("ROBBER"),
        "nearest target keeps text priority while each overlapping target retains its known weapon icon");
    const auto orderedIcons = Icons();
    CheckIconBounds(640,480);
    std::swap(overlap[0],overlap[1]); calls.clear(); const auto reversed = DrawFrame(overlap,640,480,cfg);
    Check(reversed.labels == stats.labels && reversed.collisionSuppressed == stats.collisionSuppressed && !HasText("ROBBER") && Count(Kind::Icon) == 2,
        "decluttering priority does not depend on snapshot input order");
    const auto reversedIcons = Icons();
    for (size_t i = 0; i < orderedIcons.size(); ++i)
        Check(Near(orderedIcons[i].x,reversedIcons[i].x) && Near(orderedIcons[i].y,reversedIcons[i].y) &&
            Near(orderedIcons[i].w,reversedIcons[i].w) && Near(orderedIcons[i].h,reversedIcons[i].h),
            "crowded icon placement is deterministic after snapshot order changes");
    c = test::EspCharacter(260,80,20,1); stats = Draw(c,cfg);
    Check(stats.characters == 1 && Count(Kind::Icon) == 1 && !HasText("KL 545") && !HasText("MK "),
        "tiny distant targets retain a weapon image while optional unreadable text is reduced");
    c = test::EspCharacter(260,80,10,1); c.role = 2; c.distanceM = 185.0f;
    cfg.espSkeleton = true; cfg.espRoleTag = true; cfg.espDistance = true; cfg.espDeclutter = true;
    stats = Draw(c,cfg);
    Check(stats.characters == 1 && stats.skeletons == 1 && HasText("ROBBER") && HasText("185m"),
        "distant characters keep skeleton and role tag visible even with declutter enabled");
    c = test::EspCharacter(260,80,190,1); c.role = 2; c.isHidden = true;
    {
        auto hidCfg = Bare();
        hidCfg.espRoleTag = true;
        Draw(c, hidCfg);
        Check(HasText("ROBBER [HIDDEN]"), "hidden players display clear HIDDEN tag on ESP");
    }
    cfg.espSkeleton = false;
    c = test::EspCharacter(260,80,20,1);
    cfg.espDeclutter = false; stats = Draw(c,cfg);
    Check(stats.labels > 0 && Count(Kind::Icon) == 1,"disabling declutter restores explicitly enabled small-target detail");
    cfg = Bare(); cfg.espWeaponIcon = true; cfg.espDeclutter = true;
    constexpr std::array<float,5> iconHeights{20,47,48,64,65};
    for (float height : iconHeights) {
        c = test::EspCharacter(260,80,height,1); stats = Draw(c,cfg);
        Check(stats.characters == 1 && Count(Kind::Icon) == 1,
            "icon-only configuration keeps images across both former projected-height cutoffs");
        CheckIconBounds(640,480);
    }
    cfg.espWeaponIcon = false; c = test::EspCharacter(260,80,220,1); Draw(c,cfg);
    Check(Count(Kind::Icon) == 0 && calls.empty(),"disabling the weapon icon setting removes the image");
    cfg.espWeaponName = cfg.espWeaponTier = true; Draw(c,cfg);
    Check(Count(Kind::Icon) == 0 && HasText("KL 545") && HasText("MK II"),
        "weapon names and verified tiers remain independently configurable without icons");
    cfg.espWeaponIcon = true; c.weapon.iconIndex = -1; Draw(c,cfg);
    Check(Count(Kind::Icon) == 0 && HasText("KL 545"),
        "a valid unmapped weapon retains available text without inventing a gun image");
    cfg.espWeaponName = cfg.espWeaponTier = false; Draw(c,cfg);
    Check(Count(Kind::Icon) == 0 && calls.empty(),"unmapped icon-only weapons emit no unrelated image");
    c.weapon = {}; Draw(c,cfg);
    Check(Count(Kind::Icon) == 0 && calls.empty(),"unarmed characters emit no fabricated weapon image");
    constexpr std::array<std::array<float,2>,4> edges{{{{-3,-10}},{{639,-10}},{{-3,465}},{{639,465}}}};
    for (const auto& edge : edges) {
        c = test::EspCharacter(edge[0],edge[1],35,1); stats = Draw(c,cfg);
        Check(stats.characters == 1 && Count(Kind::Icon) == 1,
            "partially visible edge characters keep their known weapon image");
        CheckIconBounds(640,480);
    }
    std::array<Character,12> crowded{};
    for (size_t i = 0; i < crowded.size(); ++i) {
        crowded[i] = test::EspCharacter(260,80,20,static_cast<int>(i + 1));
        crowded[i].distanceM = 20 + static_cast<float>(i);
    }
    calls.clear(); stats = DrawFrame(crowded,640,480,cfg);
    Check(stats.characters == crowded.size() && Count(Kind::Icon) == crowded.size(),
        "dense overlapping players retain every known weapon image when decluttering is enabled");
    CheckIconBounds(640,480);
    c = test::EspCharacter(260,80,220,1); c.isDead = true;
    Check(Draw(c,cfg).characters == 0,"ESP death filter uses independent ESP setting");
    cfg.espHideDead = false; c.isTeammate = true; cfg.espHideTeammates = true;
    Check(Draw(c,cfg).characters == 0,"ally filter rejects hidden teammates");
    c.isTeammate = false; c.distanceM = cfg.espMaxDistance + 1;
    Check(Draw(c,cfg).characters == 0,"distance boundary rejects out-of-range copied targets");
    cfg = Config{}; cfg.espEnabled = false; calls.clear(); DrawPreview(30,40,308,184,cfg);
    Check(!calls.empty(),"menu preview draws the same enabled components independently of live ESP switch");
    for (const auto& call : calls) if (call.kind == Kind::Text || call.kind == Kind::Icon)
        Check(call.x >= 33 && call.y >= 43 && call.x + call.w <= 335.01f && call.y + call.h <= 221.01f,"preview labels stay inside its local viewport");
    calls.clear(); DrawPreview(30,40,312,72,cfg); Check(!calls.empty(),"compact menu preview handles short positive rectangles");
    cfg = Bare();
    cfg.espSkeleton = true;
    const auto previewBones = [&](float frame) {
        calls.clear();
        DrawPreview(30, 40, 240, 280, cfg, frame);
        std::vector<std::array<float, 4>> lines;
        for (const auto& call : calls) if (call.kind == Kind::Line)
            lines.push_back({call.x, call.y, call.w, call.h});
        return lines;
    };
    const auto contact = previewBones(0.0f);
    Check(contact.size() == 18 && contact != previewBones(0.25f), "walk cycle articulates the full preview skeleton");
    Check(contact == previewBones(1.0f), "walk pose loops exactly at the timeline endpoints");
    cfg.espSkeleton = false;
    Check(previewBones(0.25f).empty(), "disabling skeleton hides every preview bone");
    std::array<Character,esp::kMaxTargets + 12> bounded{};
    for (size_t i = 0; i < bounded.size(); ++i) bounded[i] = test::EspCharacter(260,80,220,static_cast<int>(i));
    calls.clear(); stats = DrawFrame(bounded,640,480,Bare());
    Check(stats.characters == esp::kMaxTargets,"draw work is bounded to the capture target limit");
    cfg = Bare(); cfg.espWeaponIcon = true; cfg.espDeclutter = true;
    calls.clear(); stats = DrawFrame(bounded,640,480,cfg);
    Check(stats.characters == esp::kMaxTargets && Count(Kind::Icon) == esp::kMaxTargets,
        "icon retention covers the bounded target capacity without drawing extra supplied characters");
    CheckIconBounds(640,480);

    // Player inventory value badge renders strictly for players when enabled and non-negative.
    cfg = Bare();
    cfg.espInventoryValue = true;
    c = test::EspCharacter(260,80,220,9);
    c.isPlayer = true;
    c.inventoryValue = 42500;
    Draw(c,cfg);
    Check(HasText("$42,500"), "player inventory value renders formatted currency badge");
    c.isPlayer = false;
    Draw(c,cfg);
    Check(!HasText("$42,500"), "NPC targets never emit player inventory value badge");
    c.isPlayer = true;
    cfg.espInventoryValue = false;
    Draw(c,cfg);
    Check(!HasText("$42,500"), "disabling espInventoryValue hides inventory value badge");

    // Both WalkPreview (308x184+) and Appearance Preview (316x176) render sample $42,500 without clipping or dropping.
    cfg = Config{};
    cfg.espEnabled = true;
    cfg.espInventoryValue = true;
    cfg.espRoleTag = true;
    cfg.espDistance = true;
    cfg.espDeclutter = true;
    calls.clear();
    DrawPreview(30, 40, 308, 184, cfg);
    Check(HasText("$42,500"), "walk preview shows sample $42,500 badge when espInventoryValue is enabled");
    calls.clear();
    DrawPreview(30, 40, 316, 176, cfg);
    Check(HasText("$42,500"), "appearance preview shows sample $42,500 badge when espInventoryValue is enabled");
    std::printf("PASS: %d ESP visuals checks\n",checks);
}
