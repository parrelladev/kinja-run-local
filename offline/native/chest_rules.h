#pragma once
// Rules panel (original UIProbabilityPanel) of the offline Shop chests. Pure data,
// testable on host.
//
// The panel lists TreasureBoxCfg.probability_desc rows ("icon$quality$language$rate")
// and two static prefab texts: Content/rule/imgRuleBg/txtRuleDesc (1.9.1: limited
// Divine equipment per period) and Content/rule/imgDetailsBg/txtDetailsDesc (1.9.1:
// minimum-guarantee counter reset). Neither exists offline: the Divine chance is a
// fixed 2% over every Divine piece and the bridge keeps no guarantee counter
// (CHESTS_V148). The bridge rewrites both texts for the diamond (108/115) and weapon
// (102/116) chests in the game language; the bronze chest (101) is left as is.
//
// Displayed rates (two decimals, largest remainder so the panel adds up):
// - Diamond 108/115: 2% Divine; then 3% Sanguis (quality 2/3/4 = 72/23/5) and 2.45%
//   items (chest_item_table) of the remaining draws; the rest from the original pool
//   1021 weights plus the five pieces of extra_piece_table() (quality 2/3/4 = 5749/1743/384, total 7876). Sanguis pieces are
//   counted in their quality row; the 2.33% of items is stated in the rule text.
// - Weapon 102/116: 2% Divine; 98% base weapons with weights 491/149/34.
// Translations other than Portuguese were written for this project and need a
// native-speaker review. Unknown language indices fall back to English.
#include <array>

