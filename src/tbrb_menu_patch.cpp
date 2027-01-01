// The Settings menu's changes to the game's script files (see tbrb_menu_patch.h).

#include "tbrb_menu_patch.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <set>
#include <string_view>

#include <zlib.h>

#include "hx_data.h"
#include "switch_button_glyphs.h"

namespace tbrb::menu {

const std::vector<Setting>& Settings() {
  // Every list here (the root, a group, a setting's choices) shows in the game's main menu popup,
  // which has 7 buttons: an eighth entry makes the game's own script reach for a button that isn't
  // there and crash (1.1.0's first CONTROLS had 8). CheckSettingsTree refuses such a tree, and the
  // menu check (tools/checks/menu_patch_check.cpp) fails on it.
  static const std::vector<Setting> settings = {
      // 1.1.0 final: Frame Rate, 3D Resolution and CPU Cores in one group, to make room for Theater
      // Mode's group.
      {"tbrb_performance_menu",
       {},
       {
           {"tbrb_frame_rate", {"tbrb_fps_auto", "tbrb_fps_30", "tbrb_fps_60"}},
           {"tbrb_resolution",
            {"tbrb_res_dynamic", "tbrb_res_100", "tbrb_res_85", "tbrb_res_75", "tbrb_res_60"}},
           {"tbrb_cpu_cores", {"tbrb_cores_4", "tbrb_cores_3"}},
       }},
      {"tbrb_picture_menu",
       {},
       {
           {"tbrb_brightness", {"tbrb_bright_high", "tbrb_bright_normal", "tbrb_bright_low"}},
           {"tbrb_saturation", {"tbrb_sat_natural", "tbrb_sat_vivid", "tbrb_sat_strong"}},
           {"tbrb_sharpness", {"tbrb_off", "tbrb_sharp_low", "tbrb_sharp_medium", "tbrb_sharp_high"}},
           {"tbrb_prompts", {"tbrb_prompts_switch", "tbrb_prompts_xbox"}},
       }},
      {"tbrb_sound_menu",
       {},
       {
           {"tbrb_volume",
            {"tbrb_vol_100", "tbrb_vol_85", "tbrb_vol_70", "tbrb_vol_55", "tbrb_vol_40",
             "tbrb_vol_25", "tbrb_vol_10"}},
           {"tbrb_mic", {"tbrb_mic_auto", "tbrb_off"}},
       }},
      {"tbrb_language",
       {"tbrb_lang_auto", "tbrb_lang_english", "tbrb_lang_french", "tbrb_lang_german",
        "tbrb_lang_spanish", "tbrb_lang_italian"}},
      {"tbrb_controls_menu",
       {},
       {
           // 1.2.0 Wii options kept on each player's row (tbrb_inst_wii_*); see tbrb_settings_menu.cpp.
           {"tbrb_player_instruments",
            {},
            {
                {"tbrb_instrument_player_1",
                 {"tbrb_inst_guitar", "tbrb_inst_bass", "tbrb_inst_drums", "tbrb_inst_vocals",
                  "tbrb_inst_wii_guitar", "tbrb_inst_wii_bass", "tbrb_inst_wii_drums"}},
                {"tbrb_instrument_player_2",
                 {"tbrb_inst_guitar", "tbrb_inst_bass", "tbrb_inst_drums", "tbrb_inst_vocals",
                  "tbrb_inst_wii_guitar", "tbrb_inst_wii_bass", "tbrb_inst_wii_drums"}},
                {"tbrb_instrument_player_3",
                 {"tbrb_inst_guitar", "tbrb_inst_bass", "tbrb_inst_drums", "tbrb_inst_vocals",
                  "tbrb_inst_wii_guitar", "tbrb_inst_wii_bass", "tbrb_inst_wii_drums"}},
                {"tbrb_instrument_player_4",
                 {"tbrb_inst_guitar", "tbrb_inst_bass", "tbrb_inst_drums", "tbrb_inst_vocals",
                  "tbrb_inst_wii_guitar", "tbrb_inst_wii_bass", "tbrb_inst_wii_drums"}},
            }},
           {"tbrb_controls", {"tbrb_ctl_triggers", "tbrb_ctl_original", "tbrb_ctl_custom"}},
           {"tbrb_button_mapping",
            {},
            {
                {"tbrb_map_green", {}, {}, true},
                {"tbrb_map_red", {}, {}, true},
                {"tbrb_map_yellow", {}, {}, true},
                {"tbrb_map_blue", {}, {}, true},
                {"tbrb_map_orange", {}, {}, true},
                {"tbrb_map_overdrive", {}, {}, true},
            }},
           // Smart: by the song's chart (a single note at its press, a chord when all its frets are
           // down); Simple: every press waits the chord window; Off: strum with the D-pad.
           {"tbrb_strum", {"tbrb_strum_smart", "tbrb_strum_simple", "tbrb_off"}},
           {"tbrb_whammy", {"tbrb_whammy_right", "tbrb_whammy_left", "tbrb_off"}},
           {"tbrb_drum_layout", {"tbrb_ctl_triggers", "tbrb_drum_face"}},
           // Vibration on or off and its strength in one list (1.1.0 had two rows).
           {"tbrb_rumble",
            {"tbrb_off", "tbrb_rumble_20", "tbrb_rumble_40", "tbrb_rumble_60", "tbrb_rumble_80",
             "tbrb_rumble_100"}},
       }},
      {"tbrb_system_menu",
       {},
       {
           {"tbrb_player_name", {"tbrb_name_profile", "tbrb_name_enter"}},
           {"tbrb_update", {}, {}, false, true},
           {"tbrb_update_check", {"tbrb_on", "tbrb_off"}},
           {"tbrb_discord", {"tbrb_on", "tbrb_off"}},
           {"tbrb_discord_icon", {"tbrb_icon_sunburst", "tbrb_icon_flower", "tbrb_icon_none"}},
           {"tbrb_dlc", {"tbrb_on", "tbrb_dlc_official", "tbrb_dlc_custom", "tbrb_off"}},
           {"tbrb_menu_back", {"tbrb_on", "tbrb_off"}},
       }},
      {"tbrb_theater_menu",
       {},
       {
           // Theater Mode's gameplay sounds and crowd (off by default: the song only), and the
           // screen kept on while a song plays (no dimming, no auto sleep).
           {"tbrb_theater_sfx", {"tbrb_on", "tbrb_off"}},
           {"tbrb_theater_crowd", {"tbrb_on", "tbrb_off"}},
           {"tbrb_theater_awake", {"tbrb_on", "tbrb_off"}},
       }},
  };
  return settings;
}

namespace {
// The buttons of a main menu screen (main.milo and main_popup.milo): every list the menu shows has
// at most this many entries.
constexpr size_t kMainMenuButtons = 7;
}  // namespace

// The Settings tree fits the menu: every list at most kMainMenuButtons entries, and no deeper than
// its screens go (SETTINGS is the second popup screen; a group inside a group uses the fifth screen
// for its settings' choices).
bool CheckSettingsTree(std::string* error) {
  auto fail = [error](const std::string& what) {
    *error = "settings: " + what;
    return false;
  };
  const auto& root = Settings();
  if (root.size() > kMainMenuButtons) return fail("SETTINGS has more than 7 entries");
  for (const Setting& s : root) {
    if (s.choices.size() > kMainMenuButtons) return fail(std::string(s.token) + " has more than 7 choices");
    if (s.items.size() > kMainMenuButtons) return fail(std::string(s.token) + " has more than 7 entries");
    for (const Setting& c : s.items) {
      if (c.choices.size() > kMainMenuButtons) return fail(std::string(c.token) + " has more than 7 choices");
      if (c.items.size() > kMainMenuButtons) return fail(std::string(c.token) + " has more than 7 entries");
      for (const Setting& d : c.items) {
        if (d.choices.size() > kMainMenuButtons) return fail(std::string(d.token) + " has more than 7 choices");
        if (!d.items.empty()) return fail(std::string(d.token) + " is too deep for the menu's screens");
      }
    }
  }
  return true;
}

namespace {
const Setting* FindIn(const std::vector<Setting>& list, const std::string& token) {
  for (const Setting& s : list) {
    if (token == s.token) return &s;
    if (const Setting* found = FindIn(s.items, token)) return found;
  }
  return nullptr;
}
void Walk(const std::vector<Setting>& list, const std::function<void(const Setting&)>& f) {
  for (const Setting& s : list) {
    f(s);
    Walk(s.items, f);
  }
}
}  // namespace

const Setting* FindSetting(const std::string& token) { return FindIn(Settings(), token); }

namespace {

// The script the port adds to main_panel (ui/main/main.dta). In the game's own syntax; `printf`
// is the bridge to the port (tbrb_settings_menu.cpp): {printf tbrb select SETTING CHOICE} applies
// a choice and returns 1 when it takes effect at the next start (the menu then says so),
// {printf tbrb current SETTING} the index of the current choice (-1: none to show),
// {printf tbrb label ENTRY} the index of the value its label shows (a choice of a setting, or for
// a button row its button in tbrb_button_names), {printf tbrb capture ROW} starts waiting for the
// button of a button row and {printf tbrb capture_poll} says when it came (0 while waiting).
// A choice goes back to the list it was chosen from (the screen's `back`).
constexpr std::string_view kPanelHandlers = R"DTA(
(tbrb_button_names
   (tbrb_btn_zl
      tbrb_btn_l
      tbrb_btn_r
      tbrb_btn_zr
      tbrb_btn_a
      tbrb_btn_b
      tbrb_btn_x
      tbrb_btn_y
      tbrb_btn_up
      tbrb_btn_down
      tbrb_btn_left
      tbrb_btn_right
      tbrb_btn_plus
      tbrb_btn_minus
      tbrb_btn_lstick
      tbrb_btn_rstick
      tbrb_btn_none))
(tbrb_select
   ($name)
   {do
      ($screen {ui current_screen})
      ($result {printf tbrb select {$screen get_header} $name})
      {if_else
         {'==' $result 1}
         {do {tbrb_notice_screen set back_to {$screen get back}} {ui push_screen tbrb_notice_screen}}
         {ui goto_screen {$screen get back}}}})
(tbrb_label_settings
   ($cur)
   {foreach_int
      $i
      1
      {size $cur}
      {do
         ($node {elem $cur $i})
         {if_else
            {'==' {type $node} kDataArray}
            {do
               ($setting {elem $node 0})
               ($index {printf tbrb label $setting})
               {if
                  {'>=' $index 0}
                  {{$this find_button $setting}
                     set_token_fmt
                     $setting
                     {localize {elem $node {'+' $index 1}}}}}}
            {do
               ($index {printf tbrb label $node})
               {if
                  {'>=' $index 0}
                  {{$this find_button $node}
                     set_token_fmt
                     $node
                     {localize
                        {elem
                           {if_else {'==' $node tbrb_update} [tbrb_update_words] [tbrb_button_names]}
                           $index}}}}}}}})
(tbrb_focus_current
   ($setting)
   {do
      ($index {printf tbrb current $setting})
      ($shown {printf tbrb label $setting})
      {if
         {'>=' $index 0}
         {do
            ($btn {buttons.set get (objects $index)})
            {$this set_focus $btn}
            {$btn skip_to_focused}}}
      {if
         {'>=' $shown 0}
         {header.lbl
            set_token_fmt
            $setting
            {localize {elem {{ui current_screen} get current} {'+' $shown 1}}}}}})
(tbrb_update_words
   (tbrb_upd_w_off
      tbrb_upd_w_idle
      tbrb_upd_w_checking
      tbrb_upd_w_latest
      tbrb_upd_w_available
      tbrb_upd_w_downloading
      tbrb_upd_w_installed
      tbrb_upd_w_failed
      tbrb_upd_w_failed
      tbrb_upd_w_failed
      tbrb_upd_w_failed
      tbrb_upd_w_failed))
(tbrb_update_open
   {do
      {printf tbrb update_open}
      {tbrb_update_screen set list_screen {ui current_screen}}
      {ui push_screen tbrb_update_screen}})
(tbrb_update_notice
   {if
      {'==' {printf tbrb update_notify} 1}
      {do {tbrb_update_screen set list_screen ''} {ui push_screen tbrb_update_screen}}})
(tbrb_capture
   ($name)
   {do
      {printf tbrb capture $name}
      {tbrb_capture_screen set list_screen {ui current_screen}}
      {tbrb_capture_screen set message {switch $name CAPTURE_MESSAGES}}
      {ui push_screen tbrb_capture_screen}})
)DTA";

// A screen for "applies at the next start", with the game's own OK dialog; it goes back to the
// list the choice was made from.
constexpr std::string_view kNoticeScreen = R"DTA(
{new
   BandScreen
   tbrb_update_screen
   (panels dialog_panel)
   (focus dialog_panel)
   (list_screen '')
   (shown -1)
   (active FALSE)
   (enter {set [active] TRUE} {set [shown] -1} {$this tbrb_show} {$this tbrb_later})
   (exit
      {set [active] FALSE}
      {if {'!=' [list_screen] ''} {main_panel tbrb_label_settings {[list_screen] get current}}})
   (tbrb_later
      {script_task kTaskUISeconds (delay 0.25) (script {tbrb_update_screen tbrb_poll})})
   (tbrb_poll {if [active] {$this tbrb_show} {$this tbrb_later}})
   (tbrb_show
      {do
         ($s {printf tbrb update_state})
         {if
            {'||' {'!=' $s [shown]} {'==' $s 5}}
            {set [shown] $s}
            {switch
               $s
               (2 {dialog_panel set_msg tbrb_upd_m_checking})
               (3
                  {dialog_panel set_ok tbrb_upd_m_latest}
                  {{dialog_panel find msg.lbl}
                     set_token_fmt
                     tbrb_upd_m_latest
                     {printf tbrb update_version 3}
                     {printf tbrb update_version 4}
                     {printf tbrb update_version 5}})
               (4
                  {dialog_panel set_yesno tbrb_upd_m_available yes.btn}
                  {{dialog_panel find msg.lbl}
                     set_token_fmt
                     tbrb_upd_m_available
                     {printf tbrb update_version 0}
                     {printf tbrb update_version 1}
                     {printf tbrb update_version 2}})
               (5
                  {dialog_panel set_msg tbrb_upd_m_downloading}
                  {{dialog_panel find msg.lbl}
                     set_token_fmt
                     tbrb_upd_m_downloading
                     {printf tbrb update_version 0}
                     {printf tbrb update_version 1}
                     {printf tbrb update_version 2}
                     {printf tbrb update_percent}})
               (6
                  {dialog_panel set_yesno tbrb_upd_m_installed yes.btn}
                  {{dialog_panel find msg.lbl}
                     set_token_fmt
                     tbrb_upd_m_installed
                     {printf tbrb update_version 0}
                     {printf tbrb update_version 1}
                     {printf tbrb update_version 2}})
               (7 {dialog_panel set_ok tbrb_upd_m_offline})
               (8 {dialog_panel set_ok tbrb_upd_m_github})
               (9 {dialog_panel set_ok tbrb_upd_m_download})
               (10 {dialog_panel set_ok tbrb_upd_m_write})
               (11 {dialog_panel set_ok tbrb_upd_m_game})
               {dialog_panel set_ok tbrb_upd_m_off}}}})
   (SELECT_MSG
      {switch
         $component
         (yes.btn {if_else {'==' {printf tbrb update_act} 1} {$this tbrb_show} {ui pop_screen}})
         {ui pop_screen}})
   (BUTTON_DOWN_MSG {if_else {'==' $action kAction_Cancel} {ui pop_screen} kDataEmpty})}
{new
   BandScreen
   tbrb_notice_screen
   (panels dialog_panel)
   (focus dialog_panel)
   (helpbar ((confirm helpbar_confirm)))
   (back_to main_screen_2_popup)
   (enter {dialog_panel set_ok tbrb_restart_note})
   (SELECT_MSG {ui pop_screen [back_to]})}
{new
   BandScreen
   tbrb_capture_screen
   (panels dialog_panel)
   (focus dialog_panel)
   (message tbrb_capture_tbrb_map_green)
   (list_screen main_screen_4_popup)
   (enter
      {dialog_panel set_msg [message]}
      {script_task kTaskUISeconds (delay 0.1) (script {tbrb_capture_screen tbrb_poll})})
   (tbrb_poll
      {if_else
         {'==' {printf tbrb capture_poll} 0}
         {script_task kTaskUISeconds (delay 0.1) (script {tbrb_capture_screen tbrb_poll})}
         {do {main_panel tbrb_label_settings {[list_screen] get current}} {ui pop_screen}}})}
)DTA";

// The fourth level of the main menu's pop-ups (the Controls group's sub-menus), like the third.
constexpr std::string_view kFourthPopup = R"DTA(
{new
   AutoloadScreen
   main_screen_4_popup
   COMMON_MAIN_SCREEN
   (panels meta background_panel main_popup_bg_panel main_panel)
   (next main_screen_5_popup)
   (back main_screen_3_popup)}
)DTA";

// Fifth popup level for settings nested inside a group within Controls.
constexpr std::string_view kFifthPopup = R"DTA(
{new
   AutoloadScreen
   main_screen_5_popup
   COMMON_MAIN_SCREEN
   (panels meta background_panel main_popup_bg_panel main_panel)
   (next FALSE)
   (back main_screen_4_popup)}
)DTA";

