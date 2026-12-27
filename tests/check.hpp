#pragma once

#include <iostream>
#include <string_view>

inline int failures = 0;

inline void check(bool ok, std::string_view name) {
  std::cout << (ok ? "ok    " : "FAIL  ") << name << '\n';
  failures += !ok;
}
