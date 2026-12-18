// Host unit test for the feed-outcome logic that the firmware ships
// (components/petkit_feeder/petkit_feed_outcome.h). No ESPHome/Arduino deps.
//
// Build & run:  c++ -std=c++17 -I../components/petkit_feeder test_feed_outcome.cpp -o /tmp/t && /tmp/t

#include "petkit_feed_outcome.h"

#include <cstdio>
#include <cstring>

using namespace esphome::petkit_feeder;

static int failures = 0;
#define CHECK(cond, msg)                                                   \
  do {                                                                     \
    if (!(cond)) {                                                         \
      std::printf("FAIL: %s\n", msg);                                      \
      failures++;                                                          \
    } else {                                                               \
      std::printf("ok:   %s\n", msg);                                      \
    }                                                                      \
  } while (0)

int main() {
  // The device YAML persists these codes in flash. A changed value would
  // relabel results that are already stored on a device.
  CHECK(FEED_OUTCOME_NONE == 0, "NONE code is stable");
  CHECK(FEED_OUTCOME_DISPENSED == 1, "DISPENSED code is stable");
  CHECK(FEED_OUTCOME_DISPENSED_CLOSE_UNCONFIRMED == 2, "DISPENSED_CLOSE_UNCONFIRMED code is stable");
  CHECK(FEED_OUTCOME_DOOR_OPEN_TIMEOUT == 3, "DOOR_OPEN_TIMEOUT code is stable");
  CHECK(FEED_OUTCOME_MOTION_TIMEOUT == 4, "MOTION_TIMEOUT code is stable");
  CHECK(FEED_OUTCOME_MCU_RESET == 5, "MCU_RESET code is stable");
  CHECK(FEED_OUTCOME_SKIPPED_BUSY == 6, "SKIPPED_BUSY code is stable");
  CHECK(FEED_OUTCOME_SKIPPED_NOT_READY == 7, "SKIPPED_NOT_READY code is stable");
  CHECK(FEED_OUTCOME_SKIPPED_INVALID_AMOUNT == 8, "SKIPPED_INVALID_AMOUNT code is stable");
  CHECK(FEED_OUTCOME_IN_PROGRESS == 9, "IN_PROGRESS code is stable");
  CHECK(FEED_OUTCOME_UNKNOWN_RESTARTED == 10, "UNKNOWN_RESTARTED code is stable");
  CHECK(FEED_OUTCOME_NOTHING_DISPENSED == 11, "NOTHING_DISPENSED code is stable");

  // Every defined code has its own label; an undefined code does not crash.
  for (unsigned code = FEED_OUTCOME_NONE; code <= FEED_OUTCOME_NOTHING_DISPENSED; code++)
    CHECK(std::strcmp(feed_outcome_to_string(code), "Unknown") != 0, "defined code has a label");
  CHECK(std::strcmp(feed_outcome_to_string(200), "Unknown") == 0, "undefined code reads Unknown");

  CHECK(decide_feed_outcome(FEED_OUTCOME_NONE, 3, true) == FEED_OUTCOME_DISPENSED,
        "completed servings with a confirmed close are dispensed");
  CHECK(decide_feed_outcome(FEED_OUTCOME_NONE, 3, false) == FEED_OUTCOME_DISPENSED_CLOSE_UNCONFIRMED,
        "completed servings without a confirmed close are flagged");
  CHECK(decide_feed_outcome(FEED_OUTCOME_DOOR_OPEN_TIMEOUT, 0, false) == FEED_OUTCOME_DOOR_OPEN_TIMEOUT,
        "door-open failure wins over the later close result");
  CHECK(decide_feed_outcome(FEED_OUTCOME_MOTION_TIMEOUT, 5, true) == FEED_OUTCOME_MOTION_TIMEOUT,
        "motion timeout wins even after earlier manual servings");
  CHECK(decide_feed_outcome(FEED_OUTCOME_MCU_RESET, 0, false) == FEED_OUTCOME_MCU_RESET,
        "motor-controller reset is reported");
  CHECK(decide_feed_outcome(FEED_OUTCOME_NONE, 0, true) == FEED_OUTCOME_NOTHING_DISPENSED,
        "no failure and no serving is a distinct logic-error result");

  CHECK(add_servings(0, 1) == 1, "first serving counts");
  CHECK(add_servings(19, 1) == 20, "servings accumulate");
  CHECK(add_servings(254, 1) == 255, "count reaches the reporting limit");
  CHECK(add_servings(255, 1) == 255, "count saturates instead of wrapping to zero");
  CHECK(add_servings(250, 20) == 255, "large addition saturates");
  // Before saturation, 256 held manual servings wrapped to zero and reported
  // a dispensed feed as nothing dispensed.
  uint8_t held = 0;
  for (int i = 0; i < 300; i++)
    held = add_servings(held, 1);
  CHECK(held == MAX_REPORTED_SERVINGS, "300 held manual servings report the limit");
  CHECK(decide_feed_outcome(FEED_OUTCOME_NONE, held, true) == FEED_OUTCOME_DISPENSED,
        "a very long manual feed still reports dispensed");

  if (failures != 0) {
    std::printf("\n%d check(s) failed\n", failures);
    return 1;
  }
  std::printf("\nAll feed outcome checks passed\n");
  return 0;
}