// The per-player instrument settings opened from the band lobby (hold Minus, tbrb_input.cpp), over
// the lobby instead of through the main menu. The first screen shows the Instruments group;
// selecting a player goes to the second screen with that player's choices. They leave
// main_panel's last_main_screen alone: the game uses it to know which main menu screen to return
// to.
constexpr std::string_view kLobbyInstrumentsScreens = R"DTA(
{new AutoloadScreen tbrb_lobby_instruments_screen
   (panels main_popup_bg_panel main_panel)
   (focus main_panel)
   (current TBRB_LOBBY_INSTRUMENTS)
   (helpbar ((confirm helpbar_select) (cancel helpbar_back)))
   (last_focus FALSE)
   (next tbrb_lobby_instrument_screen)
   (enter
      {printf tbrb lobby 0}
      {main_panel setup_buttons [current]}
      {if_else [last_focus]
         {do ($btn {main_panel find_button [last_focus]}) {main_panel set_focus $btn} {$btn skip_to_focused}}
         {main_panel set_focus {{main_panel find buttons.set} get (objects 0)}}}
      {main_panel on_enter {$this get_header}}
      {{main_panel find enter.trg} trigger})
   (exit {{main_panel find exit.trg} trigger})
   (get_header {elem [current] 0})
   (SELECT_MSG {set [last_focus] {$component get text_token}}
      {if [next] {[next] set last_focus FALSE}} kDataEmpty)
   (BUTTON_DOWN_MSG
      {if_else {'==' $action kAction_Cancel}
         {do {play_instr_sfx $user button_back} {ui pop_screen} {printf tbrb lobby 1}}
         kDataEmpty})}
{new AutoloadScreen tbrb_lobby_instrument_screen
   (panels main_popup_bg_panel main_panel)
   (focus main_panel)
   (current ())
   (helpbar ((confirm helpbar_select) (cancel helpbar_back)))
   (last_focus FALSE)
   (next FALSE)
   (back tbrb_lobby_instruments_screen)
   (enter
      {main_panel setup_buttons [current]}
      {if_else [last_focus]
         {do ($btn {main_panel find_button [last_focus]}) {main_panel set_focus $btn} {$btn skip_to_focused}}
         {main_panel set_focus {{main_panel find buttons.set} get (objects 0)}}}
      {main_panel on_enter {$this get_header}}
      {{main_panel find enter.trg} trigger})
   (exit {{main_panel find exit.trg} trigger})
   (get_header {elem [current] 0})
   (SELECT_MSG {set [last_focus] {$component get text_token}}
      {if [next] {[next] set last_focus FALSE}} kDataEmpty)}
)DTA";

// The texts, per language file. Settings whose label shows the current value end in ": %s".
struct Text {
  const char* token;
  const char* eng;
  const char* fre;
  const char* deu;
  const char* esl;
  const char* ita;
};

const Text kTexts[] = {
    {"tbrb_settings", "SETTINGS", "RÉGLAGES", "EINSTELLUNGEN", "AJUSTES", "IMPOSTAZIONI"},
    {"tbrb_frame_rate", "Frame Rate: %s", "Fréquence : %s", "Bildrate: %s", "Fotogramas: %s",
     "Fotogrammi: %s"},
    {"tbrb_resolution", "3D Resolution: %s", "Résolution 3D : %s", "3D-Auflösung: %s",
     "Resolución 3D: %s", "Risoluzione 3D: %s"},
    {"tbrb_language", "Language: %s", "Langue : %s", "Sprache: %s", "Idioma: %s", "Lingua: %s"},
    {"tbrb_player_name", "Player Name", "Nom du joueur", "Spielername", "Nombre del jugador",
     "Nome del giocatore"},
    {"tbrb_volume", "Volume: %s", "Volume : %s", "Lautstärke: %s", "Volumen: %s", "Volume: %s"},
    {"tbrb_controls_menu", "Controls", "Commandes", "Steuerung", "Controles", "Comandi"},
    {"tbrb_player_instruments", "Instruments", "Instruments", "Instrumente", "Instrumentos",
     "Strumenti"},
    {"tbrb_controls", "Layout: %s", "Touches : %s", "Belegung: %s", "Botones: %s", "Tasti: %s"},
    {"tbrb_button_mapping", "Button Mapping", "Attribution des touches", "Tastenbelegung",
     "Asignar botones", "Assegna tasti"},
    {"tbrb_map_green", "Green: %s", "Vert : %s", "Grün: %s", "Verde: %s", "Verde: %s"},
    {"tbrb_map_red", "Red: %s", "Rouge : %s", "Rot: %s", "Rojo: %s", "Rosso: %s"},
    {"tbrb_map_yellow", "Yellow: %s", "Jaune : %s", "Gelb: %s", "Amarillo: %s", "Giallo: %s"},
    {"tbrb_map_blue", "Blue: %s", "Bleu : %s", "Blau: %s", "Azul: %s", "Blu: %s"},
    {"tbrb_map_orange", "Orange: %s", "Orange : %s", "Orange: %s", "Naranja: %s",
     "Arancione: %s"},
    {"tbrb_map_overdrive", "Overdrive: %s", "Transe : %s", "Overdrive: %s", "Overdrive: %s",
     "Overdrive: %s"},
    {"tbrb_rumble", "Vibration: %s", "Vibration : %s", "Vibration: %s", "Vibración: %s",
     "Vibrazione: %s"},
    {"tbrb_rumble_strength", "Vibration Strength: %s", "Intensité : %s", "Vibrationsstärke: %s",
     "Intensidad: %s", "Intensità: %s"},
    {"tbrb_rumble_20", "20%", "20 %", "20 %", "20 %", "20%"},
    {"tbrb_rumble_40", "40%", "40 %", "40 %", "40 %", "40%"},
    {"tbrb_rumble_60", "60%", "60 %", "60 %", "60 %", "60%"},
    {"tbrb_rumble_80", "80%", "80 %", "80 %", "80 %", "80%"},
    {"tbrb_rumble_100", "100%", "100 %", "100 %", "100 %", "100%"},
    {"tbrb_btn_zl", "ZL", "ZL", "ZL", "ZL", "ZL"},
    {"tbrb_btn_l", "L", "L", "L", "L", "L"},
    {"tbrb_btn_r", "R", "R", "R", "R", "R"},
    {"tbrb_btn_zr", "ZR", "ZR", "ZR", "ZR", "ZR"},
    {"tbrb_btn_a", "A", "A", "A", "A", "A"},
    {"tbrb_btn_b", "B", "B", "B", "B", "B"},
    {"tbrb_btn_x", "X", "X", "X", "X", "X"},
    {"tbrb_btn_y", "Y", "Y", "Y", "Y", "Y"},
    {"tbrb_btn_up", "D-Pad Up", "Croix haut", "Steuerkreuz oben", "Cruceta arriba", "Croce su"},
    {"tbrb_btn_down", "D-Pad Down", "Croix bas", "Steuerkreuz unten", "Cruceta abajo",
     "Croce giù"},
    {"tbrb_btn_left", "D-Pad Left", "Croix gauche", "Steuerkreuz links", "Cruceta izquierda",
     "Croce sinistra"},
    {"tbrb_btn_right", "D-Pad Right", "Croix droite", "Steuerkreuz rechts", "Cruceta derecha",
     "Croce destra"},
    {"tbrb_btn_plus", "Plus", "Plus", "Plus", "Más", "Più"},
    {"tbrb_btn_minus", "Minus", "Moins", "Minus", "Menos", "Meno"},
    {"tbrb_btn_lstick", "Left Stick", "Stick gauche", "Linker Stick", "Stick izquierdo",
     "Levetta sinistra"},
    {"tbrb_btn_rstick", "Right Stick", "Stick droit", "Rechter Stick", "Stick derecho",
     "Levetta destra"},
    {"tbrb_btn_none", "None", "Aucune", "Keine", "Ninguno", "Nessuno"},
    {"tbrb_capture_tbrb_map_green",
     "Press the button you want for the green fret, or + to keep the current one.",
     "Appuie sur la touche voulue pour la touche verte, ou sur + pour garder l'actuelle.",
     "Drücke die Taste, die du für Grün möchtest, oder +, um die aktuelle zu behalten.",
     "Pulsa el botón que quieras para el traste verde, o + para mantener el actual.",
     "Premi il pulsante che vuoi per il tasto verde, o + per tenere quello attuale."},
    {"tbrb_capture_tbrb_map_red",
     "Press the button you want for the red fret, or + to keep the current one.",
     "Appuie sur la touche voulue pour la touche rouge, ou sur + pour garder l'actuelle.",
     "Drücke die Taste, die du für Rot möchtest, oder +, um die aktuelle zu behalten.",
     "Pulsa el botón que quieras para el traste rojo, o + para mantener el actual.",
     "Premi il pulsante che vuoi per il tasto rosso, o + per tenere quello attuale."},
    {"tbrb_capture_tbrb_map_yellow",
     "Press the button you want for the yellow fret, or + to keep the current one.",
     "Appuie sur la touche voulue pour la touche jaune, ou sur + pour garder l'actuelle.",
     "Drücke die Taste, die du für Gelb möchtest, oder +, um die aktuelle zu behalten.",
     "Pulsa el botón que quieras para el traste amarillo, o + para mantener el actual.",
     "Premi il pulsante che vuoi per il tasto giallo, o + per tenere quello attuale."},
    {"tbrb_capture_tbrb_map_blue",
     "Press the button you want for the blue fret, or + to keep the current one.",
     "Appuie sur la touche voulue pour la touche bleue, ou sur + pour garder l'actuelle.",
     "Drücke die Taste, die du für Blau möchtest, oder +, um die aktuelle zu behalten.",
     "Pulsa el botón que quieras para el traste azul, o + para mantener el actual.",
     "Premi il pulsante che vuoi per il tasto blu, o + per tenere quello attuale."},
    {"tbrb_capture_tbrb_map_orange",
     "Press the button you want for the orange fret, or + to keep the current one.",
     "Appuie sur la touche voulue pour la touche orange, ou sur + pour garder l'actuelle.",
     "Drücke die Taste, die du für Orange möchtest, oder +, um die aktuelle zu behalten.",
     "Pulsa el botón que quieras para el traste naranja, o + para mantener el actual.",
     "Premi il pulsante che vuoi per il tasto arancione, o + per tenere quello attuale."},
    {"tbrb_capture_tbrb_map_overdrive",
     "Press the button you want for Overdrive (Minus always works too), or + to keep the "
     "current one.",
     "Appuie sur la touche voulue pour la Transe (Moins marche toujours aussi), ou sur + pour "
     "garder l'actuelle.",
     "Drücke die Taste, die du für den Overdrive möchtest (Minus geht immer auch), oder +, um "
     "die aktuelle zu behalten.",
     "Pulsa el botón que quieras para el Overdrive (Menos también funciona siempre), o + para "
     "mantener el actual.",
     "Premi il pulsante che vuoi per l'Overdrive (anche Meno funziona sempre), o + per tenere "
     "quello attuale."},
    {"tbrb_strum", "Auto Strum: %s", "Grattage auto : %s", "Auto-Anschlag: %s",
     "Rasgueo automático: %s", "Pennata automatica: %s"},
    {"tbrb_brightness", "Brightness: %s", "Luminosité : %s", "Helligkeit: %s", "Brillo: %s",
     "Luminosità: %s"},
    {"tbrb_fps_auto", "Auto", "Auto", "Auto", "Auto", "Auto"},
    {"tbrb_fps_30", "30 FPS", "30 i/s", "30 FPS", "30 FPS", "30 FPS"},
    {"tbrb_fps_60", "60 FPS", "60 i/s", "60 FPS", "60 FPS", "60 FPS"},
    {"tbrb_res_dynamic", "Dynamic", "Dynamique", "Dynamisch", "Dinámica", "Dinamica"},
    {"tbrb_res_100", "100%", "100 %", "100 %", "100 %", "100%"},
    {"tbrb_res_85", "85%", "85 %", "85 %", "85 %", "85%"},
    {"tbrb_res_75", "75%", "75 %", "75 %", "75 %", "75%"},
    {"tbrb_res_60", "60%", "60 %", "60 %", "60 %", "60%"},
    {"tbrb_lang_auto", "Auto (System)", "Auto (système)", "Auto (System)", "Auto (sistema)",
     "Auto (sistema)"},
    {"tbrb_lang_english", "English", "English", "English", "English", "English"},
    {"tbrb_lang_french", "Français", "Français", "Français", "Français", "Français"},
    {"tbrb_lang_german", "Deutsch", "Deutsch", "Deutsch", "Deutsch", "Deutsch"},
    {"tbrb_lang_spanish", "Español", "Español", "Español", "Español", "Español"},
    {"tbrb_lang_italian", "Italiano", "Italiano", "Italiano", "Italiano", "Italiano"},
    {"tbrb_name_profile", "Switch Profile Name", "Nom du profil Switch", "Name des Switch-Profils",
     "Nombre del perfil de Switch", "Nome del profilo Switch"},
    {"tbrb_name_enter", "Enter a Name", "Saisir un nom", "Namen eingeben", "Escribir un nombre",
     "Inserisci un nome"},
    {"tbrb_ctl_triggers", "Triggers", "Gâchettes", "Schultertasten", "Gatillos", "Grilletti"},
    {"tbrb_ctl_original", "Xbox", "Xbox", "Xbox", "Xbox", "Xbox"},
    {"tbrb_ctl_custom", "Custom", "Personnalisées", "Eigene", "Personalizados", "Personalizzati"},
    {"tbrb_on", "On", "Oui", "An", "Sí", "Sì"},
    {"tbrb_off", "Off", "Non", "Aus", "No", "No"},
    {"tbrb_bright_high", "High", "Élevée", "Hoch", "Alto", "Alta"},
    {"tbrb_bright_normal", "Normal", "Normale", "Normal", "Normal", "Normale"},
    {"tbrb_bright_low", "Low", "Faible", "Niedrig", "Bajo", "Bassa"},
    {"tbrb_vol_100", "100%", "100 %", "100 %", "100 %", "100%"},
    {"tbrb_vol_85", "85%", "85 %", "85 %", "85 %", "85%"},
    {"tbrb_vol_70", "70%", "70 %", "70 %", "70 %", "70%"},
    {"tbrb_vol_55", "55%", "55 %", "55 %", "55 %", "55%"},
    {"tbrb_vol_40", "40%", "40 %", "40 %", "40 %", "40%"},
    {"tbrb_vol_25", "25%", "25 %", "25 %", "25 %", "25%"},
    {"tbrb_vol_10", "10%", "10 %", "10 %", "10 %", "10%"},
    {"tbrb_system_menu", "System", "Système", "System", "Sistema", "Sistema"},
    {"tbrb_instrument_player_1", "Player 1: %s", "Joueur 1 : %s", "Spieler 1: %s", "Jugador 1: %s",
     "Giocatore 1: %s"},
    {"tbrb_instrument_player_2", "Player 2: %s", "Joueur 2 : %s", "Spieler 2: %s", "Jugador 2: %s",
     "Giocatore 2: %s"},
    {"tbrb_instrument_player_3", "Player 3: %s", "Joueur 3 : %s", "Spieler 3: %s", "Jugador 3: %s",
     "Giocatore 3: %s"},
    {"tbrb_instrument_player_4", "Player 4: %s", "Joueur 4 : %s", "Spieler 4: %s", "Jugador 4: %s",
     "Giocatore 4: %s"},
    {"tbrb_inst_guitar", "Guitar", "Guitare", "Gitarre", "Guitarra", "Chitarra"},
    {"tbrb_inst_bass", "Bass", "Basse", "Bass", "Bajo", "Basso"},
    {"tbrb_inst_drums", "Drums", "Batterie", "Schlagzeug", "Batería", "Batteria"},
    {"tbrb_inst_vocals", "Vocals", "Chant", "Gesang", "Voz", "Voce"},
    {"tbrb_theater", "THEATER MODE", "MODE CINÉMA", "KINOMODUS", "MODO CINE", "MODALITÀ CINEMA"},
    {"tbrb_mic", "Microphone: %s", "Micro : %s", "Mikrofon: %s", "Micrófono: %s", "Microfono: %s"},
    {"tbrb_theater_sfx", "Gameplay Sounds: %s", "Sons du jeu : %s", "Spielgeräusche: %s",
     "Sonidos del juego: %s", "Suoni di gioco: %s"},
    {"tbrb_theater_crowd", "Crowd Sounds: %s", "Bruits du public : %s", "Publikum: %s",
     "Sonido del público: %s", "Suoni del pubblico: %s"},
    {"tbrb_theater_awake", "Keep Screen On: %s", "Écran toujours allumé : %s",
     "Bildschirm bleibt an: %s", "Pantalla siempre encendida: %s", "Schermo sempre acceso: %s"},
    {"tbrb_theater_menu", "Theater Mode", "Mode cinéma", "Kinomodus", "Modo Cine",
     "Modalità cinema"},
    {"tbrb_performance_menu", "Performance", "Performances", "Leistung", "Rendimiento",
     "Prestazioni"},
    {"tbrb_menu_back", "B Goes Back: %s", "B pour revenir : %s", "B für Zurück: %s",
     "B para volver: %s", "B per tornare: %s"},
    {"tbrb_strum_smart", "Smart", "Intelligent", "Intelligent", "Inteligente", "Intelligente"},
    {"tbrb_strum_simple", "Simple", "Simple", "Einfach", "Simple", "Semplice"},
    {"tbrb_mic_auto", "Headset/USB", "Casque/USB", "Headset/USB", "Auriculares/USB", "Cuffie/USB"},
    {"tbrb_drum_layout", "Drums Layout: %s", "Touches batterie : %s", "Schlagzeug-Belegung: %s",
     "Botones de batería: %s", "Tasti batteria: %s"},
    {"tbrb_inst_wii_guitar", "Wii Guitar", "Guitare Wii", "Wii-Gitarre", "Guitarra de Wii",
     "Chitarra Wii"},
    {"tbrb_inst_wii_bass", "Wii Guitar (Bass)", "Guitare Wii (basse)", "Wii-Gitarre (Bass)",
     "Guitarra de Wii (bajo)", "Chitarra Wii (basso)"},
    {"tbrb_inst_wii_drums", "Wii Drums", "Batterie Wii", "Wii-Schlagzeug", "Batería de Wii",
     "Batteria Wii"},
    {"tbrb_dlc_official", "Official Only", "Officiels seulement", "Nur offizielle",
     "Solo oficial", "Solo ufficiali"},
    {"tbrb_dlc_custom", "Custom Songs Only", "Chansons perso seulement", "Nur eigene Songs",
     "Solo personalizadas", "Solo personalizzati"},
    {"tbrb_drum_face", "Letters", "Lettres", "Buchstaben", "Letras", "Lettere"},
    {"tbrb_discord", "Discord Status: %s", "Statut Discord : %s", "Discord-Status: %s",
     "Estado en Discord: %s", "Stato su Discord: %s"},
    {"tbrb_dlc", "Downloadable Content: %s", "Contenu téléchargeable : %s", "Zusatzinhalte: %s",
     "Contenido descargable: %s", "Contenuti scaricabili: %s"},
    {"tbrb_cpu_cores", "CPU Cores: %s", "Cœurs CPU : %s", "CPU-Kerne: %s", "Núcleos de CPU: %s",
     "Core CPU: %s"},
    {"tbrb_cores_4", "4", "4", "4", "4", "4"},
    {"tbrb_cores_3", "3", "3", "3", "3", "3"},
    {"tbrb_picture_menu", "Picture", "Image", "Bild", "Imagen", "Immagine"},
    {"tbrb_sound_menu", "Sound", "Son", "Ton", "Sonido", "Audio"},
    {"tbrb_saturation", "Color: %s", "Couleurs : %s", "Farben: %s", "Color: %s", "Colore: %s"},
    {"tbrb_sat_natural", "Natural", "Naturelles", "Natürlich", "Natural", "Naturale"},
    {"tbrb_sat_vivid", "Vivid", "Vives", "Kräftig", "Vivo", "Vivace"},
    {"tbrb_sat_strong", "Very Vivid", "Très vives", "Sehr kräftig", "Muy vivo", "Molto vivace"},
    {"tbrb_sharpness", "Sharpness: %s", "Netteté : %s", "Schärfe: %s", "Nitidez: %s",
     "Nitidezza: %s"},
    {"tbrb_sharp_low", "Low", "Faible", "Niedrig", "Baja", "Bassa"},
    {"tbrb_sharp_medium", "Medium", "Moyenne", "Mittel", "Media", "Media"},
    {"tbrb_sharp_high", "High", "Élevée", "Hoch", "Alta", "Alta"},
    {"tbrb_prompts", "Button Prompts: %s", "Boutons affichés : %s", "Tastensymbole: %s",
     "Botones en pantalla: %s", "Tasti a schermo: %s"},
    {"tbrb_prompts_switch", "Switch", "Switch", "Switch", "Switch", "Switch"},
    {"tbrb_prompts_xbox", "Xbox 360", "Xbox 360", "Xbox 360", "Xbox 360", "Xbox 360"},
    {"tbrb_whammy", "Whammy Bar: %s", "Vibrato : %s", "Tremolo: %s", "Barra de vibrato: %s",
     "Leva del tremolo: %s"},
    {"tbrb_whammy_right", "Right Stick", "Stick droit", "Rechter Stick", "Stick derecho",
     "Levetta destra"},
    {"tbrb_whammy_left", "Left Stick", "Stick gauche", "Linker Stick", "Stick izquierdo",
     "Levetta sinistra"},
    {"tbrb_discord_icon", "Discord Picture: %s", "Image Discord : %s", "Discord-Bild: %s",
     "Imagen de Discord: %s", "Immagine Discord: %s"},
    {"tbrb_icon_sunburst", "Sunburst", "Sunburst", "Sunburst", "Sunburst", "Sunburst"},
    {"tbrb_icon_flower", "Flower", "Flower", "Flower", "Flower", "Flower"},
    {"tbrb_icon_none", "None", "Aucune", "Keines", "Ninguna", "Nessuna"},
    {"tbrb_update", "Updates: %s", "Mises à jour : %s", "Updates: %s", "Actualizaciones: %s",
     "Aggiornamenti: %s"},
    {"tbrb_update_check", "Automatic Updates: %s", "Mises à jour auto : %s",
     "Auto-Updates: %s", "Buscar al iniciar: %s", "Controllo all'avvio: %s"},
    {"tbrb_upd_w_off", "Not available", "Indisponibles", "Nicht verfügbar", "No disponibles",
     "Non disponibili"},
    {"tbrb_upd_w_idle", "Check now", "Vérifier", "Jetzt suchen", "Buscar ahora", "Controlla ora"},
    {"tbrb_upd_w_checking", "Checking...", "Vérification...", "Suche...", "Buscando...",
     "Controllo..."},
    {"tbrb_upd_w_latest", "Up to date", "À jour", "Aktuell", "Al día", "Aggiornato"},
    {"tbrb_upd_w_available", "New version!", "Nouvelle version !", "Neue Version!",
     "¡Nueva versión!", "Nuova versione!"},
    {"tbrb_upd_w_downloading", "Downloading...", "Téléchargement...", "Lädt...", "Descargando...",
     "Download..."},
    {"tbrb_upd_w_installed", "Reopen to play it", "Rouvrir le jeu", "Neu öffnen",
     "Ábrelo de nuevo", "Riapri il gioco"},
    {"tbrb_upd_w_failed", "Try again", "Réessayer", "Erneut versuchen", "Reintentar", "Riprova"},
    {"tbrb_upd_m_off",
     "Updates from inside the game need Pepperland NX started from its .nro in the Homebrew Menu.",
     "Les mises à jour depuis le jeu demandent de lancer Pepperland NX depuis son .nro dans le "
     "Homebrew Menu.",
     "Updates aus dem Spiel heraus brauchen Pepperland NX, gestartet aus seiner .nro im Homebrew "
     "Menu.",
     "Para actualizar desde el juego, Pepperland NX debe abrirse desde su .nro en el Homebrew Menu.",
     "Per aggiornare dal gioco, Pepperland NX va avviato dal suo .nro nell'Homebrew Menu."},
    {"tbrb_upd_m_checking", "Looking for a new version of Pepperland NX on GitHub...",
     "Recherche d'une nouvelle version de Pepperland NX sur GitHub...",
     "Suche nach einer neuen Version von Pepperland NX auf GitHub...",
     "Buscando una versión nueva de Pepperland NX en GitHub...",
     "Ricerca di una nuova versione di Pepperland NX su GitHub..."},
    {"tbrb_upd_m_latest", "Pepperland NX %d.%d.%d is the newest version.",
     "Pepperland NX %d.%d.%d est la version la plus récente.",
     "Pepperland NX %d.%d.%d ist die neueste Version.",
     "Pepperland NX %d.%d.%d es la versión más reciente.",
     "Pepperland NX %d.%d.%d è la versione più recente."},
    {"tbrb_upd_m_available",
     "Pepperland NX %d.%d.%d is out! Download it from GitHub and install it now? Your saves and "
     "settings stay.",
     "Pepperland NX %d.%d.%d est sortie ! La télécharger depuis GitHub et l'installer maintenant ? "
     "Vos sauvegardes et réglages sont conservés.",
     "Pepperland NX %d.%d.%d ist da! Jetzt von GitHub laden und installieren? Spielstände und "
     "Einstellungen bleiben erhalten.",
     "¡Ya salió Pepperland NX %d.%d.%d! ¿La descargas de GitHub y la instalas ahora? Tus partidas y "
     "ajustes se conservan.",
     "È uscito Pepperland NX %d.%d.%d! Scaricarlo da GitHub e installarlo ora? I salvataggi e le "
     "impostazioni restano."},
    {"tbrb_upd_m_downloading",
     "Downloading Pepperland NX %d.%d.%d from GitHub and unlocking it with your game: %d%%",
     "Téléchargement de Pepperland NX %d.%d.%d depuis GitHub et déverrouillage avec votre jeu : "
     "%d %%",
     "Pepperland NX %d.%d.%d wird von GitHub geladen und mit deinem Spiel entsperrt: %d %%",
     "Descargando Pepperland NX %d.%d.%d de GitHub y desbloqueándolo con tu juego: %d %%",
     "Download di Pepperland NX %d.%d.%d da GitHub e sblocco con il tuo gioco: %d%%"},
    {"tbrb_upd_m_installed",
     "Pepperland NX %d.%d.%d is installed. Close the game now, then open it again from the Homebrew "
     "Menu to play it? Anything you haven't saved is lost.",
     "Pepperland NX %d.%d.%d est installée. Fermer le jeu maintenant, puis le rouvrir depuis le "
     "Homebrew Menu pour y jouer ? Ce qui n'est pas sauvegardé sera perdu.",
     "Pepperland NX %d.%d.%d ist installiert. Spiel jetzt schließen und danach im Homebrew Menu neu "
     "öffnen? Nicht Gespeichertes geht verloren.",
     "Pepperland NX %d.%d.%d está instalada. ¿Cerrar el juego ahora y volver a abrirlo desde el "
     "Homebrew Menu para jugarla? Lo que no hayas guardado se pierde.",
     "Pepperland NX %d.%d.%d è installato. Chiudere il gioco ora e riaprirlo dall'Homebrew Menu per "
     "giocarci? Ciò che non hai salvato va perso."},
    {"tbrb_upd_m_offline", "The Switch isn't connected to the internet.",
     "La Switch n'est pas connectée à Internet.", "Die Switch ist nicht mit dem Internet verbunden.",
     "La Switch no está conectada a internet.", "La Switch non è connessa a Internet."},
    {"tbrb_upd_m_github", "GitHub could not be reached. Try again in a while.",
     "Impossible de joindre GitHub. Réessayez plus tard.",
     "GitHub ist nicht erreichbar. Versuche es später noch einmal.",
     "No se pudo conectar con GitHub. Inténtalo de nuevo más tarde.",
     "Impossibile raggiungere GitHub. Riprova più tardi."},
    {"tbrb_upd_m_download", "The download stopped before the end. Nothing was changed: try again.",
     "Le téléchargement s'est arrêté avant la fin. Rien n'a changé : réessayez.",
     "Der Download brach vor dem Ende ab. Nichts wurde geändert: versuche es erneut.",
     "La descarga se cortó antes de terminar. No se cambió nada: inténtalo de nuevo.",
     "Il download si è interrotto prima della fine. Non è cambiato nulla: riprova."},
    {"tbrb_upd_m_write",
     "The new version could not be written to the SD card (is it full?). Nothing was changed.",
     "La nouvelle version n'a pas pu être écrite sur la carte SD (est-elle pleine ?). Rien n'a "
     "changé.",
     "Die neue Version konnte nicht auf die SD-Karte geschrieben werden (ist sie voll?). Nichts "
     "wurde geändert.",
     "No se pudo escribir la nueva versión en la tarjeta SD (¿está llena?). No se cambió nada.",
     "Impossibile scrivere la nuova versione sulla scheda SD (è piena?). Non è cambiato nulla."},
    {"tbrb_upd_m_game",
     "Your game's default.xex could not be read, so the new version can't be unlocked.",
     "Le default.xex de votre jeu n'a pas pu être lu : la nouvelle version ne peut pas être "
     "déverrouillée.",
     "Die default.xex deines Spiels konnte nicht gelesen werden, daher lässt sich die neue Version "
     "nicht entsperren.",
     "No se pudo leer el default.xex de tu juego, así que la nueva versión no se puede desbloquear.",
     "Impossibile leggere il default.xex del tuo gioco: la nuova versione non può essere sbloccata."},
    {"tbrb_restart_note", "This change takes effect the next time you start the game.",
     "Ce changement prendra effet au prochain démarrage du jeu.",
     "Diese Änderung wird beim nächsten Start des Spiels wirksam.",
     "Este cambio se aplicará la próxima vez que inicies el juego.",
     "Questa modifica avrà effetto al prossimo avvio del gioco."},
};

