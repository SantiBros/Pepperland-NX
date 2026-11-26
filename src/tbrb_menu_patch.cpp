// The Settings menu's changes to the game's script files (see tbrb_menu_patch.h).

#include "tbrb_menu_patch.h"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <set>
#include <string_view>

#include "hx_data.h"

namespace tbrb::menu {

const std::vector<Setting>& Settings() {
  static const std::vector<Setting> settings = {
      {"tbrb_frame_rate", {"tbrb_fps_auto", "tbrb_fps_30", "tbrb_fps_60"}},
      {"tbrb_resolution",
       {"tbrb_res_dynamic", "tbrb_res_100", "tbrb_res_85", "tbrb_res_75", "tbrb_res_60"}},
      {"tbrb_brightness", {"tbrb_bright_high", "tbrb_bright_normal", "tbrb_bright_low"}},
      {"tbrb_volume",
       {"tbrb_vol_100", "tbrb_vol_85", "tbrb_vol_70", "tbrb_vol_55", "tbrb_vol_40", "tbrb_vol_25",
        "tbrb_vol_10"}},
      {"tbrb_language",
       {"tbrb_lang_auto", "tbrb_lang_english", "tbrb_lang_french", "tbrb_lang_german",
        "tbrb_lang_spanish", "tbrb_lang_italian"}},
      {"tbrb_controls_menu",
       {},
       {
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
           {"tbrb_strum", {"tbrb_on", "tbrb_off"}},
           {"tbrb_rumble", {"tbrb_on", "tbrb_off"}},
           {"tbrb_rumble_strength",
            {"tbrb_rumble_20", "tbrb_rumble_40", "tbrb_rumble_60", "tbrb_rumble_80",
             "tbrb_rumble_100"}},
       }},
      {"tbrb_system_menu",
       {},
       {
           {"tbrb_player_name", {"tbrb_name_profile", "tbrb_name_enter"}},
           {"tbrb_update", {}, {}, false, true},
           {"tbrb_update_check", {"tbrb_on", "tbrb_off"}},
       }},
  };
  return settings;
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
   (next FALSE)
   (back main_screen_3_popup)}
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

  // A fourth pop-up level after the third (the game's main menu stops at three).
  hx::Node* third = FindNew(root, "main_screen_3_popup");
  hx::Node* third_next = third ? FindHandler(*third, "next") : nullptr;
  if (!third_next || third_next->items.size() != 2 || !third_next->items[1].IsSym("FALSE") ||
      FindNew(root, "main_screen_4_popup")) {
    *error = "main.dta: main_screen_3_popup is not the last pop-up";
    return false;
  }
  third_next->items[1] = hx::Node::Sym("main_screen_4_popup");
  hx::Node fourth;
  if (!Parse(kFourthPopup, &fourth, &e)) {
    *error = "main.dta fourth pop-up: " + e;
    return false;
  }
  for (size_t k = 0; k < root.items.size(); ++k) {
    if (&root.items[k] == third) {
      root.items.insert(root.items.begin() + k + 1, std::move(fourth.items[0]));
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
#endif
  if (options.rumble_events) {
    targets.push_back({"ui/track/gen/gem_smasher.dtb", RumbleSmasher});
    targets.push_back({"config/gen/player.dtb", RumblePlayer});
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
