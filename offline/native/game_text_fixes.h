#pragma once
// Wrong translations of 1.9.1, corrected in the memory of the running game: LanguageManager keeps one row of 16 texts
// per key and every original label reads it. Nothing is written to disk.

namespace text_fixes {

struct TextFix { const char* key; const char* words[16]; };  // nullptr: the text of the game is right

// Order: zh-CN, zh-TW, en, ko, ja, de, fr, es, pt, ru, it, id, th, vi, ar, tr.
inline constexpr TextFix kTextFixes[] = {
    // "Close" (关闭) became "near" in five languages; "stopped", "closed" or "switch off" in others.
    {"c_kingpassclose", {nullptr, nullptr, nullptr, nullptr, nullptr, "Schließen", "Fermer", "Cerrar", "Fechar", "Закрыть",
                         "Chiudi", "Tutup", "ปิด", "Đóng", "إغلاق", "Kapat"}},
    // Time left until the idle gains stop piling up. "Hang up time" was taken for hanging up a phone or switching off.
    {"c_hangup_time", {"距离存满", "距離存滿", "Full in", "가득 차기까지", "満タンまで", "Voll in", "Plein dans", "Lleno en", "Enche em",
                       "Заполнится через", "Pieno tra", "Penuh dalam", "เต็มในอีก", "Đầy sau", "يمتلئ خلال", "Dolmasına kalan"}},
    {"c_full_reward", {"已满！", "已滿！", "Full!", "가득 찼어요!", "満タン！", "Voll!", "Plein !", "¡Lleno!", "Cheio!", "Заполнено!", "Pieno!", "Penuh!",
                       "เต็มแล้ว!", "Đã đầy!", "ممتلئ!", "Doldu!"}},
    // Defeat screen: the original sent the player to the Shop, locked until the first win.
    {"c_fight_fail_guide", {"升级装备和天赋会让你更强", "升級裝備和天賦會讓你更強", "Better gear and talents make you stronger", "장비와 재능을 강화하면 더 강해집니다",
                            "装備と才能を強化するともっと強くなれます", "Bessere Ausrüstung und Talente machen dich stärker",
                            "Un meilleur équipement et des talents te rendent plus fort", "Mejor equipo y talentos te hacen más fuerte",
                            "Equipamentos e talentos melhores deixam você mais forte", "Снаряжение и таланты сделают тебя сильнее",
                            "Equipaggiamento e talenti migliori ti rendono più forte", "Perlengkapan dan bakat yang lebih baik membuatmu lebih kuat",
                            "อุปกรณ์และพรสวรรค์ที่ดีขึ้นทำให้คุณแข็งแกร่งขึ้น", "Trang bị và thiên phú tốt hơn giúp bạn mạnh hơn",
                            "العتاد والمواهب الأفضل تجعلك أقوى", "Daha iyi ekipman ve yetenekler seni güçlendirir"}},
    // Train (a hero): Spanish had the railway one.
    {"c_train", {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "Entrenar", "Treinar", nullptr, nullptr, nullptr,
                 nullptr, nullptr, nullptr, nullptr}},
};

inline void apply() {
    const std::string saved = last_error;
    Roots roots;
    Klass manager = find_class("", "LanguageManager"), array = find_class("System", "Array");
    Method get = manager ? find_method(manager, "GetLanguageCfg", {"System.String"}) : nullptr;
    Method length = array ? find_method(array, "get_Length", {}) : nullptr;
    Method set = array ? find_method(array, "SetValue", {"System.Object", "System.Int32"}) : nullptr;
    Obj self = manager ? singleton(manager, roots) : nullptr;
    int changed = 0, wanted = 0;
    for (const TextFix& fix : kTextFixes) {
        Obj row = nullptr, all = nullptr, count = nullptr, key = roots.retain(api.string_new(fix.key));
        void* args[] = {key};
        if (self && get && length && set && key && invoke(get, self, args, "LanguageManager.GetLanguageCfg fix", &row) && row) {
            roots.retain(row);
            if (Field words = api.class_get_field_from_name(api.object_get_class(row), "languages")) api.field_get_value(row, words, &all);
            roots.retain(all);
        }
        int32_t columns = 0;
        if (all && invoke(length, all, nullptr, "Language row length", &count) && count) columns = *static_cast<int32_t*>(api.object_unbox(count));
        for (int32_t n = 0; n < 16; ++n) {
            if (!fix.words[n]) continue;
            ++wanted;
            int32_t column = 4 + n;
            Obj text = column < columns ? roots.retain(api.string_new(fix.words[n])) : nullptr;
            void* put[] = {text, &column};
            if (text && invoke(set, all, put, "Language text fix")) ++changed;
        }
    }
    if (changed == wanted) LOGI("Game texts corrected: %d", changed);
    else LOGE("Game texts corrected: %d of %d (%s)", changed, wanted, last_error.c_str());
    last_error = saved;
}

}  // namespace text_fixes
