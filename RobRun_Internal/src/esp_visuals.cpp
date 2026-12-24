#include "esp_visuals.h"
#include "appearance.h"
#include "renderer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string_view>

namespace rr::esp_visuals {
namespace {
struct Rect { float x, y, w, h; };
constexpr uint32_t kInk = 0xFFEDE7E1u;
constexpr uint32_t kShadow = 0xE0100D09u;
bool Finite(float value) { return std::isfinite(value); }
bool Overlap(Rect a, Rect b) {
    return a.x < b.x + b.w + 3 && a.x + a.w + 3 > b.x && a.y < b.y + b.h + 3 && a.y + a.h + 3 > b.y;
}
bool Valid(const Character& c, Rect view, const Config& cfg) {
    return Finite(c.boxLeft) && Finite(c.boxTop) && Finite(c.boxRight) && Finite(c.boxBottom) &&
        Finite(c.distanceM) && c.distanceM >= 0 && c.distanceM <= cfg.espMaxDistance &&
        c.boxRight > c.boxLeft && c.boxBottom > c.boxTop &&
        c.boxRight > view.x && c.boxLeft < view.x + view.w && c.boxBottom > view.y && c.boxTop < view.y + view.h &&
        !(c.isDead && cfg.espHideDead) && !(c.isTeammate && cfg.espHideTeammates);
}
void Fill(Rect r, Rect view, uint32_t color) {
    const float right = (std::min)(r.x + r.w, view.x + view.w), bottom = (std::min)(r.y + r.h, view.y + view.h);
    r.x = (std::max)(r.x, view.x); r.y = (std::max)(r.y, view.y);
    if (right > r.x && bottom > r.y) renderer::DrawRectFilled(r.x, r.y, right - r.x, bottom - r.y, color);
}
bool ClipLine(esp::Point& a, esp::Point& b, Rect view) {
    if (!Finite(a.x) || !Finite(a.y) || !Finite(b.x) || !Finite(b.y)) return false;
    const float dx = b.x - a.x, dy = b.y - a.y;
    if (!Finite(dx) || !Finite(dy)) return false;
    float begin = 0, end = 1;
    const auto clip = [&](float p, float q) {
        if (std::fabs(p) < 0.00001f) return q >= 0;
        const float t = q / p;
        if (p < 0) begin = (std::max)(begin, t); else end = (std::min)(end, t);
        return begin <= end;
    };
    if (!clip(-dx, a.x - view.x) || !clip(dx, view.x + view.w - a.x) ||
        !clip(-dy, a.y - view.y) || !clip(dy, view.y + view.h - a.y)) return false;
    b = {a.x + dx * end, a.y + dy * end}; a = {a.x + dx * begin, a.y + dy * begin}; return true;
}
void Stroke(esp::Point a, esp::Point b, float thickness, uint32_t color, Rect view, bool outline) {
    if (!ClipLine(a, b, view)) return;
    if (outline) renderer::DrawLine(a.x, a.y, b.x, b.y, thickness + 2, appearance::WithAlpha(kShadow, static_cast<int>((color >> 24) * 0.82f)));
    renderer::DrawLine(a.x, a.y, b.x, b.y, thickness, color);
}
uint32_t RoleColor(const Character& c, const Config& cfg) {
    if (!cfg.espCustomColors) return esp::RoleColor(c.role, c.isTeammate);
    const float hue = c.isTeammate ? cfg.espAllyHue : c.role == 3 ? cfg.espPoliceHue :
        (c.role == 2 || c.role == 5) ? cfg.espCriminalHue : cfg.espNeutralHue;
    return appearance::Hsv(hue, 0.65f, 0.95f, 235);
}
const char* Role(const Character& c) {
    if (c.isTeammate) return "ALLY";
    constexpr const char* roles[] = {"SETTLER","CITIZEN","ROBBER","COP","CLAN","PRISONER","HUBBER"};
    if (c.role >= 0 && c.role < static_cast<int>(std::size(roles))) return roles[c.role];
    return c.isPlayer ? "ACTOR" : "NPC";
}
bool Skeleton(const Character& c, Rect view, const Config& cfg) {
    using J = pose::Joint;
    constexpr std::pair<J, J> links[] = {
        {J::Head,J::Neck},{J::Neck,J::Chest},{J::Chest,J::Spine},{J::Spine,J::Pelvis},
        {J::Chest,J::LeftShoulder},{J::LeftShoulder,J::LeftUpperArm},{J::LeftUpperArm,J::LeftForearm},{J::LeftForearm,J::LeftHand},
        {J::Chest,J::RightShoulder},{J::RightShoulder,J::RightUpperArm},{J::RightUpperArm,J::RightForearm},{J::RightForearm,J::RightHand},
        {J::Pelvis,J::LeftUpperLeg},{J::LeftUpperLeg,J::LeftLowerLeg},{J::LeftLowerLeg,J::LeftFoot},
        {J::Pelvis,J::RightUpperLeg},{J::RightUpperLeg,J::RightLowerLeg},{J::RightLowerLeg,J::RightFoot}
    };
    bool drawn = false;
    const uint32_t color = appearance::WithAlpha(kInk, static_cast<int>(255 * std::clamp(cfg.espSkeletonOpacity, 0.1f, 1.0f)));
    const auto line = [&](J first, J second) {
        const uint32_t mask = pose::Bit(first) | pose::Bit(second);
        if ((c.jointMask & mask) != mask) return;
        const auto a = c.joints[static_cast<size_t>(first)], b = c.joints[static_cast<size_t>(second)];
        if (!Finite(a.x) || !Finite(a.y) || !Finite(b.x) || !Finite(b.y)) return;
        Stroke(a, b, std::clamp(cfg.espLineThickness, 0.5f, 5.0f), color, view, cfg.espOutline); drawn = true;
    };
    for (const auto& link : links) line(link.first, link.second);
    if (!(c.jointMask & pose::Bit(J::LeftShoulder))) line(J::Chest,J::LeftUpperArm);
    if (!(c.jointMask & pose::Bit(J::RightShoulder))) line(J::Chest,J::RightUpperArm);
    if (!(c.jointMask & pose::Bit(J::Neck))) line(J::Head,J::Chest);
    if (!(c.jointMask & pose::Bit(J::Chest))) {
        line(J::Neck,J::Spine); line(J::Spine,J::LeftUpperArm); line(J::Spine,J::RightUpperArm);
    }
    return drawn;
}
void Geometry(const Character& c, Rect view, const Config& cfg, FrameStats& stats) {
    const float x = c.boxLeft, y = c.boxTop, w = c.boxRight - x, h = c.boxBottom - y;
    const uint32_t accent = RoleColor(c,cfg), box = appearance::WithAlpha(kInk, 225);
    if (cfg.espSkeleton && Skeleton(c,view,cfg)) ++stats.skeletons;
    if (cfg.espBoxes) {
        const float weight = std::clamp(cfg.espBoxThickness, 0.5f, 3.0f);
        if (!cfg.espCornerBox && x >= view.x + 2 && y >= view.y + 2 && c.boxRight <= view.x + view.w - 2 && c.boxBottom <= view.y + view.h - 2) {
            if (cfg.espOutline) renderer::DrawRectOutline(x,y,w,h,weight + 2,kShadow);
            renderer::DrawRectOutline(x,y,w,h,weight,box);
        } else if (!cfg.espCornerBox) {
            Stroke({x,y},{c.boxRight,y},weight,box,view,cfg.espOutline);
            Stroke({x,c.boxBottom},{c.boxRight,c.boxBottom},weight,box,view,cfg.espOutline);
            Stroke({x,y},{x,c.boxBottom},weight,box,view,cfg.espOutline);
            Stroke({c.boxRight,y},{c.boxRight,c.boxBottom},weight,box,view,cfg.espOutline);
        } else {
            const float corner = (std::min)(w * 0.24f,h * 0.12f);
            for (int right = 0; right < 2; ++right) for (int bottom = 0; bottom < 2; ++bottom) {
                const float bx = right ? c.boxRight : x, by = bottom ? c.boxBottom : y;
                Stroke({bx,by},{bx + (right ? -corner : corner),by},weight,box,view,cfg.espOutline);
                Stroke({bx,by},{bx,by + (bottom ? -corner : corner)},weight,box,view,cfg.espOutline);
            }
        }
        Stroke({x,y},{x + (std::min)(w * 0.18f,10.0f),y},weight,accent,view,false);
    }
    const auto bar = [&](float left, float fraction, uint32_t color) {
        Fill({left, y - 1, 4, h + 2}, view, kShadow);
        Fill({left + 1, y + h * (1 - fraction), 2, h * fraction}, view, color);
    };
    float barX = x - 6;
    if (cfg.espHealthBar && c.health >= 0 && c.maxHealth > 0) {
        const float fraction = std::clamp(static_cast<float>(c.health) / c.maxHealth, 0.0f, 1.0f);
        bar(barX, fraction, appearance::Hsv(4.0f + 142.0f * fraction, 0.64f, 0.91f, 235));
        barX -= 5;
    }
    if (cfg.espArmorBar && c.armor >= 0 && c.maxArmor > 0) {
        const float fraction = std::clamp(static_cast<float>(c.armor) / c.maxArmor, 0.0f, 1.0f);
        bar(barX, fraction, appearance::Rgb(106, 192, 246, 245));
    }
    if (cfg.espHeadDot) {
        esp::Point head{c.headX,c.headY};
        if (c.jointMask & pose::Bit(pose::Joint::Head)) head = c.joints[static_cast<size_t>(pose::Joint::Head)];
        if (Finite(head.x) && Finite(head.y) && head.x >= view.x + 3 && head.x <= view.x + view.w - 3 && head.y >= view.y + 3 && head.y <= view.y + view.h - 3) {
            if (cfg.espOutline) renderer::DrawCircleFilled(head.x,head.y,2.5f,kShadow,12);
            renderer::DrawCircleFilled(head.x,head.y,1.25f,box,12);
        }
    }
    if (cfg.espSnaplines) Stroke({view.x + view.w * 0.5f,view.y + view.h},{c.footX,c.footY},0.75f,
        appearance::WithAlpha(accent,105),view,cfg.espOutline);
}
void Fit(char* text, size_t capacity, float width, float scale) {
    size_t length = std::strlen(text);
    if (renderer::MeasureTextWidth(text,scale) <= width) return;
    while (length && renderer::MeasureTextWidth(text,scale) > width) text[--length] = 0;
    if (length >= 3 && capacity > length) { text[length - 3] = '.'; text[length - 2] = '.'; text[length - 1] = '.'; }
}
void FormatValuePill(int64_t amount, char* out, size_t capacity) {
    if (!out || capacity == 0) return;
    const bool neg = amount < 0;
    uint64_t absVal = neg ? static_cast<uint64_t>(-(amount + 1)) + 1ULL : static_cast<uint64_t>(amount);
    char digits[32]{}; size_t n = 0;
    if (absVal == 0) digits[n++] = '0';
    else while (absVal > 0 && n < sizeof(digits)) { digits[n++] = static_cast<char>('0' + (absVal % 10ULL)); absVal /= 10ULL; }
    char tmp[48]{}; size_t pos = 0;
    if (neg) tmp[pos++] = '-';
    tmp[pos++] = '$';
    for (size_t i = n; i > 0; --i) {
        tmp[pos++] = digits[i - 1];
        if (i > 1 && ((i - 1) % 3) == 0 && pos + 1 < sizeof(tmp)) tmp[pos++] = ',';
    }
    tmp[pos] = '\0';
    std::snprintf(out, capacity, "%s", tmp);
}
bool Place(Rect& r, float preferredY, Rect view, const std::array<Rect,esp::kMaxTargets * 3>& used, size_t count, bool declutter) {
    if (r.w > view.w - 4 || r.h > view.h - 4) return false;
    r.x = std::clamp(r.x,view.x + 2,view.x + view.w - r.w - 2);
    r.y = std::clamp(preferredY,view.y + 2,view.y + view.h - r.h - 2);
    if (!declutter) return true;
    for (size_t i = 0; i < count; ++i) if (Overlap(r,used[i])) return false;
    return true;
}
bool PlaceEquipmentIcon(Rect& r, const Character& c, Rect view,
                        const std::array<Rect,esp::kMaxTargets * 3>& used, size_t count) {
    const float center = (c.boxLeft + c.boxRight) * 0.5f;
    constexpr std::array<int,3> columns{0,-1,1};
    for (int row = 0; row < 4; ++row) for (int column : columns) {
        Rect candidate{center - r.w * 0.5f + static_cast<float>(column) * (r.w + 4),0,r.w,r.h};
        if (Place(candidate,c.boxBottom + 5 + static_cast<float>(row) * (r.h + 4),view,used,count,true)) {
            r = candidate; return true;
        }
    }
    Rect above{center - r.w * 0.5f,0,r.w,r.h};
    if (Place(above,c.boxTop - r.h - 5,view,used,count,true)) { r = above; return true; }
    // Keep enabled weapon art at its character anchor when every nearby slot is occupied.
    r.x = center - r.w * 0.5f;
    return Place(r,c.boxBottom + 5,view,used,count,false);
}
void Text(float x, float y, uint32_t color, const char* text, float scale, const Config& cfg) {
    if (cfg.espOutline) renderer::DrawTextShadowed(x,y,color,text,scale); else renderer::DrawText(x,y,color,text,scale);
}
FrameStats Draw(std::span<const Character> characters, Rect view, const Config& cfg) {
    FrameStats stats{};
    if (!Finite(view.x) || !Finite(view.y) || !Finite(view.w) || !Finite(view.h) || view.w < 8 || view.h < 8) return stats;
    std::array<size_t,esp::kMaxTargets> order{}; size_t count = 0;
    for (size_t i = 0; i < (std::min)(characters.size(),esp::kMaxTargets); ++i) if (Valid(characters[i],view,cfg)) order[count++] = i;
    std::sort(order.begin(),order.begin() + static_cast<ptrdiff_t>(count),[&](size_t a, size_t b) {
        const auto& first = characters[a]; const auto& second = characters[b];
        return first.distanceM != second.distanceM ? first.distanceM < second.distanceM :
            first.entityId != second.entityId ? first.entityId < second.entityId : a < b;
    });
    stats.characters = static_cast<uint32_t>(count);
    for (size_t i = count; i > 0; --i) Geometry(characters[order[i - 1]],view,cfg,stats);
    std::array<Rect,esp::kMaxTargets * 3> used{}; size_t usedCount = 0;
    for (size_t i = 0; i < count; ++i) {
        const auto& c = characters[order[i]]; const float h = c.boxBottom - c.boxTop;
        const float center = (c.boxLeft + c.boxRight) * 0.5f;
        const float scale = std::clamp(cfg.espTextScale,0.5f,1.5f) * (cfg.espDeclutter && h < 65 ? 0.88f : 1.0f);
        const float textHeight = renderer::GetTextHeight(scale);
        const uint32_t accent = RoleColor(c,cfg);
        const uint32_t background = appearance::Rgb(9,12,17,static_cast<int>(118 * std::clamp(cfg.espLabelOpacity,0.0f,1.0f)));
        float nextTopY = c.boxTop;
        char label[128]{};
        if (cfg.espRoleTag || cfg.espDistance || cfg.espHealthNumbers || c.isHidden) {
            const char* role = cfg.espRoleTag ? Role(c) : "";
            const char* hiddenTag = c.isHidden ? (*role ? " [HIDDEN]" : "HIDDEN") : "";
            if (cfg.espDistance) std::snprintf(label,sizeof(label),"%s%s%s%.0fm",role,hiddenTag,(*role || *hiddenTag) ? "  " : "",c.distanceM);
            else std::snprintf(label,sizeof(label),"%s%s",role,hiddenTag);
            if (cfg.espHealthNumbers && c.health >= 0 && c.maxHealth > 0) {
                const size_t usedLength = std::strlen(label);
                std::snprintf(label + usedLength,sizeof(label) - usedLength,"%s%d HP",usedLength ? "  " : "",(std::max)(0,c.health));
            }
            Fit(label,sizeof(label),view.w - 16,scale);
            if (*label) {
                const float width = renderer::MeasureTextWidth(label,scale);
                Rect r{center - width * 0.5f - 4,0,width + 8,textHeight + 5};
                if (Place(r,nextTopY - r.h - 5,view,used,usedCount,cfg.espDeclutter)) {
                    Fill(r,view,background); Fill({r.x,r.y + 2,1.5f,r.h - 4},view,accent);
                    Text(r.x + 4,r.y + 2,kInk,label,scale,cfg); used[usedCount++] = r; ++stats.labels;
                    nextTopY = r.y + 2;
                } else ++stats.collisionSuppressed;
            }
        }
        if (c.isPlayer && cfg.espInventoryValue && c.inventoryValue >= 0) {
            char valText[48]{};
            FormatValuePill(c.inventoryValue,valText,sizeof(valText));
            Fit(valText,sizeof(valText),view.w - 16,scale);
            if (*valText) {
                const float width = renderer::MeasureTextWidth(valText,scale);
                Rect r{center - width * 0.5f - 4,0,width + 8,textHeight + 5};
                bool placed = Place(r,nextTopY - r.h - 5,view,used,usedCount,cfg.espDeclutter);
                if (!placed) {
                    const float sideY = (std::max)(view.y + 2.0f, nextTopY - 2.0f);
                    const std::array<std::pair<float,float>,3> fallbacks{{
                        {c.boxRight + 6.0f, sideY},
                        {c.boxLeft - r.w - 6.0f, sideY},
                        {center - width * 0.5f - 4.0f, c.boxBottom + 28.0f}
                    }};
                    for (const auto& [fx, fy] : fallbacks) {
                        Rect cand{fx, 0, width + 8, textHeight + 5};
                        if (Place(cand, fy, view, used, usedCount, cfg.espDeclutter)) {
                            r = cand;
                            placed = true;
                            break;
                        }
                    }
                }
                if (placed) {
                    const uint32_t valueColor = appearance::Rgb(92,220,152,250);
                    Fill(r,view,background); Fill({r.x,r.y + 2,1.5f,r.h - 4},view,valueColor);
                    Text(r.x + 4,r.y + 2,valueColor,valText,scale,cfg); used[usedCount++] = r; ++stats.labels;
                    nextTopY = (std::min)(nextTopY, r.y + 2);
                } else ++stats.collisionSuppressed;
            }
        }
        if (!c.weapon.valid || !(cfg.espWeaponName || cfg.espWeaponIcon || cfg.espWeaponTier)) continue;
        const bool details = !cfg.espDeclutter || h >= 48;
        const float weaponScale = scale;
        const char* rawName = c.weapon.baseName[0] ? c.weapon.baseName.data() : c.weapon.name[0] ? c.weapon.name.data() : c.weapon.id.data();
        const size_t nameCapacity = c.weapon.baseName[0] ? c.weapon.baseName.size() : c.weapon.name[0] ? c.weapon.name.size() : c.weapon.id.size();
        const size_t nameLength = static_cast<size_t>(std::find(rawName,rawName + nameCapacity,'\0') - rawName);
        std::snprintf(label,sizeof(label),"%.*s",cfg.espWeaponName && details ? static_cast<int>((std::min)(nameLength,sizeof(label) - 1)) : 0,rawName);
        bool tier = cfg.espWeaponTier && details && c.weapon.tierKnown && c.weapon.tier >= 1 && c.weapon.tier <= 3;
        const char* tiers[] = {"","MK I","MK II","MK III"};
        const float tierWidth = tier ? renderer::MeasureTextWidth(tiers[c.weapon.tier],weaponScale) + 8 : 0;
        float iconW = 0,iconH = 0;
        if (cfg.espWeaponIcon) weapon_esp::IconSize(c.weapon,
            (std::min)(58 * cfg.espWeaponScale,view.w - 10),(std::min)(20 * cfg.espWeaponScale,view.h - 10),iconW,iconH);
        Fit(label,sizeof(label),(std::max)(0.0f,view.w - iconW - (iconW > 0 ? 6.0f : 0) - tierWidth - 20),weaponScale);
        float nameWidth = renderer::MeasureTextWidth(label,weaponScale);
        float gap = iconW > 0 && (nameWidth > 0 || tier) ? 6.0f : 0;
        const float contentWidth = iconW + gap + nameWidth + (tier && nameWidth > 0 ? 6 : 0) + tierWidth;
        if (contentWidth <= 0) continue;
        Rect r{center - contentWidth * 0.5f - 3,0,contentWidth + 6,
            (std::max)(iconH,nameWidth > 0 || tier ? renderer::GetTextHeight(weaponScale) : 0) + 5};
        if (!Place(r,c.boxBottom + 5,view,used,usedCount,cfg.espDeclutter)) {
            ++stats.collisionSuppressed;
            if (iconW <= 0) continue;
            label[0] = 0; nameWidth = gap = 0; tier = false;
            r = {center - iconW * 0.5f - 3,0,iconW + 6,iconH + 5};
            if (!PlaceEquipmentIcon(r,c,view,used,usedCount)) continue;
        }
        if (iconW > 0 && (std::fabs(r.x + r.w * 0.5f - center) > 4 || std::fabs(r.y - c.boxBottom - 5) > 4))
            Stroke({center,c.boxBottom},{r.x + r.w * 0.5f,r.y > c.boxBottom ? r.y : r.y + r.h},
                0.75f,appearance::WithAlpha(accent,110),view,false);
        Fill(r,view,background);
        float cursor = r.x + 3;
        if (iconW > 0) { weapon_esp::DrawIcon(c.weapon,cursor,r.y + (r.h - iconH) * 0.5f,iconW,iconH,kInk); cursor += iconW + gap; }
        if (*label) Text(cursor,r.y + (r.h - renderer::GetTextHeight(weaponScale)) * 0.5f,kInk,label,weaponScale,cfg);
        cursor += nameWidth;
        if (tier) {
            if (nameWidth > 0) cursor += 6;
            const float badgeH = renderer::GetTextHeight(weaponScale) + 2;
            const uint32_t tierColor = appearance::Hsv(c.weapon.tier == 1 ? 150.0f : c.weapon.tier == 2 ? 205.0f : 35.0f,0.45f,0.95f);
            Fill({cursor,r.y + (r.h - badgeH) * 0.5f,tierWidth,badgeH},view,appearance::WithAlpha(tierColor,24));
            Text(cursor + 4,r.y + (r.h - badgeH) * 0.5f + 1,tierColor,tiers[c.weapon.tier],weaponScale,cfg);
        }
        used[usedCount++] = r; ++stats.labels;
    }
    return stats;
}
// An orthographic three-quarter view. The phase is supplied by the menu so a
// paused or scrubbed frame uses precisely the same pose on every redraw.
Character Sample(float center, float top, float height, float cycle) {
    using J = pose::Joint;
    Character c{};
    c.entityId = 1;
    c.isPlayer = true;
    c.role = 3;
    c.health = 78;
    c.maxHealth = 100;
    c.armor = 45;
    c.maxArmor = 75;
    c.inventoryValue = 42500;
    c.distanceM = 24;
    const float angle = 6.2831853f * cycle;
    const float stride = std::cos(angle);
    const float rise = 0.014f * std::cos(2.0f * angle);
    const auto joint = [&](J id, float lateral, float down, float forward) {
        c.joints[static_cast<size_t>(id)] = {
            center + height * (0.72f * lateral + 0.69f * forward),
            top + height * (down - lateral * 0.044f + forward * 0.022f)
        };
        c.jointMask |= pose::Bit(id);
    };
    joint(J::Head, 0, 0.079f + rise, 0.045f);
    joint(J::Neck, 0, 0.161f + rise, 0.032f);
    joint(J::Chest, 0, 0.258f + rise, 0.019f);
    joint(J::Spine, 0, 0.398f + rise, 0.004f);
    joint(J::Pelvis, 0, 0.516f + rise, 0);
    for (bool left : {true, false}) {
        const float side = left ? -1.0f : 1.0f;
        const float legSwing = side * stride;
        const float lift = (std::max)(0.0f, side * std::sin(angle));
        const float hip = 0.516f + rise;
        const float heel = 0.948f - 0.095f * lift * lift;
        const float heelZ = 0.182f * legSwing;
        // Solve the knee in the sagittal plane, keeping both leg segments
        // equal as the swing foot clears the floor.
        const float dy = heel - hip;
        const float length = std::hypot(dy, heelZ);
        const float bend = std::sqrt((std::max)(0.0f, 0.247f * 0.247f - length * length * 0.25f));
        joint(left ? J::LeftUpperLeg : J::RightUpperLeg, side * 0.064f, hip, 0);
        joint(left ? J::LeftLowerLeg : J::RightLowerLeg, side * 0.077f,
            hip + dy * 0.5f - heelZ / length * bend, heelZ * 0.5f + dy / length * bend);
        joint(left ? J::LeftFoot : J::RightFoot, side * 0.086f, heel, heelZ);
        joint(left ? J::LeftShoulder : J::RightShoulder, side * 0.085f, 0.20f + rise, -0.015f * legSwing);
        joint(left ? J::LeftUpperArm : J::RightUpperArm, side * 0.120f, 0.234f + rise, -0.029f * legSwing);
        joint(left ? J::LeftForearm : J::RightForearm, side * 0.146f, 0.388f + rise, -0.105f * legSwing);
        joint(left ? J::LeftHand : J::RightHand, side * 0.154f,
            0.508f + rise + 0.032f * legSwing, 0.036f - 0.175f * legSwing);
    }
    const auto head = c.joints[static_cast<size_t>(J::Head)];
    c.headX = head.x;
    c.headY = head.y;
    c.boxLeft = center - 0.245f * height;
    c.boxRight = center + 0.245f * height;
    c.boxTop = top;
    c.boxBottom = c.footY = top + height;
    c.footX = center;
    c.weapon = weapon_esp::DescribeId("kl545_m2");
    return c;
}

void DrawMannequin(const Character& c, float h) {
    using J = pose::Joint;
    using P = esp::Point;
    const auto at = [&](J id) { return c.joints[static_cast<size_t>(id)]; };
    const auto segment = [h](P a, P b, float upper, float lower, uint32_t color) {
        const float length = std::hypot(b.x - a.x, b.y - a.y);
        if (length < 0.01f) return;
        const float nx = (b.y - a.y) / length * h, ny = (a.x - b.x) / length * h;
        renderer::DrawTriangleFilled(a.x + nx*upper, a.y + ny*upper, a.x - nx*upper, a.y - ny*upper,
            b.x + nx*lower, b.y + ny*lower, color);
        renderer::DrawTriangleFilled(b.x + nx*lower, b.y + ny*lower, a.x - nx*upper, a.y - ny*upper,
            b.x - nx*lower, b.y - ny*lower, color);
        renderer::DrawCircleFilled(a.x, a.y, h * upper, color, 18);
        renderer::DrawCircleFilled(b.x, b.y, h * lower, color, 18);
    };
    const auto farShade = appearance::Rgb(47, 58, 65), body = appearance::Rgb(72, 84, 89);
    const auto nearShade = appearance::Rgb(87, 100, 103);
    const auto leg = [&](J hip, J knee, J heel, uint32_t shade) {
        segment(at(hip), at(knee), 0.054f, 0.035f, shade);
        segment(at(knee), at(heel), 0.036f, 0.021f, shade);
        const P foot = at(heel);
        segment(foot, {foot.x + h * 0.046f, foot.y + h * 0.021f}, 0.024f, 0.017f, shade);
    };
    const auto arm = [&](J shoulder, J elbow, J hand, uint32_t shade) {
        segment(at(shoulder), at(elbow), 0.037f, 0.026f, shade);
        segment(at(elbow), at(hand), 0.027f, 0.020f, shade);
    };
    leg(J::RightUpperLeg, J::RightLowerLeg, J::RightFoot, farShade);
    arm(J::RightUpperArm, J::RightForearm, J::RightHand, farShade);
    leg(J::LeftUpperLeg, J::LeftLowerLeg, J::LeftFoot, body);
    segment(at(J::Pelvis), at(J::Spine), 0.078f, 0.065f, body);
    segment(at(J::Spine), at(J::Chest), 0.065f, 0.094f, body);
    segment(at(J::Chest), at(J::Neck), 0.085f, 0.032f, body);
    const P head = at(J::Head);
    segment({head.x, head.y - 0.021f*h}, {head.x + 0.012f*h, head.y + 0.030f*h}, 0.044f, 0.032f, nearShade);
    arm(J::LeftUpperArm, J::LeftForearm, J::LeftHand, nearShade);
}
} // namespace
FrameStats DrawFrame(std::span<const Character> characters, int viewportWidth, int viewportHeight, const Config& config) {
    return Draw(characters,{0,0,static_cast<float>(viewportWidth),static_cast<float>(viewportHeight)},config);
}
void DrawPreview(float x, float y, float width, float height, const Config& config, float walkCycle) {
    if (!Finite(x) || !Finite(y) || !Finite(width) || !Finite(height) || width < 16 || height < 16) return;
    const Rect view{x + 3,y + 3,width - 6,height - 6};
    const bool tall = height >= 140.0f;
    const float reserved = tall ? 82.0f : (height >= 110.0f ? 60.0f : 30.0f);
    const float bodyHeight = (std::min)(width * 1.6f, (std::max)(8.0f, height - reserved));
    const float top = y + (tall ? (std::max)(48.0f, (height - bodyHeight) * 0.56f) : (height - bodyHeight) * 0.46f);
    const Character sample = Sample(x + width * 0.5f, top, bodyHeight,
        Finite(walkCycle) ? std::fmod(walkCycle, 1.0f) : 0.0f);
    DrawMannequin(sample, bodyHeight);
    Draw(std::span<const Character>(&sample,1),view,config);
}
} // namespace rr::esp_visuals