constexpr const char* kLocales[] = {"eng", "fre", "deu", "esl", "ita"};

// The settings sub-tree for the main menu list.
hx::Node MenuEntry(const Setting& s) {
  if (s.button || s.action) return hx::Node::Sym(s.token);
  hx::Node node = hx::Node::Arr(hx::kArray, {hx::Node::Sym(s.token)});
  for (const char* c : s.choices) node.items.push_back(hx::Node::Sym(c));
  for (const Setting& item : s.items) node.items.push_back(MenuEntry(item));
  return node;
}

hx::Node SettingsMenuNode() {
  hx::Node popup = hx::Node::Arr(hx::kArray, {hx::Node::Sym("tbrb_settings"),
                                             hx::Node::Sym("popup")});
  hx::Node node = hx::Node::Arr(hx::kArray, {popup});
  for (const Setting& s : Settings()) node.items.push_back(MenuEntry(s));
  return node;
}

// The command {new TYPE NAME ...} at the top of a script, by name.
hx::Node* FindNew(hx::Node& root, std::string_view name) {
  for (hx::Node& n : root.items) {
    if (n.type == hx::kCommand && n.items.size() > 2 && n.items[0].IsSym("new") &&
        n.items[2].IsSym(name)) {
      return &n;
    }
  }
  return nullptr;
}

// A handler array (NAME ...) of an object.
hx::Node* FindHandler(hx::Node& object, std::string_view name) {
  for (hx::Node& n : object.items) {
    if (n.type == hx::kArray && n.Heads(name)) return &n;
  }
  return nullptr;
}

// The first {switch ...} command in a handler (depth first).
hx::Node* FindSwitch(hx::Node& handler) {
  for (hx::Node& n : handler.items) {
    if (n.type == hx::kCommand && !n.items.empty() && n.items[0].IsSym("switch")) return &n;
    if (hx::IsArrayType(n.type)) {
      if (hx::Node* found = FindSwitch(n)) return found;
    }
  }
  return nullptr;
}

// The first command {HEAD SECOND ...} anywhere under `n` (depth first); an empty SECOND matches
// any.
hx::Node* FindCommand(hx::Node& n, std::string_view head, std::string_view second) {
  if (!hx::IsArrayType(n.type)) return nullptr;
  if (n.type == hx::kCommand && !n.items.empty() && n.items[0].IsSym(head) &&
      (second.empty() || (n.items.size() > 1 && n.items[1].IsSym(second)))) {
    return &n;
  }
  for (hx::Node& c : n.items) {
    if (hx::Node* found = FindCommand(c, head, second)) return found;
  }
  return nullptr;
}

// Script text in the game's syntax, parsed. Its lines are numbered from 9000, so the game's
// messages about a line the port added stand out.
bool Parse(std::string_view text, hx::Node* out, std::string* error) {
  return hx::ParseDta(text, out, error, 9000);
}

bool PatchMainMenu(hx::Node& root, std::string* error) {
  if (!CheckSettingsTree(error)) return false;
  if (root.items.empty() || !root.items[0].Heads("proj9_menu")) {
    *error = "main_menu: no proj9_menu";
    return false;
  }
  hx::Node& menu = root.items[0];
  for (const hx::Node& n : menu.items) {
    if (n.type == hx::kArray && !n.items.empty() && n.items[0].Heads("tbrb_settings")) {
      *error = "main_menu: already has the settings";
      return false;
    }
  }
  for (size_t k = 1; k < menu.items.size(); ++k) {
    const hx::Node& n = menu.items[k];
    if (n.type == hx::kArray && !n.items.empty() && n.items[0].type == hx::kArray &&
        n.items[0].Heads("options")) {
      menu.items.insert(menu.items.begin() + k + 1, SettingsMenuNode());
      return true;
    }
  }
  *error = "main_menu: no options popup";
  return false;
}

bool PatchMainScript(hx::Node& root, std::string* error) {
  hx::Node* panel = FindNew(root, "main_panel");
  if (!panel) {
    *error = "main.dta: no main_panel";
    return false;
  }
  hx::Node* on_select = FindHandler(*panel, "on_select");
  hx::Node* on_enter = FindHandler(*panel, "on_enter");
  hx::Node* select_switch = on_select ? FindSwitch(*on_select) : nullptr;
  hx::Node* enter_switch = on_enter ? FindSwitch(*on_enter) : nullptr;
  if (!select_switch || !enter_switch) {
    *error = "main.dta: no on_select/on_enter switch";
    return false;
  }
  if (FindHandler(*panel, "tbrb_select")) {
    *error = "main.dta: already patched";
    return false;
  }

  // on_select: every choice goes to tbrb_select, every button row to tbrb_capture. on_enter: the
  // lists (Settings and its groups) get their labels, a setting's choices the cursor on the
  // current one.
  hx::Node choices = hx::Node::Arr(hx::kArray);
  hx::Node buttons = hx::Node::Arr(hx::kArray);
  hx::Node actions = hx::Node::Arr(hx::kArray);
  hx::Node lists = hx::Node::Arr(hx::kArray, {hx::Node::Sym("tbrb_settings")});
  hx::Node settings = hx::Node::Arr(hx::kArray);
  std::string capture_messages;
  std::set<std::string> seen;
  Walk(Settings(), [&](const Setting& s) {
    if (s.action) {
      actions.items.push_back(hx::Node::Sym(s.token));
    } else if (s.button) {
      buttons.items.push_back(hx::Node::Sym(s.token));
      capture_messages += std::string(" (") + s.token + " tbrb_capture_" + s.token + ")";
    } else if (!s.items.empty()) {
      lists.items.push_back(hx::Node::Sym(s.token));
    } else {
      settings.items.push_back(hx::Node::Sym(s.token));
      for (const char* c : s.choices) {
        if (seen.insert(c).second) choices.items.push_back(hx::Node::Sym(c));
      }
    }
  });
  hx::Node cases;
  std::string cases_error;
  if (!Parse(R"DTA(
      (CHOICES {$this tbrb_select $name})
      (BUTTONS {$this tbrb_capture $name})
      (LISTS {$this tbrb_label_settings {{ui current_screen} get current}})
      (SETTINGS {$this tbrb_focus_current $name})
      (ACTIONS {$this tbrb_update_open})
  )DTA", &cases, &cases_error)) {
    *error = "main.dta cases: " + cases_error;
    return false;
  }
  cases.items[0].items[0] = choices;
  cases.items[1].items[0] = buttons;
  cases.items[2].items[0] = lists;
  cases.items[3].items[0] = settings;
  cases.items[4].items[0] = actions;
  select_switch->items.push_back(cases.items[0]);
  select_switch->items.push_back(cases.items[1]);
  select_switch->items.push_back(cases.items[4]);
  enter_switch->items.push_back(cases.items[2]);
  enter_switch->items.push_back(cases.items[3]);

  // The handlers.
  std::string handler_text(kPanelHandlers);
  const size_t at = handler_text.find("CAPTURE_MESSAGES");
  handler_text.replace(at, std::string_view("CAPTURE_MESSAGES").size(), capture_messages);
  hx::Node handlers;
  std::string e;
  if (!Parse(handler_text, &handlers, &e)) {
    *error = "main.dta handlers: " + e;
    return false;
  }
  for (hx::Node& h : handlers.items) panel->items.push_back(std::move(h));

  // The main menu says once when the check at start found a newer version.
  hx::Node* panel_enter = FindHandler(*panel, "enter");
  hx::Node notice_call;
  if (!panel_enter ||
      !Parse("{script_task kTaskUISeconds (delay 1.5) (script {main_panel tbrb_update_notice})}",
             &notice_call, &e)) {
    *error = "main.dta: no main_panel enter";
    return false;
  }
  panel_enter->items.push_back(std::move(notice_call.items[0]));

  // The band lobby's instrument shortcut shows main_panel over the lobby: skip its enter (it
  // clears the session and resets the mode) while that overlay is up.
  panel->items.push_back(hx::Node::Arr(
      hx::kArray, {hx::Node::Sym("tbrb_lobby_overlay"), hx::Node::Sym("FALSE")}));
  hx::Node guard;
  if (!Parse("{if_else [tbrb_lobby_overlay] kDataEmpty {do}}", &guard, &e)) return false;
  for (size_t k = 1; k < panel_enter->items.size(); ++k) {
    guard.items[0].items[3].items.push_back(std::move(panel_enter->items[k]));
  }
  panel_enter->items.resize(1);
  panel_enter->items.push_back(std::move(guard.items[0]));

  // Fourth and fifth pop-up levels for Controls and its per-player instrument settings.
  hx::Node* third = FindNew(root, "main_screen_3_popup");
  hx::Node* third_next = third ? FindHandler(*third, "next") : nullptr;
  if (!third_next || third_next->items.size() != 2 || !third_next->items[1].IsSym("FALSE") ||
      FindNew(root, "main_screen_4_popup") || FindNew(root, "main_screen_5_popup")) {
    *error = "main.dta: main_screen_3_popup is not the last pop-up";
    return false;
  }
  third_next->items[1] = hx::Node::Sym("main_screen_4_popup");
  hx::Node fourth, fifth;
  if (!Parse(kFourthPopup, &fourth, &e) || !Parse(kFifthPopup, &fifth, &e)) {
    *error = "main.dta fourth/fifth pop-up: " + e;
    return false;
  }
  for (size_t k = 0; k < root.items.size(); ++k) {
    if (&root.items[k] == third) {
      root.items.insert(root.items.begin() + k + 1, std::move(fourth.items[0]));
      root.items.insert(root.items.begin() + k + 2, std::move(fifth.items[0]));
      break;
    }
  }

  // The Options art behind the Settings popup.
  hx::Node* bg = FindNew(root, "main_popup_bg_panel");
  hx::Node* art = bg ? FindCommand(*bg, "options_art.grp", "set_showing") : nullptr;
  if (!art || art->items.size() != 3) {
    *error = "main.dta: no options_art.grp set_showing";
    return false;
  }
  hx::Node either;
  if (!Parse("{'||' X {'==' [screen] tbrb_settings}}", &either, &e)) {
    *error = "main.dta art: " + e;
    return false;
  }
  either.items[0].items[1] = art->items[2];
  art->items[2] = either.items[0];

  // The notice screen.
  hx::Node notice;
  if (!Parse(kNoticeScreen, &notice, &e)) {
    *error = "main.dta notice: " + e;
    return false;
  }
  for (hx::Node& n : notice.items) root.items.push_back(std::move(n));

  // The band lobby's shortcut to the per-player instruments (ui/matchmaking/matchmaking.dta).
  const Setting* instruments = FindSetting("tbrb_player_instruments");
  if (!instruments || instruments->items.empty()) {
    *error = "main.dta: no per-player instrument settings";
    return false;
  }
  hx::Node lobby;
  if (!Parse(kLobbyInstrumentsScreens, &lobby, &e)) return false;
  std::function<void(hx::Node&)> replace = [&](hx::Node& n) {
    if (n.IsSym("TBRB_LOBBY_INSTRUMENTS")) n = MenuEntry(*instruments);
    else for (hx::Node& c : n.items) replace(c);
  };
  for (hx::Node& n : lobby.items) {
    replace(n);
    root.items.push_back(std::move(n));
  }
  return true;
}

