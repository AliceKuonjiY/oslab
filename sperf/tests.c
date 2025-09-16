#include <string.h>

#include <testkit.h>
#include "sperf.h"

// TestKit lacks support of fork().
// Write unit tests here.

UnitTest(test_regex_match) {
    char str[64];
    tk_assert(regex_match("([a-zA-Z0-9_]+)\\(",
                          "sys_call(1, 2, 3) = 0 <0.001234>",
                          str) == 0,
              "regex_match failed to match the str");
    tk_assert(strcmp(str, "sys_call") == 0, "regex_match matched a wrong str");
    tk_assert(regex_match("<([0-9]+\\.[0-9]+)>",
                          "sys_call(1, 2, 3) = 0 <0.001234>",
                          str) == 0,
              "regex_match failed to match the str");
    tk_assert(strcmp(str, "0.001234") == 0, "regex_match matched a wrong str");
}
