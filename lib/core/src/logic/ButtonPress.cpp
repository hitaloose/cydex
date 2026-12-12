#include "logic/ButtonPress.h"

ButtonEvent ButtonPress::update(bool down, uint32_t now_ms) {
  if (down != raw_) {
    raw_ = down;
    raw_ms_ = now_ms;
  }
  if (raw_ != stable_) {
    if (now_ms - raw_ms_ < kDebounceMs) return ButtonEvent::None;
    stable_ = raw_;
    if (stable_) {
      press_ms_ = now_ms;
      done_ = false;
      return ButtonEvent::Press;
    }
    return done_ ? ButtonEvent::None : ButtonEvent::Short;
  }
  if (stable_ && !done_ && now_ms - press_ms_ >= kLongMs) {
    done_ = true;
    return ButtonEvent::Long;
  }
  return ButtonEvent::None;
}
