#pragma once

// Pure, dependency-free feed-outcome logic. No ESPHome/Arduino includes, so
// the host tests in ../../tests/ exercise the same code that the firmware runs.

#include <cstdint>

namespace esphome {
namespace petkit_feeder {

// Result of one feed request. The device YAML stores these codes in flash, so
// keep every existing value unchanged and append new values at the end.
enum FeedOutcome : uint8_t {
  FEED_OUTCOME_NONE = 0,
  FEED_OUTCOME_DISPENSED = 1,
  FEED_OUTCOME_DISPENSED_CLOSE_UNCONFIRMED = 2,
  FEED_OUTCOME_DOOR_OPEN_TIMEOUT = 3,
  FEED_OUTCOME_MOTION_TIMEOUT = 4,
  // The ESP8266 reset the M0 during the transaction. A reboot that the M0
  // starts by itself is not detected; it ends as FEED_OUTCOME_MOTION_TIMEOUT.
  FEED_OUTCOME_MCU_RESET = 5,
  FEED_OUTCOME_SKIPPED_BUSY = 6,
  FEED_OUTCOME_SKIPPED_NOT_READY = 7,
  FEED_OUTCOME_SKIPPED_INVALID_AMOUNT = 8,
  FEED_OUTCOME_IN_PROGRESS = 9,
  FEED_OUTCOME_UNKNOWN_RESTARTED = 10,
  // The transaction ended without a recorded failure and without a completed
  // serving. The state machine does not produce this; it marks a logic error.
  FEED_OUTCOME_NOTHING_DISPENSED = 11,
};

// Completed servings are reported as uint8_t. A held manual feed has no upper
// limit, so the count saturates at this value instead of wrapping to zero.
static const uint8_t MAX_REPORTED_SERVINGS = 0xFF;

inline uint8_t add_servings(uint8_t completed, uint8_t added) {
  const unsigned total = static_cast<unsigned>(completed) + added;
  return total > MAX_REPORTED_SERVINGS ? MAX_REPORTED_SERVINGS : static_cast<uint8_t>(total);
}

// Outcome of a started transaction. The first recorded failure wins, so a
// door-close timeout after a door-open timeout still reports the door-open
// failure.
inline FeedOutcome decide_feed_outcome(FeedOutcome failure, uint8_t completed_servings,
                                       bool close_confirmed) {
  if (failure != FEED_OUTCOME_NONE)
    return failure;
  if (completed_servings == 0)
    return FEED_OUTCOME_NOTHING_DISPENSED;
  return close_confirmed ? FEED_OUTCOME_DISPENSED : FEED_OUTCOME_DISPENSED_CLOSE_UNCONFIRMED;
}

inline const char *feed_outcome_to_string(uint8_t outcome) {
  switch (outcome) {
    case FEED_OUTCOME_NONE:
      return "No result";
    case FEED_OUTCOME_DISPENSED:
      return "Dispensed";
    case FEED_OUTCOME_DISPENSED_CLOSE_UNCONFIRMED:
      return "Dispensed, door close not confirmed";
    case FEED_OUTCOME_DOOR_OPEN_TIMEOUT:
      return "Failed: door open not confirmed";
    case FEED_OUTCOME_MOTION_TIMEOUT:
      return "Failed: dispenser timed out";
    case FEED_OUTCOME_MCU_RESET:
      return "Failed: motor controller reset";
    case FEED_OUTCOME_SKIPPED_BUSY:
      return "Skipped: feeder busy";
    case FEED_OUTCOME_SKIPPED_NOT_READY:
      return "Skipped: motor controller not ready";
    case FEED_OUTCOME_SKIPPED_INVALID_AMOUNT:
      return "Skipped: invalid amount";
    case FEED_OUTCOME_IN_PROGRESS:
      return "Feeding";
    case FEED_OUTCOME_UNKNOWN_RESTARTED:
      return "Unknown: feeder restarted during feed";
    case FEED_OUTCOME_NOTHING_DISPENSED:
      return "Failed: nothing dispensed";
    default:
      return "Unknown";
  }
}

}  // namespace petkit_feeder
}  // namespace esphome
