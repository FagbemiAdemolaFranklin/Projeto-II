// Decides when the blind motor runs. No Arduino code here, so it can be
// tested on a computer (see test/test_control_logic).
#pragma once

enum class Motion { Stopped, Up, Down };
enum class BlindCommand { Up, Down, Stop };
enum class BlindReport { None, Up, Down };  // The end position to publish

struct BlindInputs {
  bool topLimit;
  bool bottomLimit;
  bool upButton;
  bool downButton;
};

class BlindLogic {
 public:
  Motion motion() const { return motion_; }

  // A command from Home Assistant. It keeps running until a limit or STOP.
  void command(BlindCommand command, const BlindInputs& in) {
    startedByButton_ = false;
    if (command == BlindCommand::Up && !in.topLimit) {
      motion_ = Motion::Up;
    } else if (command == BlindCommand::Down && !in.bottomLimit) {
      motion_ = Motion::Down;
    } else {
      motion_ = Motion::Stopped;
    }
  }

  // Call this often. Limit switches are checked before anything else.
  BlindReport update(const BlindInputs& in) {
    if (motion_ == Motion::Up && in.topLimit) {
      motion_ = Motion::Stopped;
      topHandled_ = true;
      return BlindReport::Up;
    }
    if (motion_ == Motion::Down && in.bottomLimit) {
      motion_ = Motion::Stopped;
      bottomHandled_ = true;
      return BlindReport::Down;
    }

    // A handled limit ignores its button until the button is released and the
    // switch has opened. This stops the motor from jogging against the end.
    if (!in.topLimit && !in.upButton) topHandled_ = false;
    if (!in.bottomLimit && !in.downButton) bottomHandled_ = false;

    const bool up = in.upButton && !in.downButton;
    const bool down = in.downButton && !in.upButton;

    if (up && !topHandled_ && motion_ != Motion::Up) {
      if (in.topLimit) {
        motion_ = Motion::Stopped;
        topHandled_ = true;
        return BlindReport::Up;
      }
      motion_ = Motion::Up;
      startedByButton_ = true;
    } else if (down && !bottomHandled_ && motion_ != Motion::Down) {
      if (in.bottomLimit) {
        motion_ = Motion::Stopped;
        bottomHandled_ = true;
        return BlindReport::Down;
      }
      motion_ = Motion::Down;
      startedByButton_ = true;
    } else if (!in.upButton && !in.downButton && startedByButton_) {
      motion_ = Motion::Stopped;  // Buttons move the blind only while held
      startedByButton_ = false;
    }
    return BlindReport::None;
  }

 private:
  Motion motion_ = Motion::Stopped;
  bool startedByButton_ = false;
  bool topHandled_ = false;
  bool bottomHandled_ = false;
};