// The band lobby's shortcut to the per-player instruments: a held Minus becomes the button the
// lobby's script opens them on (X/ShellOption for gamepads and guitars, LB/Option for drums);
// Cancel comes back to the lobby. A short Minus stays the game's No Fail toggle.
bool PatchLobbyShortcut(hx::Node& root, std::string* error) {
  hx::Node* screen = FindNew(root, "matchmaking_screen");
  hx::Node* down = screen ? FindHandler(*screen, "BUTTON_DOWN_MSG") : nullptr;
  if (!down || down->items.size() != 3 || !down->items[1].Heads("play_instr_sfx") ||
      !down->items[2].IsSym("TRUE")) {
    *error = "matchmaking.dta: unexpected matchmaking_screen BUTTON_DOWN_MSG";
    return false;
  }
  hx::Node* enter = FindHandler(*screen, "enter");
  hx::Node* exit = FindHandler(*screen, "exit");
  if (!enter || !exit) {
    *error = "matchmaking.dta: no matchmaking_screen enter/exit";
    return false;
  }
  hx::Node lobby;
  if (!Parse("{printf tbrb lobby 1} {printf tbrb lobby 0}", &lobby, error)) return false;
  enter->items.push_back(std::move(lobby.items[0]));
  exit->items.push_back(std::move(lobby.items[1]));

  hx::Node replacement;
  if (!Parse(R"DTA(
(BUTTON_DOWN_MSG
  {if_else
    {'||' {'==' $action kAction_ShellOption}
      {'&&' {'==' $action kAction_Option}
        {'==' {$user connected_controller_type} kControllerDrum}}}
    {unless {ui in_transition}
      {do
        {play_instr_sfx $user button_select}
        {main_popup_bg_panel set screen tbrb_settings}
        {main_panel set tbrb_lobby_overlay TRUE}
        {main_panel set dyn_file "main_popup.milo"}
        {ui push_screen tbrb_lobby_instruments_screen}}}
    {play_instr_sfx $user button_error}}
  TRUE)
)DTA", &replacement, error)) return false;
  *down = std::move(replacement.items[0]);
  hx::Node restore;
  if (!Parse(R"DTA(
(TRANSITION_COMPLETE_MSG
  {if {main_panel get tbrb_lobby_overlay}
    {do {main_panel set tbrb_lobby_overlay FALSE} {main_panel set dyn_file "main.milo"}}})
)DTA", &restore, error)) return false;
  screen->items.push_back(std::move(restore.items[0]));
  return true;
}



// --- HD Rumble's events ---------------------------------------------------------------------------

// The game's script calls the port when a note is judged (tbrb_rumble.cpp): a hit, from the fret
// smasher at the bottom of the track that lights up for it (one per fret of a chord, and for the
// drums' pads and cymbals), and a miss (a wrong fret or a strum with no note), from the player's
// own miss handler, which knows the player's controller.
//   ui/track/gen/gem_smasher.dta: (hit ...), (hit_bonus ...), (hit_drum ...), (hit_cymbal ...),
//     (finger_tap ...), (finger_tap_bonus ...) get {printf tbrb rumble hit} first
//   config/gen/player.dta: (miss ($user $slot) ...) gets {printf tbrb rumble miss {$user get_pad_num}}
bool RumbleSmasher(hx::Node& root, std::string* error) {
  static const char* const kHits[] = {"hit",        "hit_bonus",  "hit_drum",
                                      "hit_cymbal", "finger_tap", "finger_tap_bonus"};
  hx::Node call;
  if (!Parse("{printf tbrb rumble hit}", &call, error)) return false;
  int done = 0;
  std::function<void(hx::Node&)> walk = [&](hx::Node& n) {
    if (!hx::IsArrayType(n.type)) return;
    if (n.type == hx::kArray && n.items.size() >= 2 && n.items[0].type == hx::kSymbol &&
        n.items[1].type == hx::kCommand) {
      for (const char* h : kHits) {
        if (n.items[0].IsSym(h)) {
          n.items.insert(n.items.begin() + 1, call.items[0]);
          ++done;
          return;
        }
      }
    }
    for (hx::Node& c : n.items) walk(c);
  };
  walk(root);
  if (done != int(std::size(kHits))) {
    *error = "gem_smasher: " + std::to_string(done) + " hit handlers found, not " +
             std::to_string(std::size(kHits));
    return false;
  }
  return true;
}

bool RumblePlayer(hx::Node& root, std::string* error) {
  hx::Node* handlers = nullptr;
  for (hx::Node& n : root.items) {
    if (n.type == hx::kArray && n.Heads("handlers")) handlers = &n;
  }
  hx::Node* miss = handlers ? FindHandler(*handlers, "miss") : nullptr;
  if (!miss || miss->items.size() < 3 || miss->items[1].type != hx::kArray ||
      miss->items[1].items.size() != 2 || miss->items[1].items[0].type != hx::kVar ||
      miss->items[1].items[0].s != "user") {
    *error = "player: no (miss ($user $slot) ...)";
    return false;
  }
  hx::Node call;
  if (!Parse("{printf tbrb rumble miss {$user get_pad_num}}", &call, error)) return false;
  miss->items.insert(miss->items.begin() + 2, call.items[0]);
  return true;
}

// --- the game says when a song is on (1.1.0) -----------------------------------------------------

// Up to 1.0.0 the port took "a song is on" from the stage's emulated frame rate (30 while a song
// plays, 0 in the menus). Some stages leave it at 0 during the song: the players' logs of 1.0.0
// show songs played with it at 0 for minutes, and there the port treated the song as a menu: B
// went back (the orange fret sent the red one's button), strum and the pause-menu tracking were
// off. Now the game says it itself: every gameplay screen (ui/gen/game.dta's GAME_SCREEN_HANDLERS,
// used by the band's, practice's and the drum trainer's screens) calls {printf tbrb song 1} as it
// is entered and {printf tbrb song 0} as it is left (a pause menu is pushed over it, not entered).
bool SongScreens(hx::Node& root, std::string* error) {
  hx::Node* handlers = nullptr;
  for (size_t k = 0; k + 1 < root.items.size(); ++k) {
    if (root.items[k].type == hx::kDefine && root.items[k].s == "GAME_SCREEN_HANDLERS" &&
        root.items[k + 1].type == hx::kArray) {
      handlers = &root.items[k + 1];
    }
  }
  hx::Node* enter = handlers ? FindHandler(*handlers, "enter") : nullptr;
  hx::Node* exit = handlers ? FindHandler(*handlers, "exit") : nullptr;
  if (!enter || !exit) {
    *error = "game: GAME_SCREEN_HANDLERS (enter ...) (exit ...) not found";
    return false;
  }
  hx::Node on, off, chart;
  if (!Parse("{printf tbrb song 1}", &on, error) || !Parse("{printf tbrb song 0}", &off, error)) {
    return false;
  }
  // The song and each local player's part and difficulty, for the auto strum's chart
  // (tbrb_song_chart.cpp).
  if (!Parse("{if {'&&' {exists meta_performer} {exists beatmatch}} "
             "{printf tbrb chart_song {meta_performer song}} "
             "{beatmatch foreach_active_player $tbrb_p {unless {$tbrb_p is_net} "
             "{do ($tbrb_u {$tbrb_p get_user}) {if $tbrb_u {printf tbrb chart_player "
             "{$tbrb_u get_pad_num} {$tbrb_u get_track_sym} {$tbrb_u get_difficulty_sym}}}}}}}",
             &chart, error)) {
    return false;
  }
  enter->items.insert(enter->items.begin() + 1, on.items[0]);
  enter->items.insert(enter->items.begin() + 2, chart.items[0]);
  exit->items.insert(exit->items.begin() + 1, off.items[0]);
  // 1.1.0 final: the menus over a song (its pause menu, and the results and choices pushed over it
  // when it ends) are menus for the controls too: {printf tbrb song_menu 1|0}. The song is played
  // again when the gameplay screen is the current one again (its TRANSITION_COMPLETE_MSG, after
  // the pause menu or a setlist's next song), and the song's end (the game panel's game_outro,
  // before it pushes the win or lose screen) starts its menus. The pause menu's own screens say it
  // themselves (pause.dtb, SongMenuPause). Up to 1.1.0's first final build a drummer's buttons
  // stayed the drum kit's there: D-pad down was the kick pedal, so the cursor could not go down.
  hx::Node* complete = handlers ? FindHandler(*handlers, "TRANSITION_COMPLETE_MSG") : nullptr;
  hx::Node* game = FindNew(root, "game");
  hx::Node* outro = game ? FindHandler(*game, "game_outro") : nullptr;
  if (!complete || !outro) {
    *error = "game: TRANSITION_COMPLETE_MSG or the game panel's game_outro not found";
    return false;
  }
  hx::Node playing, over;
  if (!Parse("{printf tbrb song_menu 0}", &playing, error) ||
      !Parse("{printf tbrb song_menu 1}", &over, error)) {
    return false;
  }
  complete->items.insert(complete->items.begin() + 1, playing.items[0]);
  outro->items.insert(outro->items.begin() + 1, over.items[0]);
  return true;
}

// The pause menu's screens all show pause_bg_panel (the pause menu, its confirmations, the
// controller and microphone pauses, the achievements): it is entered as the first of them opens and
// left as the last one closes, so its enter and exit say when the controls are in a song's menu.
bool SongMenuPause(hx::Node& root, std::string* error) {
  hx::Node* bg = FindNew(root, "pause_bg_panel");
  if (!bg) {
    *error = "pause: pause_bg_panel not found";
    return false;
  }
  if (FindHandler(*bg, "enter") || FindHandler(*bg, "exit")) {
    *error = "pause: pause_bg_panel has enter or exit already";
    return false;
  }
  hx::Node handlers;
  if (!Parse("((enter {printf tbrb song_menu 1}) (exit {printf tbrb song_menu 0}))", &handlers,
             error)) {
    return false;
  }
  for (hx::Node& h : handlers.items[0].items) bg->items.push_back(h);
  return true;
}

// --- Theater Mode (1.1.0) -----------------------------------------------------------------------
//
// THEATER MODE, in the main menu: the band, the stage and the song's own film play as in Quickplay, but
// nobody plays: every part plays itself (the game's autoplay, which its tutorials use) and the
// note track, the score and the crowd meter are hidden. The way in is the one Quickplay takes (the
// band screen, the song list, the parts), as its own game mode (tbrb_theater, a child of local
// Quickplay) that never loses, sends nothing to leaderboards, needs no microphone for vocals and,
// at the song's end, goes back to the song list without results (nothing is recorded as played).
// The way out during a song is the pause menu's, as in any song. The port is told when it starts
// and stops ({printf tbrb theater 1|0}) for its Discord status.

// In the main menu itself, after QUICKPLAY, like the game's other modes. The menu has buttons for
// seven entries (kMainMenuButtons, as many as any Settings list); with the online entries kept
// (offline_menus off) the main menu already has seven, and then it goes in QUICKPLAY's list instead.

bool TheaterMainMenu(hx::Node& root, bool top, std::string* error) {
  if (root.items.empty() || !root.items[0].Heads("proj9_menu")) {
    *error = "main_menu: no proj9_menu";
    return false;
  }
  hx::Node& menu = root.items[0];
  for (size_t k = 1; k < menu.items.size(); ++k) {
    if (!menu.items[k].Heads("quickplay")) continue;
    if (top) {
      if (menu.items.size() - 1 >= kMainMenuButtons) {
        *error = "main_menu: no free button for THEATER MODE";
        return false;
      }
      menu.items.insert(menu.items.begin() + k + 1, hx::Node::Sym("tbrb_theater"));
      return true;
    }
    hx::Node& qp = menu.items[k];
    for (size_t j = 1; j < qp.items.size(); ++j) {
      const hx::Node& c = qp.items[j];
      if (c.IsSym("band_quickplay") || c.Heads("band_quickplay")) {
        qp.items.insert(qp.items.begin() + j + 1, hx::Node::Sym("tbrb_theater"));
        return true;
      }
    }
  }
  *error = "main_menu: no quickplay";
  return false;
}

// Back from a theater song, the main menu opens on THEATER MODE (the game's own list does this for
// each mode in setup_menu_for_current_mode; without this branch the theater, a child of Quickplay,
// would open Quickplay's list). Only when the entry is in the main menu itself.
bool TheaterReturnFocus(hx::Node& panel, bool top, std::string* error) {
  if (!top) return true;
  hx::Node* setup = FindHandler(panel, "setup_menu_for_current_mode");
  hx::Node* conds = nullptr;
  if (setup) {
    for (hx::Node& c : setup->items) {
      if (c.type == hx::kCommand && c.Heads("do")) {
        for (hx::Node& d : c.items) {
          if (d.type == hx::kCommand && d.Heads("cond")) conds = &d;
        }
      }
    }
  }
  if (!conds) {
    *error = "main.dta: setup_menu_for_current_mode has no cond";
    return false;
  }
  hx::Node branch;
  if (!Parse("(({gamemode in_mode tbrb_theater} {main_screen set last_focus tbrb_theater} "
             "{main_panel set last_main_screen main_screen} {main_panel set dyn_file \"main.milo\"}))",
             &branch, error)) {
    return false;
  }
  conds->items.insert(conds->items.begin() + 1, branch.items[0].items[0]);
  return true;
}

bool TheaterMainScript(hx::Node& root, bool top, std::string* error) {
  hx::Node* panel = FindNew(root, "main_panel");
  hx::Node* on_select = panel ? FindHandler(*panel, "on_select") : nullptr;
  hx::Node* select_switch = on_select ? FindSwitch(*on_select) : nullptr;
  if (!select_switch) {
    *error = "main.dta: no on_select switch";
    return false;
  }
  // What local Quickplay does, in the theater's mode. (Going straight to the song list, as Practice
  // does, was tried for 1.1.0: the Quickplay song list then crashed on a song chosen without the
  // band lobby's session.)
  for (const hx::Node& c : select_switch->items) {
    if (!c.Heads("qp_local")) continue;
    hx::Node copy = c;
    copy.items[0] = hx::Node::Sym("tbrb_theater");
    hx::Node* mode = FindCommand(copy, "gamemode", "set_mode");
    if (!mode || mode->items.size() != 3 || !mode->items[2].IsSym("qp_coop_local")) break;
    // The theater's mode as SETTINGS > SOUND chooses it (TheaterModes): with or without the
    // gameplay sounds and the crowd. {printf tbrb current SETTING} is the chosen entry, 0 = On.
    hx::Node which;
    if (!Parse("{if_else {'==' {printf tbrb current tbrb_theater_sfx} 0} "
               "{if_else {'==' {printf tbrb current tbrb_theater_crowd} 0} tbrb_theater_with_both "
               "tbrb_theater_with_fx} {if_else {'==' {printf tbrb current tbrb_theater_crowd} 0} "
               "tbrb_theater_with_crowd tbrb_theater}}",
               &which, error) ||
        which.items.empty()) {
      return false;
    }
    mode->items[2] = which.items[0];
    select_switch->items.push_back(std::move(copy));
    return TheaterReturnFocus(*panel, top, error);
  }
  *error = "main.dta: no qp_local case to copy";
  return false;
}

bool TheaterModes(hx::Node& root, std::string* error) {
  hx::Node mode;
  if (!Parse(R"DTA((tbrb_theater
      (parent_mode qp_coop_local)
      (can_lose FALSE)
      (update_leaderboards FALSE)
      (song_select_leaderboards FALSE)
      (insta_rank FALSE)
      (check_mics FALSE)
      (show_crowd_meter FALSE)
      (update_crowd_meter FALSE)
      (show_stars FALSE)
      (play_star_sfx FALSE)
      (play_streak_sfx FALSE)
      (play_track_intro_sfx FALSE)
      (allow_overdrive_phrases FALSE)
      (enable_star_power FALSE)
      (crowd_reacts FALSE)
      (play_song_end_sound FALSE)
      (tbrb_theater_sfx FALSE)
      (tbrb_theater_crowd FALSE)
      (ready_screen tbrb_theater_ready_screen)
      (win_screen tbrb_theater_win_screen)))DTA",
             &mode, error)) {
    return false;
  }
  // SETTINGS > SOUND > Theater Sound Effects and Theater Crowd Sounds: the same theater (in_mode
  // tbrb_theater is true in each, as in_mode story is in story_local) with the gameplay sounds,
  // the crowd or both as in Quickplay (the game's defaults).
  hx::Node variants;
  if (!Parse(R"DTA((tbrb_theater_with_fx (parent_mode tbrb_theater) (tbrb_theater_sfx TRUE)
        (play_star_sfx TRUE) (play_streak_sfx TRUE) (play_track_intro_sfx TRUE)
        (allow_overdrive_phrases TRUE) (enable_star_power TRUE) (play_song_end_sound TRUE))
      (tbrb_theater_with_crowd (parent_mode tbrb_theater) (tbrb_theater_crowd TRUE) (crowd_reacts TRUE))
      (tbrb_theater_with_both (parent_mode tbrb_theater) (tbrb_theater_sfx TRUE)
        (tbrb_theater_crowd TRUE) (play_star_sfx TRUE) (play_streak_sfx TRUE)
        (play_track_intro_sfx TRUE) (allow_overdrive_phrases TRUE) (enable_star_power TRUE)
        (play_song_end_sound TRUE) (crowd_reacts TRUE)))DTA",
             &variants, error)) {
    return false;
  }
  for (const hx::Node& n : root.items) {
    if (n.Heads("tbrb_theater")) {
      *error = "modes: already has tbrb_theater";
      return false;
    }
  }
  bool parent = false;
  for (const hx::Node& n : root.items) parent = parent || n.Heads("qp_coop_local");
  if (!parent) {
    *error = "modes: no qp_coop_local";
    return false;
  }
  root.items.push_back(mode.items[0]);
  for (const hx::Node& v : variants.items) root.items.push_back(v);
  return true;
}

