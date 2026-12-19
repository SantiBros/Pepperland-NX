// A song's guitar and bass notes, from its own chart (the song's .mid, as Rock Band reads it), for
// the auto strum (tbrb_strum.h): which frets the next note needs, so a chord waits for all its
// frets and a single note strums at once.
//
// Rock Band's format: a track per part ("PART GUITAR", "PART BASS"), and in it one MIDI note number
// per fret and difficulty: Easy 60-64, Medium 72-76, Hard 84-88, Expert 96-100 (green to orange).
// Notes that start together are a chord. Times come from the tempo map in the first track.
// No SDK here, so the checks in tools/checks build it on the PC.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace tbrb::chart {

struct Gem {
  int32_t ms = 0;     // the note's time in the song, in milliseconds
  uint8_t frets = 0;  // bit 0 green ... bit 4 orange
  int32_t end_ms = 0;  // where its longest fret's note ends (a sustain is held until about then)
};

// The gems of a part ("guitar" or "bass") at a difficulty (0 easy, 1 medium, 2 hard, 3 expert),
// in time order. False, with why, if the file is not a chart or has no such part.
bool Parse(const uint8_t* data, size_t size, const std::string& part, int difficulty,
           std::vector<Gem>* gems, std::string* error);

// 0-3 from the game's difficulty symbol ("easy" ... "expert"); -1 for anything else.
int DifficultyIndex(const std::string& symbol);

}  // namespace tbrb::chart
