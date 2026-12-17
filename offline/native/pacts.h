#pragma once
// Punishment Pacts ("Pactos de Punição"): pure rules, no IL2CPP or Android dependency.
//
// Pact ids are fixed; the index is the bit of the active mask (valid mask 0..31).
// Bonus is the sum of the active pacts (no cap) and applies only to victories,
// over combat gold and combat EXP (not gems, not chapter rewards).
//
// Save (offline_save/pacts_state.json, UTF-8, no BOM): {"Version":1,"ActiveMask":N}
// Chapter window: pacts are valid in [max(1, frontier-1), frontier], where frontier
// is the highest chapter unlocked (MaxRegion - 1). Outside it the bridge blocks Play
// while the mask is not 0.
#include <cstdint>
#include <climits>
#include <string>

namespace kinja {

constexpr int kPactCount = 5;
constexpr uint32_t kPactMaskAll = 31;
constexpr int kPactStateVersion = 1;
constexpr int kFuryMaxStacks = 5;
constexpr int kFuryKillsPerStack = 10;

enum PactId : int { kPactHardcore = 0, kPactGlassCannon = 1, kPactArmored = 2, kPactBrutal = 3, kPactFury = 4 };

struct PactDef { const char* id; int32_t bonus_pct; int32_t extra_fragments; };

// Index 0..4. Any other index returns an empty definition (id "", no bonus).
inline const PactDef& pact_def(int index) {
    static const PactDef defs[kPactCount] = {
        {"hardcore", 30, 2},
        {"glass_cannon", 25, 0},
        {"armored", 35, 0},
        {"brutal", 30, 0},
        {"fury", 25, 0},
    };
    static const PactDef none = {"", 0, 0};
    return (index >= 0 && index < kPactCount) ? defs[index] : none;
}

inline bool pact_active(uint32_t mask, int index) {
    return index >= 0 && index < kPactCount && ((mask >> index) & 1u) != 0;
}

inline int32_t pact_count(uint32_t mask) {
    int32_t total = 0;
    for (int i = 0; i < kPactCount; ++i)
        if (pact_active(mask, i)) ++total;
    return total;
}

inline bool pact_mask_valid(int64_t mask) {
    return mask >= 0 && mask <= static_cast<int64_t>(kPactMaskAll);
}

// Sum of the active bonuses: all five pacts = 145.
inline int32_t pact_bonus_percent(uint32_t mask) {
    int32_t total = 0;
    for (int i = 0; i < kPactCount; ++i)
        if (pact_active(mask, i)) total += pact_def(i).bonus_pct;
    return total;
}

inline int32_t pact_extra_fragments(uint32_t mask) {
    int32_t total = 0;
    for (int i = 0; i < kPactCount; ++i)
        if (pact_active(mask, i)) total += pact_def(i).extra_fragments;
    return total;
}

// base + floor(base * pct / 100). Non-positive base is returned unchanged.
// Saturates at INT64_MAX. Computed as base = 100*q + r to avoid overflow.
inline int64_t apply_pact_bonus(int64_t base, uint32_t mask) {
    if (base <= 0) return base;
    const int64_t pct = pact_bonus_percent(mask);
    if (pct <= 0) return base;
    const int64_t q = base / 100, r = base % 100;
    if (q > INT64_MAX / pct) return INT64_MAX;
    const int64_t qp = q * pct;
    const int64_t rp = (r * pct) / 100;
    if (qp > INT64_MAX - rp) return INT64_MAX;
    const int64_t extra = qp + rp;
    if (extra > INT64_MAX - base) return INT64_MAX;
    return base + extra;
}

// Fury: every 10 kills without taking damage adds one stack (max 5, +50% damage).
// A hit with stacks > 0 breaks the combo and resets the counter.
struct FuryState {
    int32_t kills_since_hit = 0;
    int32_t stacks = 0;
};

inline void fury_on_kill(FuryState& state) {
    if (state.kills_since_hit < INT32_MAX) ++state.kills_since_hit;
    const int32_t stacks = state.kills_since_hit / kFuryKillsPerStack;
    state.stacks = stacks < kFuryMaxStacks ? stacks : kFuryMaxStacks;
}

// Returns true when the hit broke a combo (stacks were > 0 before the hit).
inline bool fury_on_hit(FuryState& state) {
    const bool broke = state.stacks > 0;
    state.kills_since_hit = 0;
    state.stacks = 0;
    return broke;
}

// round(value * num / 1e9), half up. value > 0, num > 0. Saturates at INT64_MAX.
// Every factor is a product of thousandths, so num carries three thousandths.
inline int64_t scale_round_e9(int64_t value, int64_t num) {
    constexpr int64_t kDen = 1000000000;
    const int64_t q = value / kDen, r = value % kDen;
    const int64_t rounded = (r * num + kDen / 2) / kDen;
    if (q > (INT64_MAX - rounded) / num) return INT64_MAX;
    return q * num + rounded;
}

// Outgoing damage from the player: Glass Cannon x1.75, Armored x0.70,
// Fury x(1 + 0.10 * stacks). Rounded half up, minimum 1 for damage > 0.
inline int64_t pact_outgoing_damage(int64_t damage, uint32_t mask, int32_t fury_stacks) {
    if (damage <= 0) return damage;
    int64_t num = 1000LL * 1000LL * 1000LL;
    if (pact_active(mask, kPactGlassCannon)) num = num / 1000 * 1750;
    if (pact_active(mask, kPactArmored)) num = num / 1000 * 700;
    if (pact_active(mask, kPactFury)) {
        const int32_t stacks = fury_stacks < 0 ? 0 : (fury_stacks > kFuryMaxStacks ? kFuryMaxStacks : fury_stacks);
        num = num / 1000 * (1000 + 100 * stacks);
    }
    const int64_t result = scale_round_e9(damage, num);
    return result < 1 ? 1 : result;
}

// Incoming damage to the player: Glass Cannon x2.0, Brutal x1.60 (applies to enemies
// and traps), Fury x1.25 when the hit breaks a combo. Rounded half up, minimum 1,
// saturates at INT32_MAX. The bridge does not apply it to force_kill.
inline int32_t pact_incoming_damage(int32_t damage, uint32_t mask, bool fury_combo_broken) {
    if (damage <= 0) return damage;
    int64_t num = 1000LL * 1000LL * 1000LL;
    if (pact_active(mask, kPactGlassCannon)) num = num / 1000 * 2000;
    if (pact_active(mask, kPactBrutal)) num = num / 1000 * 1600;
    if (pact_active(mask, kPactFury) && fury_combo_broken) num = num / 1000 * 1250;
    const int64_t result = scale_round_e9(damage, num);
    if (result < 1) return 1;
    return result > INT32_MAX ? INT32_MAX : static_cast<int32_t>(result);
}

// Chapter window. Frontier = highest unlocked chapter (MaxRegion - 1).
inline int32_t pact_window_low(int32_t frontier) {
    return frontier <= 2 ? 1 : frontier - 1;
}

inline bool pact_chapter_allowed(int32_t chapter, int32_t frontier) {
    return frontier >= 1 && chapter >= pact_window_low(frontier) && chapter <= frontier;
}

// ---- Save: {"Version":1,"ActiveMask":N} --------------------------------------------

inline std::string pacts_state_to_json(uint32_t mask) {
    return "{\"Version\":" + std::to_string(kPactStateVersion) +
           ",\"ActiveMask\":" + std::to_string(mask & kPactMaskAll) + "}";
}

// Strict reader: accepts whitespace and either key order; requires exactly the keys
// Version (must be 1) and ActiveMask (0..31), each once, as plain integers.
inline bool pacts_state_from_json(const std::string& json, uint32_t& mask) {
    size_t i = 0;
    auto ws = [&]() {
        while (i < json.size() && (json[i] == ' ' || json[i] == '\t' || json[i] == '\r' || json[i] == '\n')) ++i;
    };
    auto take = [&](char c) {
        ws();
        if (i < json.size() && json[i] == c) { ++i; return true; }
        return false;
    };
    auto key = [&](std::string& name) {
        ws();
        if (i >= json.size() || json[i] != '"') return false;
        const size_t end = json.find('"', i + 1);
        if (end == std::string::npos) return false;
        name = json.substr(i + 1, end - i - 1);
        i = end + 1;
        return take(':');
    };
    auto integer = [&](int64_t& value) {
        ws();
        const size_t start = i;
        if (i < json.size() && json[i] == '-') ++i;
        const size_t digits = i;
        while (i < json.size() && json[i] >= '0' && json[i] <= '9') ++i;
        const size_t count = i - digits;
        if (count == 0 || count > 10 || (json[digits] == '0' && count > 1)) return false;
        value = 0;
        for (size_t k = digits; k < i; ++k) value = value * 10 + (json[k] - '0');
        if (json[start] == '-') value = -value;
        return true;
    };

    if (!take('{')) return false;
    bool have_version = false, have_mask = false;
    int64_t version = 0, active = 0;
    for (int field = 0; field < 2; ++field) {
        if (field > 0 && !take(',')) return false;
        std::string name;
        int64_t value = 0;
        if (!key(name) || !integer(value)) return false;
        if (name == "Version" && !have_version) { have_version = true; version = value; }
        else if (name == "ActiveMask" && !have_mask) { have_mask = true; active = value; }
        else return false;
    }
    if (!take('}')) return false;
    ws();
    if (i != json.size()) return false;
    if (!have_version || !have_mask || version != kPactStateVersion || !pact_mask_valid(active)) return false;
    mask = static_cast<uint32_t>(active);
    return true;
}

// ---- UI state for assets/ui/pacts.html ----------------------------------------------

inline std::string pacts_ui_json(uint32_t mask, int32_t lang, int32_t frontier, int32_t selected_chapter) {
    const uint32_t m = mask & kPactMaskAll;
    std::string out =
        "{\"lang\":" + std::to_string(lang) +
        ",\"activeMask\":" + std::to_string(m) +
        ",\"bonusPct\":" + std::to_string(pact_bonus_percent(m)) +
        ",\"extraFragments\":" + std::to_string(pact_extra_fragments(m)) +
        ",\"windowLow\":" + std::to_string(pact_window_low(frontier)) +
        ",\"windowHigh\":" + std::to_string(frontier) +
        ",\"selectedChapter\":" + std::to_string(selected_chapter) +
        ",\"selectedAllowed\":" + (pact_chapter_allowed(selected_chapter, frontier) ? "true" : "false") +
        ",\"pacts\":[";
    for (int i = 0; i < kPactCount; ++i) {
        if (i > 0) out += ",";
        const PactDef& def = pact_def(i);
        out += std::string("{\"id\":\"") + def.id +
               "\",\"bonusPct\":" + std::to_string(def.bonus_pct) +
               ",\"extraFragments\":" + std::to_string(def.extra_fragments) +
               ",\"active\":" + (pact_active(m, i) ? "true" : "false") + "}";
    }
    return out + "]}";
}

// ---- Native texts, 16 languages (order of backup_text.h) ---------------------------
// Order: zh-CN, zh-TW, en, ko, ja, de, fr, es, pt, ru, it, id, th, vi, ar, tr.
// Invalid language index falls back to English.

constexpr int kPactLanguageCount = 16;
constexpr int kPactLanguageEnglish = 2;

inline int pact_language_index(int lang) {
    return (lang >= 0 && lang < kPactLanguageCount) ? lang : kPactLanguageEnglish;
}

inline const char* pact_home_label(int lang) {
    static const char* const labels[kPactLanguageCount] = {
        "惩罚契约", "懲罰契約", "Punishment Pacts", "처벌 계약", "罰の契約", "Strafpakte",
        "Pactes de punition", "Pactos de castigo", "Pactos de Punição", "Пакты наказания",
        "Patti punitivi", "Pakta Hukuman", "พันธสัญญาการลงโทษ", "Giao ước trừng phạt",
        "عقود العقاب", "Ceza Paktları",
    };
    return labels[pact_language_index(lang)];
}

// Singular, few, many. Used with the active count: 1 -> singular; ru 2..4 and ar 2 -> few;
// everything else -> many.
inline const char* pact_word(int lang, int32_t count) {
    static const char* const words[kPactLanguageCount][3] = {
        {"契约", "契约", "契约"}, {"契約", "契約", "契約"}, {"Pact", "Pacts", "Pacts"},
        {"계약", "계약", "계약"}, {"パクト", "パクト", "パクト"}, {"Pakt", "Pakte", "Pakte"},
        {"Pacte", "Pactes", "Pactes"}, {"Pacto", "Pactos", "Pactos"}, {"Pacto", "Pactos", "Pactos"},
        {"Пакт", "Пакта", "Пактов"}, {"Patto", "Patti", "Patti"}, {"Pakta", "Pakta", "Pakta"},
        {"พันธสัญญา", "พันธสัญญา", "พันธสัญญา"}, {"Giao ước", "Giao ước", "Giao ước"},
        {"عقد", "عقدان", "عقود"}, {"Pakt", "Pakt", "Pakt"},
    };
    const int li = pact_language_index(lang);
    int form = 2;
    if (count == 1) form = 0;
    else if ((li == 9 && count >= 2 && count <= 4) || (li == 14 && count == 2)) form = 1;
    return words[li][form];
}

// "2 Pactos +55%"; "" when no pact is active.
inline std::string pact_badge_text(int lang, uint32_t mask) {
    const uint32_t m = mask & kPactMaskAll;
    const int32_t count = pact_count(m);
    if (count == 0) return "";
    return std::to_string(count) + " " + pact_word(lang, count) + " +" +
           std::to_string(pact_bonus_percent(m)) + "%";
}

namespace detail {

struct PactBlockText { const char* two; const char* one; };

inline std::string replace_all(std::string text, const std::string& from, const std::string& to) {
    for (size_t pos = text.find(from); pos != std::string::npos; pos = text.find(from, pos + to.size()))
        text.replace(pos, from.size(), to);
    return text;
}

}  // namespace detail

// Two chapters: "... Vá para o Capítulo A ou B, ou desative os Pactos."
// One chapter (low == high): "... Vá para o Capítulo A, ou desative os Pactos."
inline std::string pact_block_message(int lang, int32_t low, int32_t high) {
    static const detail::PactBlockText texts[kPactLanguageCount] = {
        {"不能以启用中的契约开始此章节。请前往第{A}章或第{B}章，或停用契约。",
         "不能以启用中的契约开始此章节。请前往第{A}章，或停用契约。"},
        {"不能以啟用中的契約開始此章節。請前往第{A}章或第{B}章，或停用契約。",
         "不能以啟用中的契約開始此章節。請前往第{A}章，或停用契約。"},
        {"You can't start this chapter with Pacts active. Go to Chapter {A} or {B}, or turn the Pacts off.",
         "You can't start this chapter with Pacts active. Go to Chapter {A}, or turn the Pacts off."},
        {"계약이 활성화된 상태로는 이 챕터를 시작할 수 없습니다. 챕터 {A} 또는 {B}로 가거나 계약을 끄세요.",
         "계약이 활성화된 상태로는 이 챕터를 시작할 수 없습니다. 챕터 {A}로 가거나 계약을 끄세요."},
        {"契約が有効な状態では、この章を開始できません。第{A}章か第{B}章に進むか、契約をオフにしてください。",
         "契約が有効な状態では、この章を開始できません。第{A}章に進むか、契約をオフにしてください。"},
        {"Du kannst dieses Kapitel nicht mit aktiven Pakten starten. Wechsle zu Kapitel {A} oder {B} oder deaktiviere die Pakte.",
         "Du kannst dieses Kapitel nicht mit aktiven Pakten starten. Wechsle zu Kapitel {A} oder deaktiviere die Pakte."},
        {"Vous ne pouvez pas commencer ce chapitre avec des pactes actifs. Allez au chapitre {A} ou {B}, ou désactivez les pactes.",
         "Vous ne pouvez pas commencer ce chapitre avec des pactes actifs. Allez au chapitre {A}, ou désactivez les pactes."},
        {"No puedes iniciar este capítulo con Pactos activos. Ve al Capítulo {A} o {B}, o desactiva los Pactos.",
         "No puedes iniciar este capítulo con Pactos activos. Ve al Capítulo {A}, o desactiva los Pactos."},
        {"Você não pode iniciar este capítulo com Pactos ativos. Vá para o Capítulo {A} ou {B}, ou desative os Pactos.",
         "Você não pode iniciar este capítulo com Pactos ativos. Vá para o Capítulo {A}, ou desative os Pactos."},
        {"Нельзя начать эту главу с активными пактами. Перейдите к главе {A} или {B} либо отключите пакты.",
         "Нельзя начать эту главу с активными пактами. Перейдите к главе {A} либо отключите пакты."},
        {"Non puoi iniziare questo capitolo con i Patti attivi. Vai al Capitolo {A} o {B}, oppure disattiva i Patti.",
         "Non puoi iniziare questo capitolo con i Patti attivi. Vai al Capitolo {A}, oppure disattiva i Patti."},
        {"Kamu tidak bisa memulai bab ini dengan Pakta aktif. Pergi ke Bab {A} atau {B}, atau nonaktifkan Pakta.",
         "Kamu tidak bisa memulai bab ini dengan Pakta aktif. Pergi ke Bab {A}, atau nonaktifkan Pakta."},
        {"ไม่สามารถเริ่มบทนี้ขณะเปิดพันธสัญญาอยู่ ไปที่บทที่ {A} หรือ {B} หรือปิดพันธสัญญา",
         "ไม่สามารถเริ่มบทนี้ขณะเปิดพันธสัญญาอยู่ ไปที่บทที่ {A} หรือปิดพันธสัญญา"},
        {"Bạn không thể bắt đầu chương này khi đang bật Giao ước. Hãy chuyển đến Chương {A} hoặc {B}, hoặc tắt Giao ước.",
         "Bạn không thể bắt đầu chương này khi đang bật Giao ước. Hãy chuyển đến Chương {A}, hoặc tắt Giao ước."},
        {"لا يمكنك بدء هذا الفصل والعقود مفعّلة. انتقل إلى الفصل {A} أو {B}، أو أوقف العقود.",
         "لا يمكنك بدء هذا الفصل والعقود مفعّلة. انتقل إلى الفصل {A}، أو أوقف العقود."},
        {"Bu bölümü Ceza Paktları aktifken başlatamazsın. Bölüm {A} veya {B}'ye geç ya da Paktları kapat.",
         "Bu bölümü Ceza Paktları aktifken başlatamazsın. Bölüm {A}'ye geç ya da Paktları kapat."},
    };
    const detail::PactBlockText& text = texts[pact_language_index(lang)];
    if (low == high)
        return detail::replace_all(text.one, "{A}", std::to_string(low));
    std::string message = detail::replace_all(text.two, "{A}", std::to_string(low));
    return detail::replace_all(message, "{B}", std::to_string(high));
}

// Pact names, same text as the modal (assets/ui/pacts.html I18N names), backup_text.h order.
inline const char* pact_name(int lang, int id) {
    static const char* const names[kPactLanguageCount][kPactCount] = {
        {"硬核","玻璃大炮","装甲敌人","残暴打击","狂怒"},
        {"硬核","玻璃大砲","裝甲敵人","殘暴打擊","狂怒"},
        {"Hardcore","Glass Cannon","Armored Foes","Brutal Blow","Fury"},
        {"하드코어","유리 대포","장갑 적","잔혹한 일격","분노"},
        {"ハードコア","ガラス大砲","装甲の敵","残虐な一撃","狂気"},
        {"Hardcore","Glaskanone","Gepanzerte Gegner","Brutaler Schlag","Wut"},
        {"Hardcore","Canon de verre","Ennemis blindés","Coup brutal","Furie"},
        {"Hardcore","Cañón de cristal","Enemigos blindados","Golpe brutal","Furia"},
        {"Hardcore","Canhão de Vidro","Inimigos Blindados","Golpe Brutal","Fúria"},
        {"Хардкор","Стеклянная пушка","Бронированные враги","Жестокий удар","Ярость"},
        {"Hardcore","Cannone di vetro","Nemici corazzati","Colpo brutale","Furia"},
        {"Hardcore","Meriam Kaca","Musuh Berlapis Baja","Pukulan Brutal","Amarah"},
        {"ฮาร์ดคอร์","ปืนใหญ่แก้ว","ศัตรูหุ้มเกราะ","การโจมตีโหด","ความพิโรธ"},
        {"Hardcore","Đại bác thủy tinh","Địch giáp trụ","Đòn tàn bạo","Cuồng nộ"},
        {"هاردكور","مدفع زجاجي","أعداء مدرّعون","ضربة وحشية","الغضب"},
        {"Hardcore","Cam Top","Zırhlı Düşmanlar","Acımasız Darbe","Öfke"},
    };
    if (id < 0 || id >= kPactCount) return "";
    return names[pact_language_index(lang)][id];
}

// In-run HUD under the coin counter (NGUI color codes): a gold header "2 Pacts +55%" and one
// red line per active Pact in PactId order; Fury shows its live bonus once it has stacks.
// Empty when no Pact is active.
inline std::string pact_hud_text(int lang, uint32_t mask, int32_t fury_stacks) {
    const uint32_t m = mask & kPactMaskAll;
    if (m == 0) return "";
    std::string text = "[ffd84d]" + pact_badge_text(lang, m) + "[-]\n[ff7a7a]";
    bool first = true;
    for (int id = 0; id < kPactCount; ++id) {
        if (!pact_active(m, id)) continue;
        if (!first) text += "\n";
        first = false;
        text += pact_name(lang, id);
        if (id == kPactFury && fury_stacks > 0) {
            const int32_t stacks = fury_stacks > kFuryMaxStacks ? kFuryMaxStacks : fury_stacks;
            text += " +" + std::to_string(stacks * 10) + "%";
        }
    }
    return text + "[-]";
}

// Shown in the empty revive panel when the Hardcore Pact hides every revive button.
inline const char* pact_hardcore_revive_note(int lang) {
    static const char* const notes[kPactLanguageCount] = {
        "硬核契约：本局不可复活", "硬核契約：本局不可復活", "Hardcore Pact: no revival in this run",
        "하드코어 계약: 이번 판은 부활 불가", "ハードコア契約：このランでは復活できません",
        "Hardcore-Pakt: keine Wiederbelebung in diesem Lauf",
        "Pacte Hardcore : aucune résurrection pendant cette partie",
        "Pacto Hardcore: sin revivir en esta partida", "Pacto Hardcore: sem renascimento nesta partida",
        "Пакт «Хардкор»: в этом забеге без воскрешения",
        "Patto Hardcore: nessuna resurrezione in questa partita",
        "Pakta Hardcore: tanpa kebangkitan di run ini", "พันธสัญญาฮาร์ดคอร์: ไม่มีการชุบชีวิตในรอบนี้",
        "Giao ước Hardcore: không hồi sinh trong lượt này", "عقد هاردكور: لا إحياء في هذه الجولة",
        "Hardcore Paktı: bu turda dirilme yok",
    };
    return notes[pact_language_index(lang)];
}

inline const char* pact_inactive_badge(int lang) {
    static const char* const badges[kPactLanguageCount] = {
        "此章节契约未生效", "此章節契約未生效", "Pacts inactive in this chapter", "이 챕터에서 계약 비활성",
        "この章では契約は無効", "Pakte in diesem Kapitel inaktiv", "Pactes inactifs dans ce chapitre",
        "Pactos inactivos en este capítulo", "Pactos inativos neste capítulo", "Пакты не действуют в этой главе",
        "Patti inattivi in questo capitolo", "Pakta tidak aktif di bab ini", "พันธสัญญาไม่ทำงานในบทนี้",
        "Giao ước không hoạt động ở chương này", "العقود غير فعّالة في هذا الفصل", "Bu bölümde Paktlar pasif",
    };
    return badges[pact_language_index(lang)];
}

}  // namespace kinja
