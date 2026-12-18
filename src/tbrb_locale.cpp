// Language and player name, set before the game starts (TbrbApp::OnPostSetup).
//
// Language: the game asks the console for its language (XGetLanguage / XConfig) and uses it when
// its files have it. The disc this port was built from has English, French, German, Spanish and
// Italian. "auto" follows the Switch's system language and falls back to English.
//
// Player name: the game shows the profile's gamertag ("User" until now). It is the nickname of the
// Switch user who started the game, turned into a gamertag (src/player_name.h), unless
// tbrb_player_name sets one. Saves stay where they were: their folder does not depend on the name
// (SDK, UserProfile::content_folder_name).

#include <cstdint>
#include <cstring>
#include <atomic>
#include <string>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xam/user_profile.h>

#include "player_name.h"
#include "tbrb_ui_text.h"

#ifdef __SWITCH__
#include <switch.h>
#endif

REXCVAR_DEFINE_STRING(tbrb_language, "auto", "TBRB/Gameplay",
                      "Language|Language of the game's text and menus. auto: the Switch's system "
                      "language when the game has it, otherwise English")
    .allowed({"auto", "english", "french", "german", "spanish", "italian"})
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(tbrb_player_name, "", "TBRB/Gameplay",
                      "Player name|Name the game shows for the player. Empty: the name of the "
                      "Switch user profile that started the game")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DECLARE(uint32_t, user_language);


namespace {

// Xbox 360 XLanguage values.
constexpr uint32_t kEnglish = 1, kGerman = 3, kFrench = 4, kSpanish = 5, kItalian = 6;

const char* LanguageName(uint32_t id) {
  switch (id) {
    case kGerman: return "German";
    case kFrench: return "French";
    case kSpanish: return "Spanish";
    case kItalian: return "Italian";
  }
  return "English";
}

uint32_t SystemLanguage() {
#ifdef __SWITCH__
  uint32_t out = kEnglish;
  if (R_SUCCEEDED(setInitialize())) {
    u64 code = 0;
    SetLanguage language = SetLanguage_ENUS;
    if (R_SUCCEEDED(setGetSystemLanguage(&code)) && R_SUCCEEDED(setMakeLanguage(code, &language))) {
      switch (language) {
        case SetLanguage_FR:
        case SetLanguage_FRCA: out = kFrench; break;
        case SetLanguage_DE: out = kGerman; break;
        case SetLanguage_ES:
        case SetLanguage_ES419: out = kSpanish; break;
        case SetLanguage_IT: out = kItalian; break;
        default: out = kEnglish; break;
      }
    }
    setExit();
  }
  return out;
#else
  return kEnglish;
#endif
}

uint32_t ChosenLanguage(const std::string& setting) {
  if (setting == "french") return kFrench;
  if (setting == "german") return kGerman;
  if (setting == "spanish") return kSpanish;
  if (setting == "italian") return kItalian;
  if (setting == "english") return kEnglish;
  return SystemLanguage();
}

#ifdef __SWITCH__
// The nickname of the user who started the game: the one chosen at launch (title takeover through
// a game that asks for a user), else the last one who opened an application.
std::string SwitchNickname() {
  std::string out;
  bool open = R_SUCCEEDED(accountInitialize(AccountServiceType_Application));
  if (!open) open = R_SUCCEEDED(accountInitialize(AccountServiceType_System));
  if (!open) {
    REXLOG_WARN("player name: the account service could not be opened");
    return out;
  }
  AccountUid uid = {};
  const char* how = "chosen at launch";
  if (R_FAILED(accountGetPreselectedUser(&uid)) || !accountUidIsValid(&uid)) {
    how = "last user";
    if (R_FAILED(accountGetLastOpenedUser(&uid)) || !accountUidIsValid(&uid)) {
      accountExit();
      REXLOG_INFO("player name: no Switch user to take it from");
      return out;
    }
  }
  AccountProfile profile;
  if (R_SUCCEEDED(accountGetProfile(&profile, uid))) {
    AccountProfileBase base = {};
    if (R_SUCCEEDED(accountProfileGet(&profile, nullptr, &base))) {
      out.assign(base.nickname, strnlen(base.nickname, sizeof(base.nickname)));
      REXLOG_INFO("player name: Switch profile ({})", how);
    }
    accountProfileClose(&profile);
  }
  accountExit();
  return out;
}
#endif

}  // namespace

void TbrbApplyPlayerName(rex::Runtime* runtime);

// tbrb_ui_text.h: the language chosen for the game (tbrb_language), followed at once. The game's
// own text changes at the next start; the port's own menus (the debug menu, the shader window, the
// Discord status) change as soon as the choice does, from the Settings menu or the debug menu.
// "auto" is the console's language, asked once.
int TbrbUiLanguage() {
  static std::atomic<uint32_t> system_language{0};
  struct Cache {
    std::string setting;
    int index = 0;
    bool valid = false;
  };
  thread_local Cache cache;
  const std::string& setting = REXCVAR_GET(tbrb_language);
  if (cache.valid && cache.setting == setting) return cache.index;
  uint32_t language = 0;
  if (setting == "english" || setting == "french" || setting == "german" || setting == "spanish" ||
      setting == "italian") {
    language = ChosenLanguage(setting);
  } else {
    language = system_language.load(std::memory_order_relaxed);
    if (!language) {
      language = SystemLanguage();
      system_language.store(language, std::memory_order_relaxed);
    }
  }
  int index = 0;
  switch (language) {
    case kFrench: index = 1; break;
    case kGerman: index = 2; break;
    case kSpanish: index = 3; break;
    case kItalian: index = 4; break;
    default: index = 0; break;
  }
  cache.setting = setting;
  cache.index = index;
  cache.valid = true;
  return index;
}

void TbrbApplyLocale(rex::Runtime* runtime) {
  const std::string setting = REXCVAR_GET(tbrb_language);
  const uint32_t language = ChosenLanguage(setting);
  REXCVAR_SET(user_language, language);
  REXLOG_INFO("language: {} (setting \"{}\")", LanguageName(language), setting);
  TbrbApplyPlayerName(runtime);
}

// Also from the Settings menu (tbrb_settings_menu.cpp) when the name changes.
void TbrbApplyPlayerName(rex::Runtime* runtime) {
  auto* kernel = runtime ? runtime->kernel_state() : nullptr;
  auto* profile = kernel ? kernel->user_profile() : nullptr;
  if (!profile) return;
  std::string name = REXCVAR_GET(tbrb_player_name);
#ifdef __SWITCH__
  if (name.empty()) name = SwitchNickname();
#endif
  if (name.empty()) return;  // the SDK's own default
  const std::string gamertag = tbrb::player_name::ToGamertag(name);
  profile->set_name(gamertag);
  REXLOG_INFO("player name: \"{}\"", gamertag);
}
