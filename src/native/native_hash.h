// SPDX-License-Identifier: GPL-3.0-or-later
//
// Change detection for guest data the native renderer copies (textures and
// vertex buffers).
//
// Hashing every byte of everything a frame uses was half of the renderer's CPU
// time in Free Skate. Most of that data never changes after loading, so once a
// range has been identical for kStableChecks full hashes it is checked each
// frame by hashing a few small samples spread over it, and hashed in full only
// one frame in kFullEvery (staggered, so the full hashes do not all land on the
// same frame). A change the samples miss is picked up by the next full hash,
// at most kFullEvery frames later. The emulated path trusts stable guest pages
// the same way (sampled page hashing in the SDK's shared memory).
//
// Ranges unchanged for kTrustedChecks checks are only sampled one frame in
// kTrustedEvery: each sample is a cache miss on guest memory, and with a few
// thousand ranges in a frame the sampling alone cost milliseconds. A change
// to such a range shows up at most kTrustedEvery frames late.

#pragma once

#include <algorithm>
#include <cstddef>
#include <bit>
#include <cstdint>
#include <vector>

#include <xxhash.h>

namespace tbrb::native {

class ChangeDetector {
 public:
  static constexpr uint32_t kStableChecks = 8;
  // 12, not 32: until trusted, a texture's lookup runs in full every frame,
  // and a busy scene's thousands of textures stayed on that path for a second
  // after appearing (15 ms of texture lookups in 3000-draw frames).
  static constexpr uint32_t kTrustedChecks = 12;
  static constexpr uint64_t kFullEvery = 16;
  static constexpr uint64_t kTrustedEvery = 8;

  // Returns the content hash of [data, data + size), hashing it all only when
  // needed. `stagger` spreads the checks over frames.
  //
  // When the next look is due is kept as a frame number. It was once taken from
  // the frame count itself ("this frame plus the stagger is a multiple of 8"):
  // for data looked up only every second frame, as a stage's is while the game
  // draws the stage every second frame, half of the ranges never met such a
  // frame, and once trusted they were never looked at again. The next song's
  // stage, loaded into the same memory, was drawn with the last one's pictures
  // and shapes for as long as it lasted, a few more after each song.

  // The last frame, from `frame` on, whose Check is certain to return the hash
  // it returned for `frame` without looking at the data: `frame` itself
  // unless the content is trusted.
  uint64_t TrustedUntil(uint64_t frame) const {
    return next_look_ > frame ? next_look_ - 1 : frame;
  }

  uint64_t Check(const uint8_t* data, size_t size, uint64_t frame, uint64_t stagger,
                 uint64_t& bytes_hashed) {
    if (checked_ && frame < next_look_ && frame >= last_frame_) {
      last_frame_ = frame;
      return hash_;
    }
    const bool returned = checked_ && frame > last_frame_ + kFullEvery;
    last_frame_ = frame;
    const uint64_t sample = Sample(data, size);
    if (checked_ && unchanged_ >= StableChecks() && sample == sample_) {
      // Back after a while, as when the camera cuts: many ranges at once, so
      // their full hashes are spread over the next frames.
      if (returned) next_full_ = frame + 1 + stagger % kFullEvery;
      if (frame < next_full_) {
        if (unchanged_ < TrustedChecks()) {
          ++unchanged_;
          if (unchanged_ >= TrustedChecks()) next_look_ = frame + 1 + stagger % kTrustedEvery;
        } else {
          next_look_ = frame + kTrustedEvery;
        }
        bytes_hashed += kSamples * kSampleBytes;
        return hash_;
      }
    }
    const uint64_t hash = XXH3_64bits(data, size);
    bytes_hashed += size;
    if (hash == hash_ && checked_) {
      if (unchanged_ < TrustedChecks()) ++unchanged_;
    } else {
      if (checked_ && changes_ < 0xFFFF) ++changes_;
      unchanged_ = 0;
    }
    // The first full hash once stable is spread too: what loads together would
    // otherwise be hashed in full together from then on.
    next_full_ = frame + (unchanged_ == StableChecks() ? 1 + stagger % kFullEvery : kFullEvery);
    next_look_ = unchanged_ >= TrustedChecks() ? frame + kTrustedEvery : 0;
    hash_ = hash;
    sample_ = sample;
    checked_ = true;
    return hash;
  }

 private:
  static constexpr size_t kSamples = 8;
  static constexpr size_t kSampleBytes = 64;

