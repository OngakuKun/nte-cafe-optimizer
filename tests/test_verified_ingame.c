/* Verified ingame cases from Fuu's Discord bug report 1576561798239227935
 * and his verified-results file (inbox/nte-cafe-verified.md):
 * Desserts, traffic 2791 (ingame) / 2791.395 (engine), income 2718.16;
 * same roster/menu with Coffee Beans, income 2743.01. The Coffee Beans
 * case pins down the one trend whose bonus ingame is added after the
 * price multiplier instead of being scaled by it.
 * Keep one function per verified ingame case here and call it from main().
 */
#include "data.h"
#include "gamedata.h"
#include "optimizer.h"
#include "trend.h"
#include "types.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static void assert_close(double actual, double expected, double epsilon) {
  if (fabs(actual - expected) > epsilon) {
    fprintf(stderr, "expected %.12f got %.12f (delta %.12f)\n", expected,
            actual, fabs(actual - expected));
  }
  assert(fabs(actual - expected) <= epsilon);
}

static bool str_eq(const char *a, const char *b) {
  return a && b && strcmp(a, b) == 0;
}

static bool test_verified_desserts(void) {
  static const char *VERIFIED_CHARS[] = {
      "Sakiri", "Skia", "Haniel", "Edgar", "Aurelia",
      "Lacrimosa", "Shinku", "Iroi", "Linko", "Akane Rin",
  };
  static const char *VERIFIED_DISHES[] = {
      "Orange Hot Coffee",
      "Coconut Macchiato",
      "Matcha Latte with Milk Cap",
      "Tiramisu",
      "Caramel & Cocoa Mille-Feuille",
  };
  /* Ingames FPH values, displayed with two decimals. */
  static const double VERIFIED_DISH_FPH[] = {487.68, 517.13, 531.85, 576.03,
                                             605.48};
  static const bool VERIFIED_DISH_TREND[] = {false, false, false, true, true};

  DishState dish_state[DISH_COUNT];
  CharacterState character_state[CHARACTER_COUNT];

  for (size_t i = 0; i < DISH_COUNT; ++i) {
    dish_state[i].owned = false;
    dish_state[i].level = 1;
    for (size_t k = 0; k < 5; ++k) {
      if (str_eq(DISHES[i].name, VERIFIED_DISHES[k])) {
        dish_state[i].owned = true;
        dish_state[i].level = 2;
      }
    }
  }
  for (size_t i = 0; i < CHARACTER_COUNT; ++i) {
    character_state[i].owned = false;
    character_state[i].level = 1;
    for (size_t k = 0; k < 10; ++k) {
      if (str_eq(CHARACTERS[i].name, VERIFIED_CHARS[k])) {
        character_state[i].owned = true;
        character_state[i].level = 5;
      }
    }
  }

  Trend trend = {TREND_TAG, "Desserts"};
  CafeSettings settings = {
      .cafes_owned = 5,
      .trend_tag = get_trend_tag(trend),
      .trend_name = trend.name,
      .trend_bonus = get_trend_bonus(trend.type),
      .hotori_cat_decor = true,
      .popularity_bonus = 0.0,
  };
  CafeContext ctx = {
      .dishes = DISHES,
      .dish_count = DISH_COUNT,
      .characters = CHARACTERS,
      .character_count = CHARACTER_COUNT,
      .dish_state = dish_state,
      .character_state = character_state,
      .settings = settings,
  };

  OptimizationResult result;
  if (!optimize_cafe(&ctx, &result)) {
    fputs("optimize_cafe failed for verified ingame case\n", stderr);
    return false;
  }

  /* Engine value 2791.395 is displayed as 2791 ingame. */
  assert_close(result.traffic, 2791.395, 1e-9);
  /* Half a cent: the ingame income 2718.16 must round exactly to this. */
  assert_close(result.income, 2718.16, 0.005);
  assert_close(result.price_buff, 1.56, 1e-9);
  assert_close(result.price_multiplier, 1.055, 1e-9);

  assert(result.dish_count == 5);
  double fph_sum = 0.0;
  for (size_t i = 0; i < 5; ++i) {
    assert(result.dishes[i] != NULL);
    assert(str_eq(result.dishes[i]->name, VERIFIED_DISHES[i]));
    int level = 1;
    for (size_t d = 0; d < DISH_COUNT; ++d) {
      if (&DISHES[d] == result.dishes[i]) {
        level = dish_state[d].level;
        break;
      }
    }
    assert(level == 2);
    double base_price = dish_base_price(result.dishes[i], level, &settings);
    double fph = (base_price + result.price_buff) * result.price_multiplier *
                 (result.traffic / 100.0);
    assert_close(fph, VERIFIED_DISH_FPH[i], 0.005);
    assert(dish_matches_trend(result.dishes[i], &settings) ==
           VERIFIED_DISH_TREND[i]);
    fph_sum += fph;
  }
  assert_close(fph_sum, result.income, 1e-9);

  assert(result.character_count == 10);
  for (size_t i = 0; i < 10; ++i) {
    assert(result.characters[i] != NULL);
    assert(str_eq(result.characters[i]->name, VERIFIED_CHARS[i]));
  }
  return true;
}

