#pragma once
// Who gets the hero shards of the wins, chosen by the player on the hero screen: a button under the ones of the game,
// and a "+5" plate on the card of the hero that gets them now, chosen or not. Without a choice the old order goes on
// (choose_fragment_hero). Saved in offline_save/hero_shards.json, {"Version":1,"HeroId":4005}, 0 = no choice.
// Included after extra_heroes_runtime.h. Unity thread only. Report: docs/testing/HERO_FRAGMENTS_V151.md.

namespace hero_shards {

constexpr const char* kButtonName = "OfflineShards.Choose";
constexpr const char* kMarkName = "OfflineShards.Mark";
constexpr const char* kCards = "obj/Content/Bottom/HeroItemPanel/HeroGrid/heroItem";

struct Text { const char* choose; const char* chosen; };
constexpr Text kText[16] = {
    {"收集碎片", "正在收集碎片"}, {"收集碎片", "正在收集碎片"}, {"Collect shards", "Collecting shards"},
    {"조각 모으기", "조각 모으는 중"}, {"かけらを集める", "かけらを収集中"}, {"Fragmente sammeln", "Sammelt Fragmente"},
    {"Collecter les fragments", "Fragments en cours"}, {"Reunir fragmentos", "Reuniendo fragmentos"},
    {"Juntar fragmentos", "Juntando fragmentos"}, {"Собирать осколки", "Осколки собираются"},
    {"Raccogli frammenti", "Raccolta in corso"}, {"Kumpulkan pecahan", "Mengumpulkan pecahan"},
    {"สะสมชิ้นส่วน", "กำลังสะสมชิ้นส่วน"}, {"Gom mảnh", "Đang gom mảnh"}, {"اجمع الشظايا", "جارٍ جمع الشظايا"},
    {"Parça topla", "Parça toplanıyor"}};

inline Obj card_picture(backup_ui::Ui& ui, Obj root, int card) {
    return ui.find(root, (kCards + std::to_string(card) + "/imgIconTex").c_str());
}

// The plate on one card, made on the first use. `label` is the one of our button: those of a card may be off.
inline bool mark(backup_ui::Ui& ui, Obj root, int card, bool on, Obj label) {
    Obj picture = card_picture(ui, root, card);
    if (!picture) return fail("Shard mark: no card " + std::to_string(card));
    const std::string amount = "+" + std::to_string(kinja::kVictoryHeroFragments);
    Obj plate = ui.find(picture, kMarkName);
    if (!plate) {
        if (!on) return true;
        Obj piece = ui.find(picture, "imgRight");
        Obj sprite = piece ? ui.comp(ui.go(piece), ui.sprite) : nullptr;
        Obj atlas = sprite ? ui.call(find_method(ui.sprite, "get_atlas", {}), sprite, nullptr, "Shard mark atlas") : nullptr;
        Obj made = label && atlas ? ui.add_sprite(ui.go(picture), atlas, kMarkName, "hp_g", 64, 34, 60, 52, 0) : nullptr;
        if (!made || !ui.add_label(made, label, "Label", amount.c_str(), 60, 32, 24, 61, 0, 1))
            return fail("Shard mark not made: " + last_error);
        plate = ui.trans(made);
    }
    return ui.active(ui.go(plate), on);
}

inline Obj button_label(backup_ui::Ui& ui, Obj button) {
    Obj parent = ui.trans(button);
    int32_t count = 0;
    if (!extra_heroes::to_int(ui.call(find_method(ui.transform, "get_childCount", {}), parent, nullptr, "Shard button children"), count)) return nullptr;
    Obj found = nullptr;
    for (int32_t i = 0; i < count; ++i) {
        void* args[] = {&i};
        Obj child = ui.call(find_method(ui.transform, "GetChild", {"System.Int32"}), parent, args, "Shard button child");
        Obj label = child ? ui.comp(ui.go(child), ui.label) : nullptr;
        if (label && !found) found = label;
        else if (child) ui.active(ui.go(child), false);  // the red point
    }
    return found;
}

inline Obj button(backup_ui::Ui& ui, Obj screen, Obj root) {
    Obj bottom = ui.find(root, "obj/Content/Bottom");
    if (!bottom) return nullptr;
    if (Obj made = ui.find(bottom, kButtonName)) return ui.go(made);
    Obj model = ui.find(bottom, "btnGain");
    UnityVector3 at{};
    if (!model || !extra_heroes::read_vector(ui, model, "get_localPosition", at)) return nullptr;
    Obj made = ui.clone(ui.go(bottom), ui.go(model), kButtonName);
    if (!made || !ui.position(made, at.x, at.y - 92) || !ui.dimensions(ui.comp(made, ui.widget), 330, 66) || !ui.collider(made) ||
        !ui.bind(made, screen, "OnClickTrainHero")) {  // train_hook tells the two buttons apart by the name
        if (made) ui.active(made, false);
        return nullptr;
    }
    Obj label = button_label(ui, made);
    Obj label_t = label ? ui.call(find_method(ui.component, "get_transform", {}, true), label, nullptr, "Shard button label") : nullptr;
    if (!label_t || !ui.dimensions(label, 300, 44) || !ui.position(ui.go(label_t), 0, 4)) return nullptr;
    int32_t shrink = 0;
    void* args[] = {&shrink};
    ui.run(find_method(ui.label, "set_overflowMethod", {"UILabel.Overflow"}, true), label, args, "Shard button label shrink");
    return made;
}

// `shown` is the hero on screen; 0 hides the button (training pages).
inline bool refresh(Obj screen, int32_t shown) {
    backup_ui::Ui ui;
    ui.keep(screen);
    Obj root = ui.call(find_method(ui.component, "get_transform", {}, true), screen, nullptr, "Shard screen");
    Obj made = root ? button(ui, screen, root) : nullptr;
    if (!made) return fail("Shard button not made: " + last_error);
    std::vector<kinja::FragmentHeroCandidate> heroes;
    int index = -1;
    if (!fragment_heroes(heroes, index, ui.roots)) { ui.active(made, false); return false; }
    const int getting = index < 0 ? 0 : heroes[static_cast<size_t>(index)].hero_id;
    Obj caption = button_label(ui, made), caption_t = caption ? ui.call(find_method(ui.component, "get_transform", {}, true), caption, nullptr, "Shard caption") : nullptr;
    if (!caption_t) return fail("Shard button has no label");
    for (int card = 1; card <= static_cast<int>(kFragmentHeroOrder.size()); ++card)
        if (!mark(ui, root, card, kFragmentHeroOrder[static_cast<size_t>(card - 1)] == getting, ui.go(caption_t))) LOGE("%s", last_error.c_str());
    const auto it = std::find_if(heroes.begin(), heroes.end(), [shown](const auto& h) { return h.hero_id == shown; });
    if (it == heroes.end() || !kinja::can_use_fragments(*it)) return ui.active(made, false);
    const bool on = shown == getting;
    const Text& text = kText[current_game_language() >= 0 && current_game_language() < 16 ? current_game_language() : 2];
    return ui.sprite_name(made, on ? "bg_houpaihang2" : "bg_houpaihang3") &&
           ui.text(caption, on ? text.chosen : text.choose, 28) && ui.active(made, true);
}

inline int32_t hero_on_screen(Obj screen) {
    Field field = api.class_get_field_from_name(api.object_get_class(screen), "_curSelectHeroId");
    int32_t id = 0;
    if (field) api.field_get_value(screen, field, &id);
    return id;
}

inline bool is_ours(Obj go) {
    backup_ui::Ui ui;
    ui.keep(go);
    Obj name = go ? ui.call(find_method(find_class("UnityEngine", "Object"), "get_name", {}), go, nullptr, "Shard button name") : nullptr;
    const std::string want = kButtonName;
    if (!name || api.string_length(name) != static_cast<int32_t>(want.size())) return false;
    return std::equal(want.begin(), want.end(), api.string_chars(name), [](char a, uint16_t b) { return static_cast<uint16_t>(a) == b; });
}

inline void click(Obj screen) {
    const int32_t id = hero_on_screen(screen);
    if (!save_wanted_hero(id)) LOGE("Shard choice not saved: %s", last_error.c_str());
    else LOGI("Shards of the wins go to hero %d", id);
    challenges_rt::play_ui_sound("audio_button");
    if (!refresh(screen, id)) LOGE("Shard button: %s", last_error.c_str());
}

}  // namespace hero_shards
