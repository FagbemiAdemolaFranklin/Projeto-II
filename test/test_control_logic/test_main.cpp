#include <BlindLogic.h>
#include <DebouncedButton.h>
#include <unity.h>

void setUp() {}
void tearDown() {}

namespace {
const BlindInputs IDLE = {false, false, false, false};
const BlindInputs AT_TOP = {true, false, false, false};
const BlindInputs AT_BOTTOM = {false, true, false, false};
const BlindInputs UP_HELD = {false, false, true, false};
const BlindInputs DOWN_HELD = {false, false, false, true};
const BlindInputs UP_HELD_AT_TOP = {true, false, true, false};
}  // namespace

#define ASSERT_MOTION(expected, blind) \
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Motion::expected), static_cast<int>((blind).motion()))
#define ASSERT_REPORT(expected, actual) \
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BlindReport::expected), static_cast<int>(actual))

void test_command_runs_until_top_limit() {
  BlindLogic blind;
  blind.command(BlindCommand::Up, IDLE);
  ASSERT_REPORT(None, blind.update(IDLE));
  ASSERT_MOTION(Up, blind);
  ASSERT_REPORT(Up, blind.update(AT_TOP));
  ASSERT_MOTION(Stopped, blind);
}

void test_command_runs_until_bottom_limit() {
  BlindLogic blind;
  blind.command(BlindCommand::Down, IDLE);
  ASSERT_REPORT(Down, blind.update(AT_BOTTOM));
  ASSERT_MOTION(Stopped, blind);
}

void test_command_towards_closed_limit_does_not_move() {
  BlindLogic blind;
  blind.command(BlindCommand::Up, AT_TOP);
  ASSERT_MOTION(Stopped, blind);
  blind.command(BlindCommand::Down, AT_BOTTOM);
  ASSERT_MOTION(Stopped, blind);
}

void test_can_leave_a_limit() {
  BlindLogic blind;
  blind.command(BlindCommand::Down, AT_TOP);
  blind.update(AT_TOP);
  ASSERT_MOTION(Down, blind);
}

void test_stop_command() {
  BlindLogic blind;
  blind.command(BlindCommand::Up, IDLE);
  blind.command(BlindCommand::Stop, IDLE);
  blind.update(IDLE);
  ASSERT_MOTION(Stopped, blind);
}

void test_button_moves_only_while_held() {
  BlindLogic blind;
  blind.update(DOWN_HELD);
  ASSERT_MOTION(Down, blind);
  blind.update(IDLE);
  ASSERT_MOTION(Stopped, blind);
}

void test_releasing_buttons_does_not_stop_a_command() {
  BlindLogic blind;
  blind.command(BlindCommand::Up, IDLE);
  blind.update(IDLE);
  blind.update(IDLE);
  ASSERT_MOTION(Up, blind);
}

void test_limit_bounce_with_button_held_does_not_restart_motor() {
  BlindLogic blind;
  blind.update(UP_HELD);
  ASSERT_REPORT(Up, blind.update(UP_HELD_AT_TOP));
  ASSERT_REPORT(None, blind.update(UP_HELD));  // Switch bounces open
  ASSERT_MOTION(Stopped, blind);
}

void test_button_at_limit_reports_once() {
  BlindLogic blind;
  ASSERT_REPORT(Up, blind.update(UP_HELD_AT_TOP));
  ASSERT_REPORT(None, blind.update(UP_HELD_AT_TOP));
  ASSERT_MOTION(Stopped, blind);
}

void test_button_works_again_after_blind_leaves_limit() {
  BlindLogic blind;
  blind.update(UP_HELD_AT_TOP);
  blind.update(IDLE);
  blind.update(UP_HELD);
  ASSERT_MOTION(Up, blind);
}

void test_debounce_ignores_bounce_and_fires_once() {
  DebouncedButton button(50);
  TEST_ASSERT_FALSE(button.update(true, 1000));
  TEST_ASSERT_FALSE(button.update(false, 1010));
  TEST_ASSERT_FALSE(button.update(true, 1020));
  TEST_ASSERT_FALSE(button.update(true, 1060));
  TEST_ASSERT_TRUE(button.update(true, 1071));
  TEST_ASSERT_FALSE(button.update(true, 1200));
  TEST_ASSERT_FALSE(button.update(false, 1300));
  TEST_ASSERT_FALSE(button.update(false, 1400));
  TEST_ASSERT_FALSE(button.update(true, 1500));
  TEST_ASSERT_TRUE(button.update(true, 1551));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_command_runs_until_top_limit);
  RUN_TEST(test_command_runs_until_bottom_limit);
  RUN_TEST(test_command_towards_closed_limit_does_not_move);
  RUN_TEST(test_can_leave_a_limit);
  RUN_TEST(test_stop_command);
  RUN_TEST(test_button_moves_only_while_held);
  RUN_TEST(test_releasing_buttons_does_not_stop_a_command);
  RUN_TEST(test_limit_bounce_with_button_held_does_not_restart_motor);
  RUN_TEST(test_button_at_limit_reports_once);
  RUN_TEST(test_button_works_again_after_blind_leaves_limit);
  RUN_TEST(test_debounce_ignores_bounce_and_fires_once);
  return UNITY_END();
}