// Theater Mode plays the song and its film only (1.1.0, after a console test): no gameplay sound.
// The mode itself turns off Overdrive (no gold phrases to collect, as in practice mode), the crowd's
// reactions to the playing (as in head-to-head) and the star, streak, track and song-end sounds;
// the sounds the game's scripts play themselves for the players are skipped while it is on: the
// Overdrive meter's "ready" cue, the miss sounds and the deploy and save cues (config/player.dta),
// and the crowd's cheer when the song ends (world/crowd_audio.dta). The venue's crowd noise (its
// intro, the loops that follow the band's playing and the venue's intro and outro) is turned off
// for the song the way the game's own debug cheat does it (toggle_crowd_audio: the crowd audio's
// `enabled`). Only the song's own audio plays.
// SETTINGS > SOUND can keep either kind (TheaterModes): the gameplay sounds are skipped while the
// theater's mode has tbrb_theater_sfx FALSE, the crowd while it has tbrb_theater_crowd FALSE.
constexpr const char* kTheaterNoSfx =
    "{'&&' {exists gamemode} {'&&' {gamemode in_mode tbrb_theater} "
    "{'!' {gamemode get tbrb_theater_sfx}}}}";
constexpr const char* kTheaterNoCrowd =
    "{'&&' {exists gamemode} {'&&' {gamemode in_mode tbrb_theater} "
    "{'!' {gamemode get tbrb_theater_crowd}}}}";

// Every {HEAD SECOND ...} under `n` (SECOND empty: any; HEAD "$x": the variable) becomes
// {unless CONDITION {HEAD ...}}.
int WrapForTheater(hx::Node& n, std::string_view head, std::string_view second,
                   const char* condition, std::string* error) {
  int count = 0;
  for (hx::Node& c : n.items) {
    const bool head_ok =
        !c.items.empty() && (head.size() > 1 && head[0] == '$'
                                 ? (c.items[0].type == hx::kVar && c.items[0].s == head.substr(1))
                                 : c.items[0].IsSym(head));
    if (c.type == hx::kCommand && head_ok &&
        (second.empty() || (c.items.size() > 1 && c.items[1].IsSym(second)))) {
      hx::Node wrap;
      if (!Parse(std::string("{unless ") + condition + "}", &wrap, error) || wrap.items.empty()) {
        return -1;
      }
      hx::Node node = wrap.items[0];
      node.items.push_back(c);
      c = std::move(node);
      ++count;
    } else if (hx::IsArrayType(c.type)) {
      const int inner = WrapForTheater(c, head, second, condition, error);
      if (inner < 0) return -1;
      count += inner;
    }
  }
  return count;
}

// ui/track/band_power_meter.dta: (energy_ready ... {synth play $cue}).
bool TheaterPowerMeter(hx::Node& root, std::string* error) {
  int count = 0;
  for (hx::Node& n : root.items) {
    if (!hx::IsArrayType(n.type)) continue;
    const int k = WrapForTheater(n, "synth", "play", kTheaterNoSfx, error);
    if (k < 0) return false;
    count += k;
  }
  if (count < 1) {
    *error = "band_power_meter: no {synth play ...}";
    return false;
  }
  return true;
}

// config/player.dta: the players' miss, deploy and save sounds.
bool TheaterPlayer(hx::Node& root, std::string* error) {
  hx::Node* handlers = nullptr;
  for (hx::Node& n : root.items) {
    if (n.type == hx::kArray && n.Heads("handlers")) handlers = &n;
  }
  if (!handlers) {
    *error = "player: no handlers";
    return false;
  }
  int count = 0;
  for (const char* head : {"play_game_seq_player", "play_game_seq"}) {
    const int k = WrapForTheater(*handlers, head, "", kTheaterNoSfx, error);
    if (k < 0) return false;
    count += k;
  }
  const int k = WrapForTheater(*handlers, "synth", "play", kTheaterNoSfx, error);
  if (k < 0) return false;
  count += k;
  if (count < 3) {
    *error = "player: the miss, deploy and save sounds not found";
    return false;
  }
  return true;
}

// The first array headed `head` under `n`, depth first.
hx::Node* FindHeaded(hx::Node& n, std::string_view head) {
  for (hx::Node& c : n.items) {
    if (c.type == hx::kArray && c.Heads(head)) return &c;
    if (hx::IsArrayType(c.type)) {
      if (hx::Node* found = FindHeaded(c, head)) return found;
    }
  }
  return nullptr;
}

// world/crowd_audio.dta: the crowd's cheer at the song's end ({$this play_sequence $cue FALSE}),
// and no crowd intro in Theater Mode: the crowd's noise is switched off before the proj9 type's
// intro_start and intro_skip play it. The game turns the crowd audio on itself as each song starts
// (and off after it), so the song's screen also keeps it off while a Theater Mode song plays
// (kTheaterFuncs) and nothing has to be given back.
bool TheaterCrowd(hx::Node& root, std::string* error) {
  int count = 0;
  for (hx::Node& n : root.items) {
    if (!hx::IsArrayType(n.type) && n.type != hx::kDefine) continue;
    const int k = WrapForTheater(n, "$this", "play_sequence", kTheaterNoCrowd, error);
    if (k < 0) return false;
    count += k;
  }
  if (count < 1) {
    *error = "crowd_audio: no {$this play_sequence ...}";
    return false;
  }
  hx::Node* type = FindHeaded(root, "proj9");
  if (!type) {
    *error = "crowd_audio: no proj9 type";
    return false;
  }
  for (const char* head : {"intro_start", "intro_skip"}) {
    hx::Node* handler = FindHeaded(*type, head);
    hx::Node quiet;
    if (!handler) {
      *error = std::string("crowd_audio: no ") + head;
      return false;
    }
    if (!Parse(std::string("{if ") + kTheaterNoCrowd + " {$this set enabled FALSE}}", &quiet, error) ||
        quiet.items.empty()) {
      return false;
    }
    handler->items.insert(handler->items.begin() + 1, quiet.items[0]);
  }
  return true;
}

// The song's screen: in the theater, every part on autoplay and the HUD hidden when it starts, and
// the note track hidden and the venue's crowd noise off (checked twice a second: the game shows
// the track and turns the crowd on again as the song starts); the HUD back when it ends (the game
// keeps that switch for every later song).
constexpr const char* kTheaterFuncs = R"DTA(
  {set $tbrb_theater FALSE}
  {func
    tbrb_theater_begin
    {beatmatch foreach_active_player $p {handle ($p set_auto_play TRUE)}}
    {if {toggle_hud} {toggle_hud}}
    {set $tbrb_theater TRUE}
    {tbrb_theater_hide}
    {printf tbrb theater 1}}
  {func
    tbrb_theater_hide
    {if
      $tbrb_theater
      {do ($track {get_track_panel}) {if {&& $track {$track showing}} {$track set_showing FALSE}}}
      {if {&& $p9crowdaudio {'!' {gamemode get tbrb_theater_crowd}} {$p9crowdaudio get enabled}}
        {$p9crowdaudio set enabled FALSE}}
      {script_task kTaskUISeconds (delay 0.5) (script {tbrb_theater_hide})}}}
  {func
    tbrb_theater_end
    {set $tbrb_theater FALSE}
    {unless {toggle_hud} {toggle_hud}}
    {printf tbrb theater 0}}
)DTA";

// The song's end in the theater: after the last song of the setlist (or the only one), straight
// back to the song list, as after a lost song (lose.dta), without the results and without
// recording the song as played (trigger_song_completion, which the normal way,
// endgame_waiting_complete_screen, does). Before another song of a setlist: on to it, the way the
// game's endgame_advance_screen goes (advance_song, then the next-song screen and its loading).
constexpr const char* kTheaterWinScreen = R"DTA(
  {new
    BandScreen
    tbrb_theater_win_screen
    (panels)
    (TRANSITION_COMPLETE_MSG
      {if_else
        {meta_performer is_last_song}
        {ui goto_screen meta_loading_continue_screen}
        {do {meta_performer advance_song 0} {ui goto_screen nextsong_screen}}})}
)DTA";

// The pause menu in the theater: no Lefty Flip, vocal options or Change Difficulty (no track shows,
// nobody plays). Resume, Restart, New Song and Quit stay.
bool TheaterPause(hx::Node& root, std::string* error) {
  int done = 0;
  for (hx::Node& n : root.items) {
    if (!n.Heads("new") || n.items.size() < 3) continue;
    const hx::Node& name = n.items[2];
    if (!name.IsSym("pausecommand_lefty_flip") && !name.IsSym("pausecommand_vocal_options") &&
        !name.IsSym("pausecommand_change_difficulty")) {
      continue;
    }
    for (hx::Node& h : n.items) {
      if (!h.Heads("should_display") || h.items.size() != 2) continue;
      hx::Node wrapped;
      if (!Parse(std::string("{if_else {'&&' {exists gamemode} {gamemode in_mode tbrb_theater}} FALSE ") +
                     "TBRB_ORIGINAL}",
                 &wrapped, error) ||
          wrapped.items.empty()) {
        return false;
      }
      wrapped.items[0].items[3] = h.items[1];
      h.items[1] = wrapped.items[0];
      ++done;
    }
  }
  if (done != 3) {
    *error = "pause: the three pause commands' should_display not found";
    return false;
  }
  return true;
}

// After the song is chosen: no part and difficulty screen (the theater plays every part itself and
// shows no track), straight to the song's loading, as the ranked head-to-head's preload screen does.
// The part screen is where the game gives each player a track (a song loaded with a player
// without one crashes), so this does what it would: drums and vocals by the controller, the first
// guitar controller on guitar (bass if the song has no guitar part) and any other on bass. Each
// player keeps their last difficulty. (The numbers are the values of the game's macros:
// kControllerDrum 0, kControllerVocals 2; kTrackDrum 0, kTrackBass 1, kTrackGuitar 2,
// kTrackVocals 3.) No panels, as the win screen: the game's panels are made after game.dtb (where
// this screen is), so naming one here gave the screen a missing panel, and the game crashed
// loading it.
constexpr const char* kTheaterReadyScreen = R"DTA(
  {new
    BandScreen
    tbrb_theater_ready_screen
    (panels)
    (enter
      {do
        ($tbrb_guitar FALSE)
        {user_mgr
          foreach_user
          $user
          {if
            {'&&' {$user is_participating} {$user is_local}}
            {do
              ($tbrb_ct {$user get_controller_type})
              {if_else
                {'==' $tbrb_ct 0}
                {$user set_track_type 0}
                {if_else
                  {'==' $tbrb_ct 2}
                  {$user set_track_type 3}
                  {if_else
                    {'&&' {'!' $tbrb_guitar} {meta_performer part_plays_in_set guitar}}
                    {do {$user set_track_type 2} {set $tbrb_guitar TRUE}}
                    {$user set_track_type 1}}}}}
            {$user set_ready_to_load TRUE}}}})
    (TRANSITION_COMPLETE_MSG
      {unless {meta_performer disband_if_bad_configuration} {ui goto_screen loading_screen}})}
)DTA";

bool TheaterSongScreens(hx::Node& root, std::string* error) {
  hx::Node* handlers = nullptr;
  for (size_t k = 0; k + 1 < root.items.size(); ++k) {
    if (root.items[k].type == hx::kDefine && root.items[k].s == "GAME_SCREEN_HANDLERS" &&
        root.items[k + 1].type == hx::kArray) {
      handlers = &root.items[k + 1];
    }
  }
  hx::Node* enter = handlers ? FindHandler(*handlers, "enter") : nullptr;
  hx::Node* exit = handlers ? FindHandler(*handlers, "exit") : nullptr;
  if (!enter || !exit) {
    *error = "game: GAME_SCREEN_HANDLERS (enter ...) (exit ...) not found";
    return false;
  }
  hx::Node funcs, begin, end;
  std::string funcs_text = kTheaterFuncs;
#if defined(TBRB_PC_TEST)
  if (std::getenv("TBRB_TEST_THEATER_TRACK")) {
    // PC test: the track left showing, so its hits (HD Rumble's events) show the autoplay.
    const std::string hide = "{if {&& $track {$track showing}} {$track set_showing FALSE}}";
    const size_t at = funcs_text.find(hide);
    if (at != std::string::npos) funcs_text.replace(at, hide.size(), "{printf tbrb test_log theater_track_kept}");
  }
#endif
  if (!Parse(funcs_text, &funcs, error) ||
      !Parse("{if {gamemode in_mode tbrb_theater} {tbrb_theater_begin}}", &begin, error) ||
      !Parse("{if {gamemode in_mode tbrb_theater} {tbrb_theater_end}}", &end, error)) {
    return false;
  }
  enter->items.push_back(begin.items[0]);
  exit->items.insert(exit->items.begin() + 1, end.items[0]);
#if defined(TBRB_PC_TEST)
  if (std::getenv("TBRB_TEST_UI_LOG")) {
    // PC test: whether the track is still hidden 1 s and 20 s into the song.
    hx::Node check;
    if (!Parse("{if {gamemode in_mode tbrb_theater} {script_task kTaskUISeconds (delay 1) (script "
               "{printf tbrb test_log theater_track_1s {{get_track_panel} showing}} "
               "{printf tbrb test_log theater_sounds {gamemode get allow_overdrive_phrases} "
               "{gamemode get enable_star_power} {gamemode get crowd_reacts} {gamemode get play_star_sfx} "
               "{gamemode get play_streak_sfx} {gamemode get play_song_end_sound}} "
               "{printf tbrb test_log theater_crowd {if_else $p9crowdaudio {$p9crowdaudio get enabled} -1}} "
               "{printf tbrb test_log theater_settings {gamemode get tbrb_theater_sfx} "
               "{gamemode get tbrb_theater_crowd}})} "
               "{script_task kTaskUISeconds (delay 20) (script "
               "{printf tbrb test_log theater_track_20s {{get_track_panel} showing}} "
               "{beatmatch foreach_active_player $p {printf tbrb test_log theater_player "
               "{$p auto_play} {int {$p percent_hit}}}})}}",
               &check, error)) {
      return false;
    }
    enter->items.push_back(check.items[0]);
    hx::Node song_log;
    if (!Parse("{printf tbrb test_log song_playing {meta_performer song}}", &song_log, error)) {
      return false;
    }
    enter->items.push_back(song_log.items[0]);
    // Each player's part and controller type (an instrument chosen in SETTINGS without a restart).
    if (!Parse("{beatmatch foreach_active_player $p {do ($u {$p get_user}) {if $u {printf tbrb test_log "
               "player_part {$u get_pad_num} {$u get_track_sym} {$u get_controller_sym}}}}}",
               &song_log, error)) {
      return false;
    }
    enter->items.push_back(song_log.items[0]);
    // The venue's crowd noise 2 s into a song, in any mode (off only in Theater Mode), and 2 s
    // after the song's screen closes (given back).
    if (!Parse("{script_task kTaskUISeconds (delay 0.3) (script {printf tbrb test_log song_crowd_03 "
               "{if_else $p9crowdaudio {$p9crowdaudio get enabled} -1}})}",
               &song_log, error)) {
      return false;
    }
    enter->items.push_back(song_log.items[0]);
    if (!Parse("{printf tbrb test_log song_crowd_0 {if_else $p9crowdaudio {$p9crowdaudio get enabled} -1}}",
               &song_log, error)) {
      return false;
    }
    enter->items.push_back(song_log.items[0]);
    if (!Parse("{script_task kTaskUISeconds (delay 2) (script {printf tbrb test_log song_crowd "
               "{if_else $p9crowdaudio {$p9crowdaudio get enabled} -1}})}",
               &song_log, error)) {
      return false;
    }
    enter->items.push_back(song_log.items[0]);
    if (!Parse("{script_task kTaskUISeconds (delay 2) (script {printf tbrb test_log after_song_crowd "
               "{if_else $p9crowdaudio {$p9crowdaudio get enabled} -1}})}",
               &song_log, error)) {
      return false;
    }
    exit->items.push_back(song_log.items[0]);
    // Every player's autoplay and share of notes hit, every 30 s, in any mode.
    if (!Parse("{func tbrb_test_players {if {game is_up} {beatmatch foreach_active_player $p "
               "{printf tbrb test_log player {$p auto_play} {int {$p percent_hit}}}} "
               "{script_task kTaskUISeconds (delay 30) (script {tbrb_test_players})}}}",
               &song_log, error)) {
      return false;
    }
    funcs.items.push_back(song_log.items[0]);
    if (!Parse("{script_task kTaskUISeconds (delay 30) (script {tbrb_test_players})}", &song_log,
               error)) {
      return false;
    }
    enter->items.push_back(song_log.items[0]);
    // PC test: the song won after N seconds (the game's own "force a win" cheat), to reach the
    // theater's end of song without playing it all on a slow PC.
    if (const char* after = std::getenv("TBRB_TEST_THEATER_WIN_AFTER")) {
      hx::Node win_call;
      const char* when = std::getenv("TBRB_TEST_WIN_ANY") ? "TRUE" : "{gamemode in_mode tbrb_theater}";
      if (!Parse(std::string("{if ") + when + " {script_task kTaskUISeconds (delay " +
                     after + ") (script {printf tbrb test_log theater_force_win} "
                     "{{beatmatch active_player 0} win 3})}}",
                 &win_call, error)) {
        return false;
      }
      enter->items.push_back(win_call.items[0]);
    }
  }
#endif
  // (enter and exit point into root: nothing above may come after root changes.)
  // The functions go before the first screen that uses them.
  size_t at = 0;
  while (at < root.items.size() && root.items[at].type != hx::kDefine) ++at;
  for (size_t k = funcs.items.size(); k-- > 0;) {
    root.items.insert(root.items.begin() + at, funcs.items[k]);
  }
  hx::Node win, ready;
  if (!Parse(kTheaterWinScreen, &win, error) || !Parse(kTheaterReadyScreen, &ready, error)) return false;
  root.items.push_back(win.items[0]);
  root.items.push_back(ready.items[0]);
  return true;
}