static bool test_verified_coffee_beans(void) {
  static const char *VERIFIED_CHARS[] = {
      "Sakiri", "Skia", "Haniel", "Edgar", "Aurelia",
      "Lacrimosa", "Shinku", "Iroi", "Linko", "Akane Rin",
  };
  static const char *VERIFIED_DISHES[] = {
      "Orange Hot Coffee",
      "Coconut Macchiato",
      "Matcha Latte with Milk Cap",
      "Tiramisu",
      "Caramel & Cocoa Mille-Feuille",
  };
  /* Per-dish FPH under the ingame Coffee Beans rule (bonus added after
   * the price multiplier), shown ingame with two decimals. */
  static const double VERIFIED_DISH_FPH[] = {508.61, 538.06, 552.79, 567.51,
                                             576.03};
  static const bool VERIFIED_DISH_TREND[] = {true, true, true, true, false};

  DishState dish_state[DISH_COUNT];
  CharacterState character_state[CHARACTER_COUNT];

  for (size_t i = 0; i < DISH_COUNT; ++i) {
    dish_state[i].owned = false;
    dish_state[i].level = 1;
    for (size_t k = 0; k < 5; ++k) {
      if (str_eq(DISHES[i].name, VERIFIED_DISHES[k])) {
        dish_state[i].owned = true;
        dish_state[i].level = 2;
      }
    }
  }
  for (size_t i = 0; i < CHARACTER_COUNT; ++i) {
    character_state[i].owned = false;
    character_state[i].level = 1;
    for (size_t k = 0; k < 10; ++k) {
      if (str_eq(CHARACTERS[i].name, VERIFIED_CHARS[k])) {
        character_state[i].owned = true;
        character_state[i].level = 5;
      }
    }
  }

  Trend trend = {TREND_INGREDIENT, "Coffee Beans"};
  CafeSettings settings = {
      .cafes_owned = 5,
      .trend_tag = get_trend_tag(trend),
      .trend_name = trend.name,
      .trend_bonus = get_trend_bonus(trend.type),
      .hotori_cat_decor = true,
      .popularity_bonus = 0.0,
  };
  CafeContext ctx = {
      .dishes = DISHES,
      .dish_count = DISH_COUNT,
      .characters = CHARACTERS,
      .character_count = CHARACTER_COUNT,
      .dish_state = dish_state,
      .character_state = character_state,
      .settings = settings,
  };

  OptimizationResult result;
  if (!optimize_cafe(&ctx, &result)) {
    fputs("optimize_cafe failed for verified coffee beans case\n", stderr);
    return false;
  }

  /* Engine value 2791.395 is displayed as 2791 ingame. */
  assert_close(result.traffic, 2791.395, 1e-9);
  /* The pre-fix library reported 2747.61 here (the Beverages income);
   * ingame the Coffee Beans bonus is not scaled by the multiplier. */
  assert_close(result.income, 2743.01, 0.005);
  assert_close(result.price_buff, 1.56, 1e-9);
  assert_close(result.price_multiplier, 1.055, 1e-9);

  assert(result.dish_count == 5);
  double fph_sum = 0.0;
  for (size_t i = 0; i < 5; ++i) {
    assert(result.dishes[i] != NULL);
    assert(str_eq(result.dishes[i]->name, VERIFIED_DISHES[i]));
    int level = 1;
    for (size_t d = 0; d < DISH_COUNT; ++d) {
      if (&DISHES[d] == result.dishes[i]) {
        level = dish_state[d].level;
        break;
      }
    }
    assert(level == 2);
    double base_price = dish_base_price(result.dishes[i], level, &settings);
    double post_trend =
        (dish_matches_trend(result.dishes[i], &settings) &&
         trend_bonus_after_price_multiplier(&settings))
            ? dish_trend_bonus(result.dishes[i], &settings)
            : 0.0;
    double fph = ((base_price - post_trend + result.price_buff) *
                      result.price_multiplier +
                  post_trend) *
                 (result.traffic / 100.0);
    assert_close(fph, VERIFIED_DISH_FPH[i], 0.005);
    assert(dish_matches_trend(result.dishes[i], &settings) ==
           VERIFIED_DISH_TREND[i]);
    fph_sum += fph;
  }
  assert_close(fph_sum, result.income, 1e-9);

  assert(result.character_count == 10);
  for (size_t i = 0; i < 10; ++i) {
    assert(result.characters[i] != NULL);
    assert(str_eq(result.characters[i]->name, VERIFIED_CHARS[i]));
  }
  return true;
}

int main(void) {
  if (!gamedata_init_embedded())
    return 1;

  if (!test_verified_desserts())
    return 1;

  if (!test_verified_coffee_beans())
    return 1;

  puts("Verified ingame tests passed.");
  return 0;
}
