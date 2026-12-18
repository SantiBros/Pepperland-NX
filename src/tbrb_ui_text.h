// The port's own texts outside the game's menus (the debug menu, the Discord status), in the
// language chosen for the game (tbrb_language), followed as soon as it changes (tbrb_locale.cpp);
// the game's own text follows it from the next start. The game's menus get their texts from its
// locale files (tbrb_menu_patch.cpp, kTexts), in the same five languages.
#pragma once

// 0 English, 1 French, 2 German, 3 Spanish, 4 Italian.
int TbrbUiLanguage();

struct TbrbText {
  const char* en;
  const char* fr;
  const char* de;
  const char* es;
  const char* it;
};

inline const char* TbrbTr(const TbrbText& t) {
  const char* const v[] = {t.en, t.fr, t.de, t.es, t.it};
  return v[TbrbUiLanguage()];
}