  static uint64_t Sample(const uint8_t* data, size_t size) {
    if (size <= kSamples * kSampleBytes * 2) {
      return XXH3_64bits(data, size);
    }
    uint64_t hash = size;
    size_t step = (size - kSampleBytes) / (kSamples - 1);
    for (size_t i = 0; i < kSamples; ++i) {
      hash = XXH3_64bits_withSeed(data + i * step, kSampleBytes, hash);
    }
    return hash;
  }

  // Data that changed before was once kept on full checks for 10 s after: it
  // made every texture a level loads into reused memory hash in full every
  // frame (7% of the ring thread), and the cutscene it was meant for turned
  // out to be decoded correctly into textures that do reach the renderer.
  //
  // Video is the case that needs it, though. A Bink frame redraws the planes
  // in place, and where only a small part of the picture moves (the icons of
  // TBRB's title screen) the eight 64-byte samples see no change: the 0.0.6
  // log had the Y, U and V planes uploaded 23 times in 10 s, so the video
  // jumped ahead in steps and the planes came from different frames (wrong
  // colours on what moved). Data that has changed kDynamicChanges times is
  // hashed in full every frame until it has stayed the same for
  // kDynamicHold checks; textures loaded once into reused memory change once
  // or twice and keep the cheap path.
  static constexpr uint32_t kDynamicChanges = 3;
  static constexpr uint32_t kDynamicHold = 150;
  bool Dynamic() const { return changes_ >= kDynamicChanges && unchanged_ < kDynamicHold; }
  uint32_t StableChecks() const { return Dynamic() ? kDynamicHold : kStableChecks; }
  uint32_t TrustedChecks() const { return Dynamic() ? kDynamicHold : kTrustedChecks; }

  uint64_t hash_ = 0;
  uint64_t sample_ = 0;
  uint32_t unchanged_ = 0;
  uint32_t changes_ = 0;
  uint64_t last_frame_ = 0;
  uint64_t next_look_ = 0;  // trusted: not even sampled before this frame
  uint64_t next_full_ = 0;  // sampled only before this frame
  bool checked_ = false;
};

// A hash map for 64-bit keys that are already hashes or unique numbers:
// open addressing with linear probing in one array. std::unordered_map's node
// per entry cost a cache miss or two per lookup, and the renderer does several
// lookups per draw. ~0 is reserved as the empty key. Growing moves the values,
// so references from operator[] last only until the next insertion.
template <typename V>
class FlatMap64 {
 public:
  static constexpr uint64_t kEmpty = ~uint64_t(0);

  const V* find(uint64_t key) const { return const_cast<FlatMap64*>(this)->find(key); }

  V* find(uint64_t key) {
    if (!capacity_) return nullptr;
    size_t i = Slot(key);
    while (true) {
      if (keys_[i] == key) return &values_[i];
      if (keys_[i] == kEmpty) return nullptr;
      i = (i + 1) & (capacity_ - 1);
    }
  }

  V& operator[](uint64_t key) {
    if ((size_ + 1) * 2 > capacity_) {
      Grow();
    }
    size_t i = Slot(key);
    while (true) {
      if (keys_[i] == key) return values_[i];
      if (keys_[i] == kEmpty) {
        keys_[i] = key;
        values_[i] = V();
        ++size_;
        return values_[i];
      }
      i = (i + 1) & (capacity_ - 1);
    }
  }

  size_t size() const { return size_; }

  void clear() {
    std::fill(keys_.begin(), keys_.end(), kEmpty);
    size_ = 0;
  }

 private:
  // The top bits of the product: a product bit depends only on the key bits
  // at or below it, so the middle bits used before ignored the high half of
  // keys like (address << 32 | size), and every vertex buffer of one size
  // probed the same chain.
  size_t Slot(uint64_t key) const {
    uint64_t h = key * 0x9E3779B97F4A7C15ull;
    return size_t(h >> shift_);
  }

  void Grow() {
    size_t new_capacity = capacity_ ? capacity_ * 2 : 1024;
    std::vector<uint64_t> old_keys = std::move(keys_);
    std::vector<V> old_values = std::move(values_);
    keys_.assign(new_capacity, kEmpty);
    values_.assign(new_capacity, V());
    capacity_ = new_capacity;
    shift_ = 64 - uint32_t(std::countr_zero(uint64_t(new_capacity)));
    size_ = 0;
    for (size_t i = 0; i < old_keys.size(); ++i) {
      if (old_keys[i] != kEmpty) {
        (*this)[old_keys[i]] = std::move(old_values[i]);
      }
    }
  }

  std::vector<uint64_t> keys_;
  std::vector<V> values_;
  size_t capacity_ = 0;
  size_t size_ = 0;
  uint32_t shift_ = 64;
};

}  // namespace tbrb::native
