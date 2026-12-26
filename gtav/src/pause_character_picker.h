#pragma once
#include "pause_character_names.h"
#include "pause_menu_models.h"
#include <cstddef>

namespace gtav::pause {

// One inline row in Cheats. Menu input selects; the gameplay adapter performs
// the validated NPC swap on its own thread only after the pause is closed.
class CharacterPicker {
 public:
  using Localize = std::string_view (*)(std::string_view asset_id, uint32_t game_language);
  using QueueSelection = bool (*)(std::string_view asset_id);

  constexpr const NpcModel& Selected() const { return kNpcModels[index_]; }
  constexpr void MoveLeft() { index_ = index_ == 0 ? kNpcModels.size() - 1 : index_ - 1; }
  constexpr void MoveRight() { index_ = (index_ + 1) % kNpcModels.size(); }

  struct InlineRow {
    std::string_view label;
    std::string_view value;
    bool show_left_right;
    std::string_view button;
    std::string_view prompt;
  };

  std::string_view Name(uint32_t language, Localize localize = nullptr) const {
    if (localize) {
      const auto name = localize(Selected().asset_id, language);
      if (!name.empty()) return name;
    }
    return kNpcNames[index_].names[CharacterLanguage(language)];
  }

  InlineRow Row(uint32_t language, Localize localize = nullptr) const {
    return {kSwitchCharacter[CharacterLanguage(language)], Name(language, localize),
            true, "A", LocalizedText(TextKey::Confirm, language)};
  }

  static InlineRow InvincibilityRow(uint32_t language) {
    return {kInvincibilityLabel[CharacterLanguage(language)], {}, false,
            "A", LocalizedText(TextKey::Confirm, language)};
  }

  // true means accepted into the adapter's queue, never that the swap happened.
  bool ConfirmA(QueueSelection queue) const { return queue && queue(Selected().asset_id); }

 private:
  std::size_t index_ = 0;
};

}  // namespace gtav::pause
