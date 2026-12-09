#include <unity.h>
#include "access_rule.h"

void setUp() {}
void tearDown() {}

void test_inside_normal_window() { TEST_ASSERT_TRUE(within_window(480, 1020, 600)); }
void test_outside_normal_window() { TEST_ASSERT_FALSE(within_window(480, 1020, 1100)); }
void test_end_is_exclusive() { TEST_ASSERT_FALSE(within_window(480, 1020, 1020)); }
void test_window_across_midnight() {
  TEST_ASSERT_TRUE(within_window(1320, 360, 30));
  TEST_ASSERT_FALSE(within_window(1320, 360, 720));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_inside_normal_window);
  RUN_TEST(test_outside_normal_window);
  RUN_TEST(test_end_is_exclusive);
  RUN_TEST(test_window_across_midnight);
  return UNITY_END();
}
