#include "data.h"
#include "gamedata.h"
#include "types.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  assert(gamedata_init_embedded());

  assert(INGREDIENT_COUNT == 25);
  assert(DISH_COUNT == 18);
  assert(CHARACTER_COUNT == 17);
  assert(strcmp(gamedata_game_version(), "1.6") == 0);
  assert(strlen(gamedata_content_hash()) == 64);

  assert(strcmp(DISHES[0].name, "Coconut Latte") == 0);
  assert(strcmp(DISHES[0].id, "coconut_latte") == 0);
  assert(DISHES[0].ingredient_count == 2);
  assert(strcmp(INGREDIENTS[DISHES[0].ingredients[0]].name,
                "Coffee Beans") == 0);
  assert(strcmp(CHARACTERS[0].name, "Nanally") == 0);
  assert(CHARACTERS[0].skill_count == 2);
  assert(strcmp(CHARACTERS[CHARACTER_COUNT - 1].id, "nitsa") == 0);
  assert(strcmp(CHARACTERS[CHARACTER_COUNT - 1].name, "Nitsa") == 0);
  assert(CHARACTERS[CHARACTER_COUNT - 1].skill_count == 3);
  assert(CHARACTERS[CHARACTER_COUNT - 1].skills[2].level == 5);
  assert(CHARACTERS[CHARACTER_COUNT - 1].skills[2].value == 27.0);

  assert(gamedata_character_min_level() == 0);
  assert(gamedata_character_max_level() == 5);
  assert(gamedata_dish_min_level() == 1);
  assert(gamedata_dish_max_level() == 2);

  assert(strcmp(gamedata_i18n("de", "trend.None"), "Ohne Trend") == 0);
  assert(strcmp(gamedata_i18n("en", "trend.None"), "No Trend") == 0);
  assert(strcmp(gamedata_i18n("de", "dish.Iced Mocha"), "Eis-Mokka") == 0);
  assert(gamedata_i18n_count() > 100);

  puts("All gamedata tests passed.");
  return 0;
}
