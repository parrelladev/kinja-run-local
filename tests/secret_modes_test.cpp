#include <cassert>
#include <cstdio>
#include <string>
#include "../offline/native/secret_modes.h"

int main() {
    // 1. Daily rollover & Big Secret unlock scaling
    kinja::SecretState s;
    assert(kinja::ensure_secret_day(s, 20261219, 16));
    assert(s.day == 20261219);
    assert(s.big_secret_id == 203);  // ChapterRegionId 6 (201), 11 (202), 16 (203)
    assert(s.big_daily_buff >= 651006);
    assert(s.big_daily_monster_buff >= 651001);
    assert(!kinja::ensure_secret_day(s, 20261219, 16));

    // 2. 3-star condition evaluation across all 7 ConditionTypes
    assert(!kinja::evaluate_secret_condition(1, 0, false, 0, 0, 0, 0, 0, 0));
    assert(kinja::evaluate_secret_condition(1, 0, true, 0, 0, 0, 0, 0, 0));
    assert(kinja::evaluate_secret_condition(2, 10, true, 0, 0, 0, 0, 0, 599));
    assert(!kinja::evaluate_secret_condition(2, 10, true, 0, 0, 0, 0, 0, 601));
    assert(kinja::evaluate_secret_condition(3, 24, true, 24, 0, 0, 0, 0, 0));
    assert(!kinja::evaluate_secret_condition(3, 24, true, 25, 0, 0, 0, 0, 0));
    assert(kinja::evaluate_secret_condition(4, 60, true, 0, 60, 0, 0, 0, 0));
    assert(!kinja::evaluate_secret_condition(4, 60, true, 0, 61, 0, 0, 0, 0));
    assert(kinja::evaluate_secret_condition(5, 12, true, 0, 0, 12, 0, 0, 0));
    assert(kinja::evaluate_secret_condition(6, 10, true, 0, 0, 0, 10, 0, 0));
    assert(kinja::evaluate_secret_condition(7, 2, true, 0, 0, 0, 0, 2, 0));
    assert(!kinja::evaluate_secret_condition(7, 2, true, 0, 0, 0, 0, 3, 0));

    // 3. Chest claim eligibility
    assert(!kinja::can_claim_secret_chest(s, 101, 0));
    s.small[0].stars_mask = 0x5;  // stars 0 and 2 earned
    assert(kinja::can_claim_secret_chest(s, 101, 0));
    assert(!kinja::can_claim_secret_chest(s, 101, 1));
    assert(kinja::can_claim_secret_chest(s, 101, 2));
    s.small[0].claimed_mask = 0x1;
    assert(!kinja::can_claim_secret_chest(s, 101, 0));
    assert(kinja::can_claim_secret_chest(s, 101, 2));

    // 4. Persistence round-trip & strict rejection
    s.big_max_stage = 7;
    const std::string saved = kinja::serialize_secret_state(s);
    kinja::SecretState loaded;
    assert(kinja::parse_secret_state(saved, loaded));
    assert(loaded.day == s.day && loaded.big_secret_id == 203 && loaded.big_max_stage == 7);
    assert(loaded.small[0].stars_mask == 0x5 && loaded.small[0].claimed_mask == 0x1);
    assert(!kinja::parse_secret_state("{}", loaded));
    assert(!kinja::parse_secret_state(saved + "!", loaded));

    // 5. Bootstrap JSON schemas
    const std::string sec_json = kinja::serialize_secret_data_json(loaded);
    assert(sec_json.find("\"SecretId\":101") != std::string::npos);
    assert(sec_json.find("\"SecretId\":130") != std::string::npos);
    assert(sec_json.find("\"ChestNumber\":0") != std::string::npos);
    const std::string big_json = kinja::serialize_big_secret_data_json(loaded);
    assert(big_json.find("\"CurrentBigSecretId\":203") != std::string::npos);
    assert(big_json.find("\"BigSecretId\":220") != std::string::npos);

    std::printf("PASS secret_modes_test\n");
    return 0;
}