// --- the online features taken out --------------------------------------------------------------

// Removes, anywhere under `n`, the commands {HEAD ...}. Returns how many.
int RemoveCommands(hx::Node& n, std::string_view head) {
  if (!hx::IsArrayType(n.type)) return 0;
  int removed = 0;
  for (size_t k = 0; k < n.items.size();) {
    hx::Node& c = n.items[k];
    if (c.type == hx::kCommand && !c.items.empty() && c.items[0].IsSym(head)) {
      n.items.erase(n.items.begin() + k);
      ++removed;
    } else {
      removed += RemoveCommands(c, head);
      ++k;
    }
  }
  return removed;
}

// Sets the screen in {main_panel set last_main_screen SCREEN} anywhere under `n`.
int SetLastMainScreen(hx::Node& n, std::string_view screen) {
  if (!hx::IsArrayType(n.type)) return 0;
  int done = 0;
  if (n.type == hx::kCommand && n.items.size() == 4 && n.items[0].IsSym("main_panel") &&
      n.items[1].IsSym("set") && n.items[2].IsSym("last_main_screen")) {
    n.items[3] = hx::Node::Sym(screen);
    return 1;
  }
  for (hx::Node& c : n.items) done += SetLastMainScreen(c, screen);
  return done;
}

bool IsDirective(const hx::Node& n) {
  return n.type == hx::kIfdef || n.type == hx::kIfndef || n.type == hx::kElse ||
         n.type == hx::kEndif;
}

// The main menu list: Quickplay's three modes and Story start their local game at once (their
// sub-menus held only the local entry and the Xbox LIVE ones), Extras keeps Achievements and
// Credits, and the Music Store goes.
bool OfflineMainMenu(hx::Node& root, std::string* error) {
  if (root.items.empty() || !root.items[0].Heads("proj9_menu")) {
    *error = "main_menu: no proj9_menu";
    return false;
  }
  hx::Node& menu = root.items[0];
  int changed = 0;
  for (size_t k = 1; k < menu.items.size();) {
    hx::Node& n = menu.items[k];
    if (n.IsSym("music_store")) {
      menu.items.erase(menu.items.begin() + k);
      ++changed;
      continue;
    }
    if (n.Heads("quickplay")) {
      hx::Node flat = hx::Node::Arr(hx::kArray, {hx::Node::Sym("quickplay")});
      for (const hx::Node& c : n.items) {
        if (c.type == hx::kArray && !c.items.empty() && c.items[0].type == hx::kSymbol) {
          flat.items.push_back(hx::Node::Sym(c.items[0].s));
        }
      }
      n = flat;
      ++changed;
    } else if (n.Heads("story")) {
      n = hx::Node::Sym("story");
      ++changed;
    } else if (n.type == hx::kArray && !n.items.empty() && n.items[0].Heads("extras")) {
      std::vector<hx::Node> kept;
      for (size_t i = 0; i < n.items.size(); ++i) {
        const hx::Node& c = n.items[i];
        if (i > 0 && (IsDirective(c) || c.Heads("leaderboards") || c.IsSym("party_options") ||
                      c.IsSym("check_invites"))) {
          continue;
        }
        kept.push_back(c);
      }
      n.items = std::move(kept);
      ++changed;
    }
    ++k;
  }
  if (changed != 4) {
    *error = "main_menu: expected quickplay, story, extras and music_store";
    return false;
  }
  return true;
}

// The mode a branch of setup_menu_for_current_mode's cond is for ({gamemode in_mode MODE}).
std::string BranchMode(const hx::Node& branch) {
  if (branch.type != hx::kArray || branch.items.empty()) return {};
  const hx::Node& c = branch.items[0];
  if (c.type == hx::kCommand && c.items.size() == 3 && c.items[0].IsSym("gamemode") &&
      c.items[1].IsSym("in_mode")) {
    return c.items[2].s;
  }
  return {};
}

bool OfflineMainScript(hx::Node& root, std::string* error) {
  hx::Node* panel = FindNew(root, "main_panel");
  hx::Node* on_select = panel ? FindHandler(*panel, "on_select") : nullptr;
  hx::Node* select_switch = on_select ? FindSwitch(*on_select) : nullptr;
  hx::Node* extras = panel ? FindHandler(*panel, "update_extras_buttons") : nullptr;
  hx::Node* setup = panel ? FindHandler(*panel, "setup_menu_for_current_mode") : nullptr;
  if (!select_switch || !extras || !setup) {
    *error = "main.dta: main_panel handlers not found";
    return false;
  }
  // The entries that now start their mode do what their local choice did.
  const std::pair<const char*, const char*> direct[] = {
      {"band_quickplay", "qp_local"},
      {"tug_of_war", "local_multi_tow"},
      {"score_duel", "local_multi_scoreduel"},
      {"story", "story_local"},
  };
  for (const auto& [entry, local] : direct) {
    const hx::Node* body = nullptr;
    for (const hx::Node& c : select_switch->items) {
      if (c.Heads(entry)) {
        *error = std::string("main.dta: on_select already has ") + entry;
        return false;
      }
      if (c.Heads(local)) body = &c;
    }
    if (!body) {
      *error = std::string("main.dta: no on_select case for ") + local;
      return false;
    }
    hx::Node copy = *body;
    copy.items[0] = hx::Node::Sym(entry);
    select_switch->items.push_back(std::move(copy));
  }
  // Extras has no Xbox LIVE party entry to enable.
  extras->items.resize(1);
  // Coming back from a mode, the menu opens where that mode's entry now is.
  hx::Node* conds = nullptr;
  for (hx::Node& c : setup->items) {
    if (c.type == hx::kCommand && c.Heads("do")) {
      for (hx::Node& d : c.items) {
        if (d.type == hx::kCommand && d.Heads("cond")) conds = &d;
      }
    }
  }
  if (!conds) {
    *error = "main.dta: setup_menu_for_current_mode has no cond";
    return false;
  }
  int fixed = 0;
  for (hx::Node& branch : conds->items) {
    const std::string mode = BranchMode(branch);
    if (mode == "qp_coop" || mode == "h2h_tug_of_war" || mode == "h2h_score_duel") {
      if (RemoveCommands(branch, "main_screen_3") == 2 &&
          SetLastMainScreen(branch, "main_screen_2") == 1) {
        ++fixed;
      }
    } else if (mode == "story") {
      if (RemoveCommands(branch, "main_screen_2") == 2 &&
          SetLastMainScreen(branch, "main_screen") == 1) {
        ++fixed;
      }
    }
  }
  if (fixed != 4) {
    *error = "main.dta: setup_menu_for_current_mode branches";
    return false;
  }
  return true;
}

// The modes: no leaderboard on the song list, no online rank after a song.
bool OfflineModes(hx::Node& root, std::string* error) {
  auto set = [&](std::string_view mode, std::string_view property) {
    for (hx::Node& m : root.items) {
      if (!m.Heads(mode)) continue;
      for (hx::Node& p : m.items) {
        if (p.Heads(property) && p.items.size() == 2) {
          p.items[1] = hx::Node::Sym("FALSE");
          return true;
        }
      }
    }
    return false;
  };
  if (!set("qp_coop", "song_select_leaderboards") || !set("qp_coop", "insta_rank") ||
      !set("h2h_score_duel", "song_select_leaderboards")) {
    *error = "modes: properties not found";
    return false;
  }
  return true;
}

// The loading screen tips about the Music Store, leaderboards and Xbox LIVE chat.
bool OfflineTips(hx::Node& root, std::string* error) {
  const std::set<std::string> online = {"loading_help38", "loading_help51", "loading_help58",
                                        "loading_help72", "loading_help73"};
  size_t removed = 0;
  for (size_t k = 0; k < root.items.size();) {
    const hx::Node& n = root.items[k];
    if (n.type == hx::kArray && !n.items.empty() && n.items[0].type == hx::kSymbol &&
        online.count(n.items[0].s)) {
      root.items.erase(root.items.begin() + k);
      ++removed;
    } else {
      ++k;
    }
  }
  if (removed != online.size()) {
    *error = "tips: online tips not found";
    return false;
  }
  return true;
}

// Game Settings: no Default Leaderboard row (it was the last one, so the others stay in place).
bool OfflineGlobalOptions(hx::Node& root, std::string* error) {
  hx::Node* panel = FindNew(root, "global_options_panel");
  hx::Node* enter = panel ? FindHandler(*panel, "enter") : nullptr;
  if (!enter) {
    *error = "options_global: no enter";
    return false;
  }
  hx::Node add;
  std::string e;
  if (!Parse(R"DTA(
      {$this disable {$this find default_lb.btn}}
      {{$this find default_lb.btn} set_showing FALSE}
      {{$this find lbtype.lst} set_showing FALSE}
  )DTA", &add, &e)) {
    *error = "options_global: " + e;
    return false;
  }
  for (hx::Node& n : add.items) enter->items.push_back(std::move(n));
  return true;
}

// The story sign-in dialog's Cancel goes back to the main menu's Story entry (no sub-menu now).
bool OfflineMainDialogs(hx::Node& root, std::string* error) {
  hx::Node* screen = FindNew(root, "main_local_story_signin_screen");
  hx::Node* clear = screen ? FindCommand(*screen, "main_screen_2", "clear_button_press") : nullptr;
  if (!clear) {
    *error = "main_dialogs: story sign-in cancel not found";
    return false;
  }
  clear->items[0] = hx::Node::Sym("main_screen");
  return true;
}


// The song list's category details: no "Disc Songs" / "Download Songs" lines (downloads came from
// the Music Store, so both only repeated the song count). They were the last two lines.
bool OfflineSongSelect(hx::Node& root, std::string* error) {
  hx::Node* panel = FindNew(root, "song_select_details_panel");
  hx::Node* header = panel ? FindHandler(*panel, "refresh_header") : nullptr;
  if (!header) {
    *error = "song_select: no refresh_header";
    return false;
  }
  int replaced = 0;
  for (hx::Node& c : header->items) {
    if (c.type == hx::kCommand && c.items.size() >= 2 &&
        (c.items[0].IsSym("disc_song_count.lbl") || c.items[0].IsSym("download_song_count.lbl"))) {
      c.items = {c.items[0], hx::Node::Sym("set_showing"), hx::Node::Sym("FALSE")};
      ++replaced;
    }
  }
  if (replaced != 2) {
    *error = "song_select: song count lines not found";
    return false;
  }
  return true;
}

// A text of a language file as the Xbox 360 version reads it: the files hold some texts once per
// platform, between #ifdef HX_XBOX / HX_PS3 / HX_WII / HX_PC and #endif.
hx::Node* FindText(hx::Node& root, std::string_view token) {
  std::vector<int> active;  // per open #ifdef: 1 read, 0 skipped
  auto reading = [&] { return std::all_of(active.begin(), active.end(), [](int a) { return a; }); };
  for (hx::Node& n : root.items) {
    if (n.type == hx::kIfdef || n.type == hx::kIfndef) {
      active.push_back((n.s == "HX_XBOX") == (n.type == hx::kIfdef));
    } else if (n.type == hx::kElse && !active.empty()) {
      active.back() = !active.back();
    } else if (n.type == hx::kEndif && !active.empty()) {
      active.pop_back();
    } else if (reading() && n.type == hx::kArray && n.items.size() == 2 &&
               n.items[0].IsSym(token) && n.items[1].type == hx::kString) {
      return &n.items[1];
    }
  }
  return nullptr;
}

// Texts that mention downloadable content take the game's own plain ones: the song list's wait
// message becomes "Loading Song List...", the loading screen's "Loading Downloadable Content"
// becomes "Loading...". The vocals intro's "Pull to chat (in Xbox LIVE games only)" is left
// empty, as in the Wii version (its callout goes from the picture, OfflineVocalsIntro).
bool OfflineLocale(hx::Node& root, std::string* error) {
  const std::pair<const char*, const char*> swaps[] = {
      {"store_please_wait", "helpbar_waiting_for_songs"},
      {"loading_additional", "loading"},
  };
  for (const auto& [token, from] : swaps) {
    hx::Node* to = FindText(root, token);
    const hx::Node* text = FindText(root, from);
    if (!to || !text) {
      *error = std::string("locale: no ") + (to ? from : token);
      return false;
    }
    to->s = text->s;
  }
  hx::Node* chat = FindText(root, "how_to_chat");
  if (!chat) {
    *error = "locale: no how_to_chat";
    return false;
  }
  chat->s.clear();
  return true;
}

// The first-time vocals screen (shown once, the first time someone sings): its controller picture
// has a callout from the triggers to "Pull to chat (in Xbox LIVE games only)". The callout's line
// goes from the picture, and the text from the language files (OfflineLocale; the Wii version of
// the game has that text empty). The other callouts (A, B, the d-pad) stay as they are.
//
// The picture (first_controller.tex in ui/splash/first_time_vocals_keep.milo) is 512x512 DXT5
// with 5 smaller levels, stored as big-endian 16-bit words. The trigger callout is the only thing
// in its top 128 rows besides the controller's bumpers, which are red; the callout is light blue
// with a darker edge. In the full-size level, a visible pixel there that is not red is the
// callout's. Each smaller level takes it from that: a pixel whose area holds callout (or is next
// to it) and no controller turns transparent; one whose area holds both gets the controller's
// share alone (a few pixels by the bumper tips). Only the alpha of a 4x4 block changes, except in
// the blocks with such mixed pixels.
namespace dxt5 {

struct Rgb {
  int r, g, b;
};
Rgb Unpack565(uint16_t c) {
  return {(c >> 11 & 31) * 255 / 31, (c >> 5 & 63) * 255 / 63, (c & 31) * 255 / 31};
}
uint16_t Pack565(const Rgb& c) {
  return uint16_t(((c.r * 31 + 127) / 255) << 11 | ((c.g * 63 + 127) / 255) << 5 |
                  ((c.b * 31 + 127) / 255));
}
void AlphaPalette(int a0, int a1, int pal[8]) {
  pal[0] = a0;
  pal[1] = a1;
  if (a0 > a1) {
    for (int i = 1; i < 7; ++i) pal[i + 1] = ((7 - i) * a0 + i * a1) / 7;
  } else {
    for (int i = 1; i < 5; ++i) pal[i + 1] = ((5 - i) * a0 + i * a1) / 5;
    pal[6] = 0;
    pal[7] = 255;
  }
}
// A block in the usual byte order (the file swaps each pair of bytes).
struct Block {
  uint8_t b[16];
  void Load(const uint8_t* stored) {
    for (int i = 0; i < 16; ++i) b[i] = stored[i ^ 1];
  }
  void Store(uint8_t* stored) const {
    for (int i = 0; i < 16; ++i) stored[i ^ 1] = b[i];
  }
  void Decode(int alpha[16], Rgb color[16]) const {
    int pal[8];
    AlphaPalette(b[0], b[1], pal);
    uint64_t ai = 0;
    for (int i = 0; i < 6; ++i) ai |= uint64_t(b[2 + i]) << (8 * i);
    const Rgb c0 = Unpack565(uint16_t(b[8] | b[9] << 8));
    const Rgb c1 = Unpack565(uint16_t(b[10] | b[11] << 8));
    const Rgb cp[4] = {c0, c1,
                       {(2 * c0.r + c1.r) / 3, (2 * c0.g + c1.g) / 3, (2 * c0.b + c1.b) / 3},
                       {(c0.r + 2 * c1.r) / 3, (c0.g + 2 * c1.g) / 3, (c0.b + 2 * c1.b) / 3}};
    const uint32_t ci = uint32_t(b[12]) | uint32_t(b[13]) << 8 | uint32_t(b[14]) << 16 |
                        uint32_t(b[15]) << 24;
    for (int p = 0; p < 16; ++p) {
      alpha[p] = pal[(ai >> (3 * p)) & 7];
      color[p] = cp[(ci >> (2 * p)) & 3];
    }
  }
  // Six-value mode (a0 <= a1): exact 0 and 255 and four steps between the others.
  void EncodeAlpha(const int alpha[16]) {
    int lo = 256, hi = -1;
    for (int p = 0; p < 16; ++p) {
      if (alpha[p] != 0 && alpha[p] != 255) {
        lo = std::min(lo, alpha[p]);
        hi = std::max(hi, alpha[p]);
      }
    }
    if (hi < 0) lo = hi = 0;
    int pal[8];
    AlphaPalette(lo, hi, pal);
    uint64_t ai = 0;
    for (int p = 0; p < 16; ++p) {
      int best = 0;
      for (int i = 1; i < 8; ++i) {
        if (std::abs(pal[i] - alpha[p]) < std::abs(pal[best] - alpha[p])) best = i;
      }
      ai |= uint64_t(best) << (3 * p);
    }
    b[0] = uint8_t(lo);
    b[1] = uint8_t(hi);
    for (int i = 0; i < 6; ++i) b[2 + i] = uint8_t(ai >> (8 * i));
  }
  // Ends: the two visible colours furthest apart; each pixel takes the nearest of the four.
  void EncodeColor(const int alpha[16], const Rgb color[16]) {
    auto dist = [](const Rgb& x, const Rgb& y) {
      return (x.r - y.r) * (x.r - y.r) + (x.g - y.g) * (x.g - y.g) + (x.b - y.b) * (x.b - y.b);
    };
    Rgb e0 = color[0], e1 = color[0];
    int far = -1;
    for (int p = 0; p < 16; ++p) {
      for (int q = 0; q < 16; ++q) {
        if (alpha[p] > 0 && alpha[q] > 0 && dist(color[p], color[q]) > far) {
          far = dist(color[p], color[q]);
          e0 = color[p];
          e1 = color[q];
        }
      }
    }
    const uint16_t c0 = Pack565(e0), c1 = Pack565(e1);
    const Rgb p0 = Unpack565(c0), p1 = Unpack565(c1);
    const Rgb cp[4] = {p0, p1,
                       {(2 * p0.r + p1.r) / 3, (2 * p0.g + p1.g) / 3, (2 * p0.b + p1.b) / 3},
                       {(p0.r + 2 * p1.r) / 3, (p0.g + 2 * p1.g) / 3, (p0.b + 2 * p1.b) / 3}};
    uint32_t ci = 0;
    for (int p = 0; p < 16; ++p) {
      int best = 0;
      for (int i = 1; i < 4; ++i) {
        if (dist(cp[i], color[p]) < dist(cp[best], color[p])) best = i;
      }
      ci |= uint32_t(best) << (2 * p);
    }
    b[8] = uint8_t(c0);
    b[9] = uint8_t(c0 >> 8);
    b[10] = uint8_t(c1);
    b[11] = uint8_t(c1 >> 8);
    for (int i = 0; i < 4; ++i) b[12 + i] = uint8_t(ci >> (8 * i));
  }
};

}  // namespace dxt5

