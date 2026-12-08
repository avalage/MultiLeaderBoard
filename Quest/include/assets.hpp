#define DECLARE_FILE(name, prefix) extern "C" uint8_t _binary_##name##_start[]; extern "C" uint8_t _binary_##name##_end[]; struct prefix##name { static size_t getLength() { return _binary_##name##_end - _binary_##name##_start; } static uint8_t* getData() { return _binary_##name##_start; } };
DECLARE_FILE(bl_bundle,)
DECLARE_FILE(dark_gold_logo_png,)
DECLARE_FILE(leaderboard_header_dark_gold_png,)
DECLARE_FILE(selected_score_row_gold_png,)
