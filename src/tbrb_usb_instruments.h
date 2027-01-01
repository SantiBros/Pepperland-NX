// Real guitars and drums over USB (tbrb_usb_instruments.cpp).
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "tbrb_instrument_reports.h"

void TbrbUsbInstrumentsStart();
void TbrbUsbInstrumentsStop();
// The instrument this player has on USB, if any, as the game reads it.
bool TbrbUsbInstrument(uint32_t slot, tbrb::instruments::State* out);
std::vector<std::string> TbrbUsbInstrumentLines();  // for the debug menu
