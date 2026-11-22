// Host check for src/player_name.h: Switch nicknames to the gamertags the game can draw.
// Build: g++ -std=c++20 -I../../src player_name_check.cpp -o player_name_check
#include <cstdio>
#include <string>

#include "player_name.h"

int main() {
  int failures = 0;
  struct Case {
    const char* in;
    const char* out;
  } cases[] = {
      {"Pepito", "Pepito"},
      {"Santi2", "Santi2"},
      {"Martín", "Martin"},
      {"Ñandú", "Nandu"},
      {"Jürgen", "Jurgen"},
      {"François", "Francois"},
      {"Straße", "Strasse"},
      {"Santi_2", "Santi 2"},
      {"  spaced  out ", "spaced out"},
      {"たろう", "Player"},          // no ASCII form at all
      {"Ana ★", "Ana"},             // a symbol is dropped
      {"", "Player"},
      {"ABCDEFGHIJKLMNOPQRSTU", "ABCDEFGHIJKLMNO"},  // 15 characters at most
      {"\xff\xfe" "Bad", "Bad"},     // invalid UTF-8 bytes skipped
  };
  for (const auto& c : cases) {
    const std::string got = tbrb::player_name::ToGamertag(c.in);
    const bool ok = got == c.out;
    std::printf("%s  \"%s\" -> \"%s\"%s%s\n", ok ? "ok  " : "FAIL", c.in, got.c_str(),
                ok ? "" : ", expected ", ok ? "" : c.out);
    if (!ok) ++failures;
  }
  std::printf(failures ? "%d FAILED\n" : "all checks passed\n", failures);
  return failures ? 1 : 0;
}
