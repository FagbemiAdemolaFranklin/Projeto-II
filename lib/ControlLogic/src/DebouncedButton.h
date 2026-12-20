// Reports one press per physical press, ignoring contact bounce.
#pragma once

#include <stdint.h>

class DebouncedButton {
 public:
  explicit DebouncedButton(uint32_t debounceMs = 50) : debounceMs_(debounceMs) {}

  // Returns true once, when a press has been stable for the debounce time.
  bool update(bool pressed, uint32_t nowMs) {
    if (pressed != lastReading_) {
      lastReading_ = pressed;
      changedAtMs_ = nowMs;
    }
    if (pressed == stable_ || nowMs - changedAtMs_ <= debounceMs_) return false;
    stable_ = pressed;
    return stable_;
  }

 private:
  uint32_t debounceMs_;
  uint32_t changedAtMs_ = 0;
  bool lastReading_ = false;
  bool stable_ = false;
};