#if defined(TBRB_PC_TEST)
// PC test only ($TBRB_TEST_FIRST_TIME_VOCALS): the title screen's Start goes to the vocals intro,
// to see it without a microphone. It comes back each time it closes; the test stops the game there.
bool TestFirstTimeVocals(hx::Node& root, std::string* error) {
  for (size_t i = 0; i + 1 < root.items.size(); ++i) {
    if (root.items[i].type != hx::kDefine || root.items[i].s != "MAYBE_SHOW_NEXT_FIRST_TIME_SCREEN") {
      continue;
    }
    hx::Node& body = root.items[i + 1];
    if (body.items.empty() || !body.items[0].Heads("cond")) break;
    auto& branches = body.items[0].items;
    for (size_t b = 1; b < branches.size(); ++b) {
      if (branches[b].items.size() > 1 && branches[b].items[0].Heads("save_screen") &&
          branches[b].items[0].items.size() == 2 &&
          branches[b].items[0].items[1].IsSym("show_first_time_vocals")) {
        hx::Node vocals = branches[b];
        vocals.items[0] = hx::Node::Sym("TRUE");
        branches.erase(branches.begin() + b);
        branches.insert(branches.begin() + 1, vocals);
        return true;
      }
    }
    break;
  }
  *error = "splash: first-time screens not found";
  return false;
}
#endif

#if defined(TBRB_PC_TEST)
// PC test only ($TBRB_TEST_UI_LOG): every menu choice and cursor move is logged with its screen
// ("ui test: select main_screen_2 quickplay"), so a test finds its way through the menus by the log.
bool TestUiLog(hx::Node& root, std::string* error) {
  int done = 0;
  for (hx::Node& n : root.items) {
    for (const char* msg : {"SELECT_MSG", "SCROLL_MSG"}) {
      if (!n.Heads(msg)) continue;
      hx::Node snippet;
      const std::string text = std::string("({printf tbrb test_log ") +
                               (std::string(msg) == "SELECT_MSG" ? "select" : "focus") +
                               " {symbol {{ui current_screen} name}} {symbol {$component name}}} "
                               "{unless $tbrb_test_ticking {set $tbrb_test_ticking TRUE} {tbrb_test_loc}} {tbrb_test_tick})";
      if (!hx::ParseDta(text, &snippet, error) || snippet.items.empty()) return false;
      n.items.insert(n.items.begin() + 1, snippet.items[0].items.begin(), snippet.items[0].items.end());
      ++done;
    }
  }
  if (done != 2) {
    *error = "ui: SELECT_MSG / SCROLL_MSG not found";
    return false;
  }
  // Every button pressed, with the screen it was pressed on.
  hx::Node extra;
  if (!hx::ParseDta("(BUTTON_DOWN_MSG {printf tbrb test_log button {symbol {{ui current_screen} name}} "
                    "$action $raw_button} kDataEmpty)",
                    &extra, error)) {
    return false;
  }
  root.items.push_back(extra.items[0]);
  // The current screen, every second (the port logs it when it changes).
  for (hx::Node& n : root.items) {
    if (!n.Heads("init")) continue;
    hx::Node tick;
    // Defined at start, started by the first menu choice (started at once it kept the intro movie
    // from ending), and again by every later choice or cursor move: a task ends with the panel it
    // was started from (the first one ended when a song loaded). The port logs a screen once, so
    // several running at the same time log nothing twice.
    if (!hx::ParseDta("({func tbrb_test_tick {if {ui current_screen} {printf tbrb test_screen "
                      "{symbol {{ui current_screen} name}}}} {script_task kTaskUISeconds (delay 1) "
                      "(script {tbrb_test_tick})}})",
                      &tick, error)) {
      return false;
    }
    for (hx::Node& c : tick.items[0].items) n.items.push_back(c);
    // Every port text as the game shows it in the chosen language ("ui test: loc tbrb_theater
    // \"THEATER MODE\""), logged once at the first menu choice.
    std::string loc = "({func tbrb_test_loc";
    for (const Text& t : kTexts) {
      loc += std::string(" {printf tbrb test_log loc ") + t.token + " {localize " + t.token + "}}";
    }
    loc += "})";
    hx::Node loc_func;
    if (!hx::ParseDta(loc, &loc_func, error)) return false;
    for (hx::Node& c : loc_func.items[0].items) n.items.push_back(c);
    return true;
  }
  *error = "ui: no init";
  return false;
}
#endif

#if defined(TBRB_PC_TEST)
// PC test only ($TBRB_TEST_UI_LOG): the band screen's slot changes and session callbacks, logged
// with their arguments ("ui test: mm on_state_changed join choose_part").
int TestLogHandlers(hx::Node& n, const std::set<std::string>& names) {
  if (!hx::IsArrayType(n.type)) return 0;
  int done = 0;
  if (n.type == hx::kArray && n.items.size() >= 2 && n.items[0].type == hx::kSymbol &&
      names.count(n.items[0].s)) {
    std::string text = "({printf tbrb test_log mm_" + n.items[0].s;
    size_t at = 1;
    if (n.items[1].type == hx::kArray) {
      bool vars = true;
      for (const hx::Node& a : n.items[1].items) vars = vars && a.type == hx::kVar;
      if (vars) {
        for (const hx::Node& a : n.items[1].items) text += " $" + a.s;
        at = 2;
      }
    }
    text += "})";
    hx::Node log;
    std::string e;
    if (hx::ParseDta(text, &log, &e) && !log.items.empty()) {
      n.items.insert(n.items.begin() + at, log.items[0].items[0]);
      ++done;
    }
  }
  for (hx::Node& c : n.items) done += TestLogHandlers(c, names);
  return done;
}

bool TestMatchmakingLog(hx::Node& root, std::string* error) {
  const std::set<std::string> names = {
      "on_state_changed", "on_user_joined", "on_join_mic_is_missing", "on_join_failed",
      "on_join_guest_not_first", "on_join_online_required", "add_local_user_result_msg",
      "session_ready_complete_msg", "fade_in_start_banner"};
  if (TestLogHandlers(root, names) == 0) {
    *error = "matchmaking: no handlers to log";
    return false;
  }
  return true;
}
#endif

bool OfflineVocalsIntro(std::vector<uint8_t>& file, std::string* error) {
  hx::Milo milo;
  if (!milo.Parse(file, error)) return false;
  std::vector<uint8_t>& d = milo.data;
  const std::string_view name = "../image/first_controller_xbox.bmp";
  const auto found = std::search(d.begin(), d.end(), name.begin(), name.end());
  if (found == d.end() || std::search(found + 1, d.end(), name.begin(), name.end()) != d.end()) {
    *error = "controller picture not found";
    return false;
  }
  // Bitmap header, big-endian: version, bits per pixel, u32 format (24 = DXT5), mip count,
  // u16 width, height, bytes per line, zeros up to 32 bytes. Then the levels, then 0xADDEADDE.
  constexpr int kSize = 512, kLevels = 6, kTop = 128;
  constexpr size_t kPixels = 349440;  // 512x512 and the 5 smaller levels at 1 byte per pixel
  static const uint8_t kEnd[4] = {0xAD, 0xDE, 0xAD, 0xDE};
  const size_t h = size_t(found - d.begin()) + name.size() + 9;
  auto be16 = [&](size_t at) { return d[at] << 8 | d[at + 1]; };
  if (h + 32 + kPixels + 4 > d.size() || d[h + 1] != 8 ||
      (uint32_t(be16(h + 2)) << 16 | uint32_t(be16(h + 4))) != 24 || d[h + 6] != kLevels - 1 ||
      be16(h + 7) != kSize || be16(h + 9) != kSize ||
      !std::equal(kEnd, kEnd + 4, d.begin() + h + 32 + kPixels)) {
    *error = "controller picture: unexpected format";
    return false;
  }
  uint8_t* const levels = d.data() + h + 32;

  // The full-size level's top rows: what is callout, what is controller.
  std::vector<uint8_t> callout(kTop * kSize), body(kTop * kSize);
  std::vector<int> body_alpha(kTop * kSize);
  std::vector<dxt5::Rgb> body_color(kTop * kSize);
  size_t callout_pixels = 0;
  for (int by = 0; by < kTop / 4; ++by) {
    for (int bx = 0; bx < kSize / 4; ++bx) {
      dxt5::Block blk;
      blk.Load(levels + (size_t(by) * (kSize / 4) + bx) * 16);
      int alpha[16];
      dxt5::Rgb color[16];
      blk.Decode(alpha, color);
      for (int p = 0; p < 16; ++p) {
        const size_t i = size_t(by * 4 + p / 4) * kSize + bx * 4 + p % 4;
        if (alpha[p] == 0) continue;
        if (color[p].r - color[p].b >= 30) {
          body[i] = 1;
          body_alpha[i] = alpha[p];
          body_color[i] = color[p];
        } else {
          callout[i] = 1;
          ++callout_pixels;
        }
      }
    }
  }
  if (callout_pixels < 1000) {
    *error = "controller picture: no callout";
    return false;
  }
  auto any = [&](const std::vector<uint8_t>& mask, int x0, int y0, int x1, int y1) {
    for (int y = std::max(0, y0); y < std::min(kTop, y1); ++y) {
      for (int x = std::max(0, x0); x < std::min(kSize, x1); ++x) {
        if (mask[size_t(y) * kSize + x]) return true;
      }
    }
    return false;
  };

  size_t offset = 0, cleared = 0;
  for (int level = 0; level < kLevels; ++level) {
    const int size = kSize >> level, blocks = size / 4, s = 1 << level, rows = kTop >> level;
    for (int by = 0; by * 4 < rows; ++by) {
      for (int bx = 0; bx < blocks; ++bx) {
        uint8_t* stored = levels + offset + (size_t(by) * blocks + bx) * 16;
        dxt5::Block blk;
        blk.Load(stored);
        int alpha[16];
        dxt5::Rgb color[16];
        blk.Decode(alpha, color);
        bool alpha_changed = false, color_changed = false;
        for (int p = 0; p < 16; ++p) {
          const int x = bx * 4 + p % 4, y = by * 4 + p / 4;
          if (y >= rows || alpha[p] == 0) continue;
          if (!any(callout, (x - 1) * s, (y - 1) * s, (x + 2) * s, (y + 2) * s)) continue;
          if (!any(body, x * s, y * s, (x + 1) * s, (y + 1) * s)) {
            alpha[p] = 0;
            alpha_changed = true;
            ++cleared;
          } else if (level > 0 && any(callout, x * s, y * s, (x + 1) * s, (y + 1) * s)) {
            // The controller's share of this pixel's area.
            long sum_a = 0, r = 0, g = 0, b = 0;
            for (int yy = y * s; yy < (y + 1) * s; ++yy) {
              for (int xx = x * s; xx < (x + 1) * s; ++xx) {
                const size_t i = size_t(yy) * kSize + xx;
                if (!body[i]) continue;
                sum_a += body_alpha[i];
                r += long(body_color[i].r) * body_alpha[i];
                g += long(body_color[i].g) * body_alpha[i];
                b += long(body_color[i].b) * body_alpha[i];
              }
            }
            alpha[p] = int((sum_a + s * s / 2) / (s * s));
            color[p] = {int((r + sum_a / 2) / sum_a), int((g + sum_a / 2) / sum_a),
                        int((b + sum_a / 2) / sum_a)};
            alpha_changed = color_changed = true;
          }
        }
        if (!alpha_changed) continue;
        blk.EncodeAlpha(alpha);
        if (color_changed) blk.EncodeColor(alpha, color);
        blk.Store(stored);
      }
    }
    offset += size_t(blocks) * blocks * 16;
  }
  if (cleared < callout_pixels) {
    *error = "controller picture: callout not cleared";
    return false;
  }
  return milo.Repack(&file, error);
}