namespace kinja {

constexpr int kChestRulesLanguageCount = 16;
constexpr int kChestRulesEnglish = 2;

// Original pool 1021 (diamond chests) non-Divine weights by quality (CHESTS_V148) plus extra_piece_table().
constexpr int kDiamondGoodWeight = 4058 + 1691;
constexpr int kDiamondRareWeight = 1231 + 512;
constexpr int kDiamondEpicWeight = 272 + 112;

// Rows in the original order of probability_desc: Divine, Epic, Rare, Good.
inline const std::array<const char*, 4>& diamond_chest_rates() {
    static const std::array<const char*, 4> rows = {
        "unknown_equip$4$c_gold_equip$2%",
        "unknown_equip$4$c_epic_equip$4.67%",
        "unknown_equip$3$c_rare_equip$21.20%",
        "unknown_equip$2$c_good_equip$69.80%",
    };
    return rows;
}
constexpr double kDiamondItemRate = 2.33;   // stated in the rule text, not a row

inline const std::array<const char*, 4>& weapon_chest_rates() {
    static const std::array<const char*, 4> rows = {
        "unknown_equip$4$c_gold_equip$2%",
        "unknown_equip$4$c_epic_equip$4.94%",
        "unknown_equip$3$c_rare_equip$21.67%",
        "unknown_equip$2$c_good_equip$71.39%",
    };
    return rows;
}

inline const char* pick_language(const char* const (&texts)[kChestRulesLanguageCount], int language) {
    return texts[(language >= 0 && language < kChestRulesLanguageCount) ? language : kChestRulesEnglish];
}

// Replaces "Baús Divinos concedem equipamento Divino limitado regularmente..."
inline const char* diamond_chest_rule_text(int language) {
    static const char* const kTexts[kChestRulesLanguageCount] = {
        "神装：每次抽取2%，无期限轮换。2.33%的抽取获得道具（钥匙或英雄手册）。凝血装备计入上方品质概率。",
        "神裝：每次抽取2%，無期限輪換。2.33%的抽取獲得道具（鑰匙或英雄手冊）。凝血裝備計入上方品質機率。",
        "Divine: 2% per draw, no rotating period. 2.33% of draws give an item (keys or Hero Manual). Sanguis pieces are included in the qualities above.",
        "신화: 뽑기마다 2%, 기간 교체 없음. 뽑기의 2.33%는 아이템(열쇠 또는 히어로 책)입니다. 핏빛 장비는 위 등급 확률에 포함됩니다.",
        "神装：1回ごとに2%、期間ごとの入れ替えなし。2.33%の確率でアイテム（カギまたは英雄マニュアル）。ブラッド装備は上の品質確率に含まれます。",
        "Göttlich: 2 % pro Ziehung, ohne wechselnde Zeiträume. 2,33 % der Ziehungen geben einen Gegenstand (Schlüssel oder Heldenhandbuch). Blut-Teile zählen zu den Qualitäten oben.",
        "Divin : 2 % par tirage, sans rotation périodique. 2,33 % des tirages donnent un objet (clés ou Manuel du héros). Les pièces Sanguis sont comprises dans les qualités ci-dessus.",
        "Divino: 2 % por tirada, sin rotación por periodo. El 2,33 % de las tiradas da un objeto (llaves o Manual del héroe). Las piezas de Sanguis están en las calidades de arriba.",
        "Divino: 2% por sorteio, sem rodízio por período. 2,33% dos sorteios dão um item (chaves ou Manual do Herói). Peças Sanguinárias entram nas qualidades acima.",
        "Божественное: 2% за попытку, без смены по периодам. 2,33% попыток дают предмет (ключи или Руководство для героя). Кровавые предметы входят в качества выше.",
        "Divino: 2% per estrazione, senza rotazione periodica. Il 2,33% delle estrazioni dà un oggetto (chiavi o Manuale dell'Eroe). I pezzi Sanguis rientrano nelle qualità sopra.",
        "Divine: 2% per tarikan, tanpa rotasi periode. 2,33% tarikan memberi item (kunci atau Manual Hero). Bagian Sanguis termasuk dalam kualitas di atas.",
        "เทวะ: 2% ต่อการสุ่ม ไม่มีการหมุนเวียนตามช่วงเวลา 2.33% ของการสุ่มได้ไอเทม (กุญแจหรือคู่มือฮีโร่) ชิ้นส่วนโลหิตรวมอยู่ในระดับด้านบน",
        "Thần Thánh: 2% mỗi lượt, không luân phiên theo kỳ. 2,33% lượt nhận vật phẩm (chìa khóa hoặc Hướng Dẫn Anh Hùng). Trang bị Nhuốm Máu tính trong các phẩm chất trên.",
        "مقدس: 2% لكل سحب، بلا تبديل دوري. 2.33% من السحوبات تمنح عنصرًا (مفاتيح أو دليل البطل). قطع الدماء مشمولة في الجودات أعلاه.",
        "İlahi: Çekiliş başına %2, dönemsel değişim yok. Çekilişlerin %2,33'i eşya verir (anahtarlar veya Kahraman El Kitabı). Pıhtı parçaları yukarıdaki kalitelere dahildir.",
    };
    return pick_language(kTexts, language);
}

inline const char* weapon_chest_rule_text(int language) {
    static const char* const kTexts[kChestRulesLanguageCount] = {
        "神装武器：每次抽取2%，在5把神装武器中产出，无期限轮换。其余98%为普通武器，按上方品质概率。",
        "神裝武器：每次抽取2%，在5把神裝武器中產出，無期限輪換。其餘98%為普通武器，按上方品質機率。",
        "Divine weapon: 2% per draw, among the 5 Divine weapons, no rotating period. The other 98% are regular weapons in the qualities above.",
        "신화 무기: 뽑기마다 2%, 신화 무기 5종 중 하나, 기간 교체 없음. 나머지 98%는 위 등급의 일반 무기입니다.",
        "神装武器：1回ごとに2%、5種の神装武器から、期間ごとの入れ替えなし。残り98%は上の品質の通常武器です。",
        "Göttliche Waffe: 2 % pro Ziehung, eine der 5 göttlichen Waffen, ohne wechselnde Zeiträume. Die übrigen 98 % sind normale Waffen der Qualitäten oben.",
        "Arme divine : 2 % par tirage, parmi les 5 armes divines, sans rotation périodique. Les 98 % restants sont des armes normales des qualités ci-dessus.",
        "Arma divina: 2 % por tirada, entre las 5 armas divinas, sin rotación por periodo. El 98 % restante son armas normales de las calidades de arriba.",
        "Arma Divina: 2% por sorteio, entre as 5 armas Divinas, sem rodízio por período. Os outros 98% são armas comuns nas qualidades acima.",
        "Божественное оружие: 2% за попытку, одно из 5 божественных, без смены по периодам. Остальные 98% — обычное оружие качеств выше.",
        "Arma divina: 2% per estrazione, tra le 5 armi divine, senza rotazione periodica. Il restante 98% sono armi normali delle qualità sopra.",
        "Senjata Divine: 2% per tarikan, dari 5 senjata Divine, tanpa rotasi periode. 98% lainnya senjata biasa dengan kualitas di atas.",
        "อาวุธเทวะ: 2% ต่อการสุ่ม จากอาวุธเทวะ 5 ชิ้น ไม่มีการหมุนเวียนตามช่วงเวลา อีก 98% เป็นอาวุธทั่วไปตามระดับด้านบน",
        "Vũ khí Thần Thánh: 2% mỗi lượt, trong 5 vũ khí Thần Thánh, không luân phiên theo kỳ. 98% còn lại là vũ khí thường theo phẩm chất trên.",
        "سلاح مقدس: 2% لكل سحب، من بين 5 أسلحة مقدسة، بلا تبديل دوري. الـ98% الباقية أسلحة عادية بالجودات أعلاه.",
        "İlahi silah: Çekiliş başına %2, 5 İlahi silahtan biri, dönemsel değişim yok. Kalan %98 yukarıdaki kalitelerde normal silahlardır.",
    };
    return pick_language(kTexts, language);
}

// Replaces "Quando um equipamento Épico ou Divino é obtido, o tempo mínimo garantido..."
inline const char* chest_guarantee_text(int language) {
    static const char* const kTexts[kChestRulesLanguageCount] = {
        "无保底：每次抽取相互独立，上方概率不会改变。",
        "無保底：每次抽取相互獨立，上方機率不會改變。",
        "There is no minimum guarantee: every draw is independent and the odds above never change.",
        "최소 보장 없음: 모든 뽑기는 독립적이며 위 확률은 변하지 않습니다.",
        "最低保証なし：各回は独立しており、上の確率は変わりません。",
        "Keine Mindestgarantie: Jede Ziehung ist unabhängig, die Chancen oben ändern sich nie.",
        "Aucune garantie minimale : chaque tirage est indépendant et les chances ci-dessus ne changent pas.",
        "No hay garantía mínima: cada tirada es independiente y las probabilidades de arriba no cambian.",
        "Não há garantia mínima: cada sorteio é independente e as chances acima não mudam.",
        "Минимальной гарантии нет: каждая попытка независима, шансы выше не меняются.",
        "Nessuna garanzia minima: ogni estrazione è indipendente e le probabilità sopra non cambiano.",
        "Tidak ada jaminan minimum: setiap tarikan berdiri sendiri dan peluang di atas tidak berubah.",
        "ไม่มีการการันตีขั้นต่ำ: การสุ่มแต่ละครั้งเป็นอิสระ และโอกาสด้านบนไม่เปลี่ยนแปลง",
        "Không có bảo đảm tối thiểu: mỗi lượt là độc lập và tỉ lệ trên không thay đổi.",
        "لا يوجد ضمان أدنى: كل سحب مستقل والاحتمالات أعلاه لا تتغير.",
        "Asgari garanti yok: Her çekiliş bağımsızdır ve yukarıdaki olasılıklar değişmez.",
    };
    return pick_language(kTexts, language);
}

}  // namespace kinja