// 1.1.0: the game's button prompts with Switch buttons. Its prompts (the menus' help bar, a few
// texts) are drawn with a font whose letters are pictures: icons_buttons.font in
// ui/resource/button_icon.milo and its copy in buttons_envon.milo, 20 letters in 85x85 cells of a
// 512x512 DXT5 picture (6 a row), in this order:
//   A B X Y      the Xbox 360 pad's face buttons (a player on a plain pad: vocals)
//   g r b y      the guitar's green, red, blue and yellow frets (guitar and bass players)
//   1 2 3 4      the drum kit's green, red, blue and yellow pads (drummers)
//   R S F s G    right bumper, Start, the kick pedal, Back, the whammy bar
//   D d 0        empty
// Each cell the options name gets the picture of that Switch button (src/switch_button_glyphs.h,
// original drawings); the smaller levels are made again from the full-size one.
bool SwitchButtonGlyphs(std::vector<uint8_t>& file, const std::array<std::string, 20>& glyphs,
                        std::string* error) {
  hx::Milo milo;
  if (!milo.Parse(file, error)) return false;
  std::vector<uint8_t>& d = milo.data;
  const std::string_view name = "../image/icons_buttons_xbox.bmp";
  const auto found = std::search(d.begin(), d.end(), name.begin(), name.end());
  if (found == d.end() || std::search(found + 1, d.end(), name.begin(), name.end()) != d.end()) {
    *error = "button pictures not found";
    return false;
  }
  constexpr int kSize = 512, kLevels = 6, kCell = 85, kPerRow = 6;
  constexpr size_t kPixels = 349440;  // 512x512 and the 5 smaller levels at 1 byte per pixel
  static const uint8_t kEnd[4] = {0xAD, 0xDE, 0xAD, 0xDE};
  const size_t h = size_t(found - d.begin()) + name.size() + 9;
  auto be16 = [&](size_t at) { return d[at] << 8 | d[at + 1]; };
  if (h + 32 + kPixels + 4 > d.size() || d[h + 1] != 8 ||
      (uint32_t(be16(h + 2)) << 16 | uint32_t(be16(h + 4))) != 24 || d[h + 6] != kLevels - 1 ||
      be16(h + 7) != kSize || be16(h + 9) != kSize ||
      !std::equal(kEnd, kEnd + 4, d.begin() + h + 32 + kPixels)) {
    *error = "button pictures: unexpected format";
    return false;
  }
  // The font's letters (big-endian UTF-16 after their count) and its cell size (two big-endian
  // floats 20 and 16 bytes before them): 85 x 85 for "ABXYgrby1234RSFsGDd0".
  static const char kLetters[] = "ABXYgrby1234RSFsGDd0";
  std::vector<uint8_t> letters;
  for (const char* c = kLetters; *c; ++c) {
    letters.push_back(0);
    letters.push_back(uint8_t(*c));
  }
  const auto at = std::search(d.begin(), d.end(), letters.begin(), letters.end());
  if (at == d.end() || at - d.begin() < 20) {
    *error = "button pictures: letters not found";
    return false;
  }
  const size_t li = size_t(at - d.begin());
  auto bef = [&](size_t off) {
    const uint32_t v = uint32_t(d[li - off]) << 24 | uint32_t(d[li - off + 1]) << 16 |
                       uint32_t(d[li - off + 2]) << 8 | uint32_t(d[li - off + 3]);
    float f;
    std::memcpy(&f, &v, sizeof(f));
    return f;
  };
  if (bef(20) != float(kCell) || bef(16) != float(kCell) ||
      (uint32_t(d[li - 4]) << 24 | uint32_t(d[li - 3]) << 16 | uint32_t(d[li - 2]) << 8 | d[li - 1]) !=
          20u) {
    *error = "button pictures: unexpected cell size";
    return false;
  }
  uint8_t* const levels = d.data() + h + 32;

  // The full-size level, decoded.
  std::vector<std::array<int, 4>> rgba(size_t(kSize) * kSize);
  for (int by = 0; by < kSize / 4; ++by) {
    for (int bx = 0; bx < kSize / 4; ++bx) {
      dxt5::Block blk;
      blk.Load(levels + (size_t(by) * (kSize / 4) + bx) * 16);
      int alpha[16];
      dxt5::Rgb color[16];
      blk.Decode(alpha, color);
      for (int p = 0; p < 16; ++p) {
        rgba[size_t(by * 4 + p / 4) * kSize + bx * 4 + p % 4] = {color[p].r, color[p].g,
                                                                 color[p].b, alpha[p]};
      }
    }
  }
  // The new pictures, each in its cell: "NAME@TINT" (switch_button_glyphs.h): the glyph's three
  // layers over each other, its body multiplied by the tint.
  int replaced = 0;
  for (int c = 0; c < 20; ++c) {
    if (glyphs[c].empty()) continue;
    const size_t at_sign = glyphs[c].find('@');
    const std::string gname = glyphs[c].substr(0, at_sign);
    const std::string tname = at_sign == std::string::npos ? "cream" : glyphs[c].substr(at_sign + 1);
    const tbrb::glyphs::Glyph* g = nullptr;
    for (const auto& k : tbrb::glyphs::kGlyphs) {
      if (gname == k.name) g = &k;
    }
    const tbrb::glyphs::Tint* tint = nullptr;
    for (const auto& k : tbrb::glyphs::kTints) {
      if (tname == k.name) tint = &k;
    }
    if (!g || !tint) {
      *error = "button pictures: no picture for " + glyphs[c];
      return false;
    }
    const size_t layer = size_t(kCell) * kCell * 4;
    std::vector<uint8_t> pic(layer * 3);
    uLongf len = uLongf(pic.size());
    if (uncompress(pic.data(), &len, g->data, uLong(g->size)) != Z_OK || len != pic.size()) {
      *error = "button pictures: damaged picture " + glyphs[c];
      return false;
    }
    const int tints[3] = {tint->r, tint->g, tint->b};
    const int x0 = (c % kPerRow) * kCell, y0 = (c / kPerRow) * kCell;
    for (int y = 0; y < kCell; ++y) {
      for (int x = 0; x < kCell; ++x) {
        const size_t i = (size_t(y) * kCell + x) * 4;
        double acc[4] = {0, 0, 0, 0};  // premultiplied
        for (int l = 0; l < 3; ++l) {
          const uint8_t* p = &pic[l * layer + i];
          const double a = p[3] / 255.0;
          for (int k = 0; k < 3; ++k) {
            const int v = l == 1 ? p[k] * tints[k] / 255 : p[k];
            acc[k] = v * a + acc[k] * (1.0 - a);
          }
          acc[3] = a + acc[3] * (1.0 - a);
        }
        std::array<int, 4> out = {0, 0, 0, 0};
        if (acc[3] > 0) {
          for (int k = 0; k < 3; ++k) out[k] = std::clamp(int(acc[k] / acc[3] + 0.5), 0, 255);
          out[3] = std::clamp(int(acc[3] * 255.0 + 0.5), 0, 255);
        }
        rgba[size_t(y0 + y) * kSize + x0 + x] = out;
      }
    }
    ++replaced;
  }
  // Every level from the full-size one (alpha-weighted 2x2 averages), encoded again.
  std::vector<std::array<int, 4>> level = rgba;
  size_t offset = 0;
  for (int lv = 0; lv < kLevels; ++lv) {
    const int size = kSize >> lv, blocks = size / 4;
    if (lv > 0) {
      std::vector<std::array<int, 4>> next(size_t(size) * size);
      const int prev = size * 2;
      for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
          int a = 0, r = 0, gg = 0, b = 0;
          for (int k = 0; k < 4; ++k) {
            const auto& q = level[size_t(y * 2 + k / 2) * prev + x * 2 + k % 2];
            a += q[3];
            r += q[0] * q[3];
            gg += q[1] * q[3];
            b += q[2] * q[3];
          }
          next[size_t(y) * size + x] = a ? std::array<int, 4>{r / a, gg / a, b / a, (a + 2) / 4}
                                          : std::array<int, 4>{0, 0, 0, 0};
        }
      }
      level = std::move(next);
    }
    for (int by = 0; by < blocks; ++by) {
      for (int bx = 0; bx < blocks; ++bx) {
        int alpha[16];
        dxt5::Rgb color[16];
        for (int p = 0; p < 16; ++p) {
          const auto& q = level[size_t(by * 4 + p / 4) * size + bx * 4 + p % 4];
          alpha[p] = q[3];
          color[p] = {q[0], q[1], q[2]};
        }
        dxt5::Block blk;
        blk.EncodeAlpha(alpha);
        blk.EncodeColor(alpha, color);
        blk.Store(levels + offset + (size_t(by) * blocks + bx) * 16);
      }
    }
    offset += size_t(blocks) * blocks * 16;
  }
  if (!replaced) {
    *error = "button pictures: nothing to change";
    return false;
  }
  return milo.Repack(&file, error);
}

bool PatchLocale(hx::Node& root, size_t language, std::string* error) {
  std::set<std::string> have;
  for (const hx::Node& n : root.items) {
    if (n.type == hx::kArray && !n.items.empty() && n.items[0].type == hx::kSymbol) {
      have.insert(n.items[0].s);
    }
  }
  for (const Text& t : kTexts) {
    if (have.count(t.token)) {
      *error = std::string("locale: already has ") + t.token;
      return false;
    }
    const char* texts[] = {t.eng, t.fre, t.deu, t.esl, t.ita};
    hx::Node s;
    s.type = hx::kString;
    s.s = texts[language];
    root.items.push_back(hx::Node::Arr(hx::kArray, {hx::Node::Sym(t.token), s}));
  }
  return true;
}

}  // namespace

bool Build(const std::vector<uint8_t>& header, const ReadArchive& read, const Options& options,
           Result* out, std::string* error) {
  hx::ArkHeader hdr;
  if (!hdr.Parse(header, error)) return false;
  if (hdr.sizes.empty() || hdr.paths.size() != hdr.sizes.size()) {
    *error = "archive header: archive list";
    return false;
  }

  struct Target {
    std::string path;
    std::function<bool(hx::Node&, std::string*)> patch;
  };
  auto both = [options](auto settings, auto offline) {
    return [options, settings, offline](hx::Node& root, std::string* e) {
      return (!options.offline_menus || offline(root, e)) &&
             (!options.settings_menu || settings(root, e));
    };
  };
  std::vector<Target> targets;
  if (options.settings_menu || options.offline_menus) {
    targets.push_back({"config/gen/main_menu.dtb", both(PatchMainMenu, OfflineMainMenu)});
    targets.push_back({"ui/main/gen/main.dtb", both(PatchMainScript, OfflineMainScript)});
#if defined(TBRB_PC_TEST)
    if (std::getenv("TBRB_TEST_UI_LOG")) {
      // PC test: the main menu's choices by name ("ui test: main quickplay").
      auto main_patch = targets.back().patch;
      targets.back().patch = [main_patch](hx::Node& root, std::string* e) {
        if (!main_patch(root, e)) return false;
        for (hx::Node& n : root.items) {
          if (!n.Heads("new") || n.items.size() < 3 || !n.items[2].IsSym("main_panel")) continue;
          for (hx::Node& h : n.items) {
            if (!h.Heads("SELECT_MSG") || h.items.size() < 2 || !h.items[1].Heads("do")) continue;
            hx::Node snippet;
            if (!hx::ParseDta("({printf tbrb test_log main $name {localize $name}})", &snippet, e)) return false;
            h.items[1].items.insert(h.items[1].items.begin() + 2, snippet.items[0].items[0]);
            return true;
          }
        }
        *e = "main: main_panel SELECT_MSG not found";
        return false;
      };
    }
#endif
  }
  for (size_t k = 0; k < std::size(kLocales); ++k) {
    targets.push_back({std::string("ui/locale/") + kLocales[k] + "/gen/locale.dtb",
                       both([k](hx::Node& root, std::string* e) { return PatchLocale(root, k, e); },
                            OfflineLocale)});
  }
  if (options.offline_menus) {
    targets.push_back({"config/gen/modes.dtb", OfflineModes});
    targets.push_back({"config/gen/tips.dtb", OfflineTips});
    targets.push_back({"ui/options/gen/options_global.dtb", OfflineGlobalOptions});
    targets.push_back({"ui/main/gen/main_dialogs.dtb", OfflineMainDialogs});
    targets.push_back({"ui/song_select/gen/song_select.dtb", OfflineSongSelect});
  }
#if defined(TBRB_PC_TEST)
  if (std::getenv("TBRB_TEST_FIRST_TIME_VOCALS")) {
    targets.push_back({"ui/splash/gen/splash.dtb", TestFirstTimeVocals});
  }
  if (std::getenv("TBRB_TEST_UI_LOG")) {
    targets.push_back({"ui/gen/ui.dtb", TestUiLog});
    targets.push_back({"ui/matchmaking/gen/matchmaking.dtb", TestMatchmakingLog});
  }
#endif
  // The song's screen entered and left (the input layer's "a song is on", 1.1.0).
  if (options.song_events) {
    targets.push_back({"ui/gen/game.dtb", SongScreens});
    targets.push_back({"ui/pause/gen/pause.dtb", SongMenuPause});
  }
  // Added to the patches already made of a file, or on its own.
  auto add = [&targets](const std::string& path, std::function<bool(hx::Node&, std::string*)> patch) {
    for (Target& t : targets) {
      if (t.path != path) continue;
      auto before = t.patch;
      t.patch = [before, patch](hx::Node& root, std::string* e) { return before(root, e) && patch(root, e); };
      return;
    }
    targets.push_back({path, std::move(patch)});
  };
  if (options.settings_menu) {
    add("ui/matchmaking/gen/matchmaking.dtb", PatchLobbyShortcut);
  }
  if (options.theater) {
    // The main menu has six entries (QUICKPLAY, STORY, TRAINING, OPTIONS, EXTRAS, MUSIC STORE),
    // SETTINGS adds one and the offline menus take MUSIC STORE away.
    const bool top = 6 + (options.settings_menu ? 1 : 0) - (options.offline_menus ? 1 : 0) <
                     int(kMainMenuButtons);
    add("config/gen/main_menu.dtb",
        [top](hx::Node& root, std::string* e) { return TheaterMainMenu(root, top, e); });
    add("ui/main/gen/main.dtb",
        [top](hx::Node& root, std::string* e) { return TheaterMainScript(root, top, e); });
    add("config/gen/modes.dtb", TheaterModes);
    add("ui/gen/game.dtb", TheaterSongScreens);
    add("ui/pause/gen/pause.dtb", TheaterPause);
  }
  if (options.rumble_events) {
    add("ui/track/gen/gem_smasher.dtb", RumbleSmasher);
    add("config/gen/player.dtb", RumblePlayer);
  }
  if (options.theater) {
    // Theater Mode without gameplay sounds (after the rumble events: the same player file).
    add("ui/track/gen/band_power_meter.dtb", TheaterPowerMeter);
    add("config/gen/player.dtb", TheaterPlayer);
    add("world/gen/crowd_audio.dtb", TheaterCrowd);
  }
  // Other files (not scripts, so not in the checksum table).
  struct FileTarget {
    std::string path;
    std::function<bool(std::vector<uint8_t>&, std::string*)> patch;
  };
  std::vector<FileTarget> file_targets;
  if (options.offline_menus) {
    file_targets.push_back({"ui/splash/gen/first_time_vocals_keep.milo_xbox", OfflineVocalsIntro});
  }
  if (std::any_of(options.button_glyphs.begin(), options.button_glyphs.end(),
                  [](const std::string& g) { return !g.empty(); })) {
    auto glyphs = [options](std::vector<uint8_t>& f, std::string* e) {
      return SwitchButtonGlyphs(f, options.button_glyphs, e);
    };
    file_targets.push_back({"ui/resource/gen/button_icon.milo_xbox", glyphs});
    file_targets.push_back({"ui/resource/gen/buttons_envon.milo_xbox", glyphs});
  }
  if (targets.empty()) {
    *error = "nothing to change";
    return false;
  }

  const size_t last = hdr.sizes.size() - 1;
  out->last_archive = hdr.paths[last];
  out->last_archive_size = hdr.sizes[last];
  out->appended.clear();
  out->files.clear();
  out->plain.clear();
  const uint64_t append_at = hdr.ArchiveStart(last) + hdr.sizes[last];

  for (const Target& t : targets) {
    const hx::ArkEntry* entry = hdr.Find(t.path);
    if (!entry || entry->unpacked != 0) {
      *error = t.path + ": not in the archive (or packed)";
      return false;
    }
    // Which archive file holds it.
    size_t index = 0;
    while (index < last && entry->offset >= hdr.ArchiveStart(index + 1)) ++index;
    std::vector<uint8_t> raw;
    if (!read(hdr.paths[index], entry->offset - hdr.ArchiveStart(index), entry->size, &raw) ||
        raw.size() != entry->size) {
      *error = t.path + ": read failed";
      return false;
    }
    // The game's .dtb files are encrypted. A key whose low byte is 0x01 makes an encrypted file
    // start like a plain one, so the bytes decide: decrypted first, as they are first.
    const uint32_t key = hx::CryptKey(raw.data(), raw.size());
    bool encrypted = true;
    std::vector<uint8_t> plain = hx::Decrypt(raw.data(), raw.size());
    hx::Node root;
    std::string e;
    if (!hx::ParseDtb(plain, &root, &e)) {
      encrypted = false;
      plain = raw;
      if (!hx::ParseDtb(plain, &root, &e)) {
        *error = t.path + ": " + e;
        return false;
      }
    }
#if defined(TBRB_PC_TEST)
    // PC test only: $TBRB_TEST_MENU_PATCH = "none" copies the files unchanged (to tell the way they
    // are served apart from what is in them), or names the files to change ("main_menu,main").
    const char* only = std::getenv("TBRB_TEST_MENU_PATCH");
    const bool skip = only && std::string(only).find(t.path.substr(t.path.rfind('/') + 1, t.path.size() - t.path.rfind('/') - 5)) == std::string::npos;
#else
    const bool skip = false;
#endif
    if (!skip && !t.patch(root, &e)) {
      *error = t.path + ": " + e;
      return false;
    }
    std::vector<uint8_t> patched = hx::WriteDtb(root);
    out->plain.emplace_back(t.path, patched);
    if (encrypted) patched = hx::Encrypt(patched, key);
    out->files.push_back({t.path, hx::Sha1(raw.data(), raw.size()),
                          hx::Sha1(patched.data(), patched.size())});
    // Appended at the end of the last archive file, 16-byte aligned like the game's files.
    while (out->appended.size() % 16) out->appended.push_back(0);
    const uint64_t offset = append_at + out->appended.size();
    out->appended.insert(out->appended.end(), patched.begin(), patched.end());
    hdr.SetEntry(*entry, offset, uint32_t(patched.size()));
  }
  for (const FileTarget& t : file_targets) {
    const hx::ArkEntry* entry = hdr.Find(t.path);
    if (!entry || entry->unpacked != 0) {
      *error = t.path + ": not in the archive (or packed)";
      return false;
    }
    size_t index = 0;
    while (index < last && entry->offset >= hdr.ArchiveStart(index + 1)) ++index;
    std::vector<uint8_t> bytes;
    if (!read(hdr.paths[index], entry->offset - hdr.ArchiveStart(index), entry->size, &bytes) ||
        bytes.size() != entry->size) {
      *error = t.path + ": read failed";
      return false;
    }
#if defined(TBRB_PC_TEST)
    const char* only = std::getenv("TBRB_TEST_MENU_PATCH");
    const bool skip = only && std::string(only).find(t.path.substr(t.path.rfind('/') + 1, t.path.find('.', t.path.rfind('/')) - t.path.rfind('/') - 1)) == std::string::npos;
#else
    const bool skip = false;
#endif
    std::string e;
    if (!skip && !t.patch(bytes, &e)) {
      *error = t.path + ": " + e;
      return false;
    }
    out->plain.emplace_back(t.path, bytes);
    while (out->appended.size() % 16) out->appended.push_back(0);
    const uint64_t offset = append_at + out->appended.size();
    out->appended.insert(out->appended.end(), bytes.begin(), bytes.end());
    hdr.SetEntry(*entry, offset, uint32_t(bytes.size()));
  }
  const uint64_t new_size = uint64_t(hdr.sizes[last]) + out->appended.size();
  if (new_size > 0xFFFFFFFFull) {
    *error = "last archive too large";
    return false;
  }
  hdr.SetArchiveSize(last, uint32_t(new_size));
  out->header = hdr.Encrypted();
  if (out->header.size() != header.size()) {
    *error = "header size changed";
    return false;
  }
  return true;
}

bool FindChecksums(const uint8_t* image, size_t size, uint32_t image_base, const Result& result,
                   std::vector<ChecksumWrite>* writes, std::string* error) {
  writes->clear();
  for (const Changed& c : result.files) {
    const std::string name = "./" + c.path;
    bool found = false;
    // The name, NUL-terminated, anywhere in the image.
    for (size_t at = 0; !found && at + name.size() < size; ++at) {
      at = size_t(std::search(image + at, image + size, name.begin(), name.end()) - image);
      if (at + name.size() >= size) break;
      if (image[at + name.size()] != 0) continue;
      const uint32_t name_address = image_base + uint32_t(at);
      const uint8_t ref[4] = {uint8_t(name_address >> 24), uint8_t(name_address >> 16),
                              uint8_t(name_address >> 8), uint8_t(name_address)};
      // Entries that point to it and hold the file's current SHA-1.
      for (size_t e = 0;; ++e) {
        e = size_t(std::search(image + e, image + size, ref, ref + 4) - image);
        if (e + 24 > size) break;
        if (e % 4 == 0 && std::equal(c.old_sha1.begin(), c.old_sha1.end(), image + e + 4)) {
          writes->push_back({image_base + uint32_t(e + 4), c.new_sha1});
          found = true;
          break;
        }
      }
    }
    if (!found) {
      *error = "no checksum entry for " + c.path;
      writes->clear();
      return false;
    }
  }
  return true;
}

}  // namespace tbrb::menu
