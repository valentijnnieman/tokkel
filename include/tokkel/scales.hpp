#pragma once

// Scales as MIDI notes, to play with note_frequency(int) (tokkel/synth.hpp).
//
// A scale is its steps above the root, in semitones, one octave of them
// (the root's octave not repeated). scale_note() walks it from a root MIDI
// note, any number of degrees up or down, so a melody can be written as
// degrees and moved to any key or scale:
//
//   // The third degree of D minor, an octave above D4: F5.
//   int midi = tokkel::scale_note(tokkel::scales::minor, 62, 2 + 7);
//   synth->play_note(tokkel::note_frequency(midi));
//
//   // A C major chord: C4, E4, G4.
//   for (int midi : tokkel::scale_chord(tokkel::scales::major, 60, 0))
//     synth->play_note(tokkel::note_frequency(midi));
//
//   // Something to pick on the next string after E4, in A minor.
//   std::minstd_rand random;
//   int next = tokkel::next_random_note(tokkel::scales::minor, 57, 64, random);

#include <array>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

namespace tokkel {

// The steps of a scale above its root, in semitones (0 first, all below 12).
template <std::size_t N> using Scale = std::array<int, N>;

namespace scales {
// Major and its modes.
inline constexpr Scale<7> major{0, 2, 4, 5, 7, 9, 11}; // ionian
inline constexpr Scale<7> dorian{0, 2, 3, 5, 7, 9, 10};
inline constexpr Scale<7> phrygian{0, 1, 3, 5, 7, 8, 10};
inline constexpr Scale<7> lydian{0, 2, 4, 6, 7, 9, 11};
inline constexpr Scale<7> mixolydian{0, 2, 4, 5, 7, 9, 10};
inline constexpr Scale<7> minor{0, 2, 3, 5, 7, 8, 10}; // natural minor, aeolian
inline constexpr Scale<7> locrian{0, 1, 3, 5, 6, 8, 10};

// Other minors.
inline constexpr Scale<7> harmonic_minor{0, 2, 3, 5, 7, 8, 11};
inline constexpr Scale<7> melodic_minor{0, 2, 3, 5, 7, 9, 11}; // going up

// Pentatonics and blues.
inline constexpr Scale<5> major_pentatonic{0, 2, 4, 7, 9};
inline constexpr Scale<5> minor_pentatonic{0, 3, 5, 7, 10};
inline constexpr Scale<6> blues{0, 3, 5, 6, 7, 10};

// Symmetric scales.
inline constexpr Scale<6> whole_tone{0, 2, 4, 6, 8, 10};
inline constexpr Scale<8> diminished{0, 2, 3, 5, 6, 8, 9, 11}; // whole-half
inline constexpr Scale<12> chromatic{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};

// Further afield.
inline constexpr Scale<7> phrygian_dominant{0, 1, 4, 5, 7, 8, 10};
inline constexpr Scale<7> hungarian_minor{0, 2, 3, 6, 7, 8, 11};
inline constexpr Scale<5> hirajoshi{0, 2, 3, 7, 8};
} // namespace scales

// A scale of any length, for one picked at run time (named_scales): its
// steps, as a Scale's. Points into the scale it was made from.
struct AnyScale {
  const int *steps = nullptr;
  std::size_t size = 0;
  constexpr const int *begin() const { return steps; }
  constexpr const int *end() const { return steps + size; }
};
template <std::size_t N> constexpr AnyScale any_scale(const Scale<N> &scale) {
  return {scale.data(), N};
}

// The scales above by name, as named in scales::.
struct NamedScale {
  const char *name;
  AnyScale scale;
};
inline constexpr std::array<NamedScale, 17> named_scales{{
    {"major", any_scale(scales::major)},
    {"dorian", any_scale(scales::dorian)},
    {"phrygian", any_scale(scales::phrygian)},
    {"lydian", any_scale(scales::lydian)},
    {"mixolydian", any_scale(scales::mixolydian)},
    {"minor", any_scale(scales::minor)},
    {"locrian", any_scale(scales::locrian)},
    {"harmonic_minor", any_scale(scales::harmonic_minor)},
    {"melodic_minor", any_scale(scales::melodic_minor)},
    {"major_pentatonic", any_scale(scales::major_pentatonic)},
    {"minor_pentatonic", any_scale(scales::minor_pentatonic)},
    {"blues", any_scale(scales::blues)},
    {"whole_tone", any_scale(scales::whole_tone)},
    {"diminished", any_scale(scales::diminished)},
    {"chromatic", any_scale(scales::chromatic)},
    {"phrygian_dominant", any_scale(scales::phrygian_dominant)},
    {"hungarian_minor", any_scale(scales::hungarian_minor)},
}};

// The index in named_scales of the scale called `name`, -1 if there's none.
inline int scale_index(const std::string &name) {
  for (std::size_t i = 0; i < named_scales.size(); ++i)
    if (name == named_scales[i].name)
      return static_cast<int>(i);
  return -1;
}

// "C", "F#", "Bb" (an octave digit after it is allowed, and ignored) -> its
// pitch class, 0 (C) to 11 (B); -1 when `name` isn't a note name.
inline int pitch_class(const std::string &name) {
  static constexpr int semitones[] = {9, 11, 0, 2, 4, 5, 7}; // A B C D E F G
  if (name.empty() || name[0] < 'A' || name[0] > 'G')
    return -1;
  int semitone = semitones[name[0] - 'A'];
  std::size_t index = 1;
  if (index < name.size() && (name[index] == '#' || name[index] == 'b'))
    semitone += name[index++] == '#' ? 1 : -1;
  for (; index < name.size(); ++index)
    if (name[index] < '0' || name[index] > '9')
      return -1;
  return (semitone + 12) % 12;
}

// The MIDI note `degree` steps of `scale` from `root` (a MIDI note: 60 is
// middle C). Degree 0 is the root; a scale's length up is the root an
// octave up, and negative degrees go down.
template <std::size_t N>
constexpr int scale_note(const Scale<N> &scale, int root, int degree) {
  const int n = static_cast<int>(N);
  int octave = degree >= 0 ? degree / n : -((-degree + n - 1) / n);
  return root + 12 * octave + scale[static_cast<std::size_t>(degree - octave * n)];
}

// `count` notes of `scale` from `root` up, starting at `from_degree`.
template <std::size_t N>
std::vector<int> scale_notes(const Scale<N> &scale, int root, int count, int from_degree = 0) {
  std::vector<int> notes;
  notes.reserve(count > 0 ? static_cast<std::size_t>(count) : 0);
  for (int i = 0; i < count; ++i)
    notes.push_back(scale_note(scale, root, from_degree + i));
  return notes;
}

// Whether MIDI note `midi` is in `scale` (a Scale or an AnyScale) on `root`
// (in any octave).
template <class Steps>
constexpr bool in_scale(const Steps &scale, int root, int midi) {
  const int step = ((midi - root) % 12 + 12) % 12;
  for (int s : scale)
    if (s == step)
      return true;
  return false;
}

// A random note of `scale` (a Scale or an AnyScale, on `root`) that a guitarist playing `note` could
// pick on the next string up without moving their hand: the next string is
// `string_interval` semitones higher (5, a fourth, as most strings of a
// guitar in standard tuning are; 4 from G to B), and the hand reaches
// `reach` frets either way of the fret it's on. `random` is any standard
// random engine (std::minstd_rand, std::mt19937, ...). If nothing in reach
// is in the scale, it's the note of the scale nearest the same fret.
template <class Steps, class Random>
int next_random_note(const Steps &scale, int root, int note, Random &random,
                     int string_interval = 5, int reach = 2) {
  const int fret = note + string_interval; // the same fret, one string up
  std::array<int, 64> candidates{};
  std::size_t found = 0;
  for (int midi = fret - reach; midi <= fret + reach && found < candidates.size(); ++midi)
    if (in_scale(scale, root, midi))
      candidates[found++] = midi;
  if (found == 0) {
    for (int away = reach + 1; away < 12; ++away) {
      if (in_scale(scale, root, fret - away))
        return fret - away;
      if (in_scale(scale, root, fret + away))
        return fret + away;
    }
    return fret; // an empty scale
  }
  std::uniform_int_distribution<std::size_t> pick(0, found - 1);
  return candidates[pick(random)];
}

// The note of `scale` (a Scale or an AnyScale, on `root`) nearest MIDI
// note `midi`: `midi` itself if it's in the scale, the one below it when
// two are as near.
template <class Steps>
constexpr int nearest_in_scale(const Steps &scale, int root, int midi) {
  for (int away = 0; away < 12; ++away) {
    if (in_scale(scale, root, midi - away))
      return midi - away;
    if (in_scale(scale, root, midi + away))
      return midi + away;
  }
  return midi; // an empty scale
}

// How a Synth picks the notes it tokkels after each one it plays (its
// "Tokkel_mode"; tokkel_mode_index() by name):
enum class TokkelMode {
  // "fifths": the i-th at i * 1.5 times the note's frequency, a fifth up,
  // then an octave and a fifth, ... The same every time, in no key.
  fifths = 0,
  // "key_fifths": the same notes, each moved to the nearest note of the key
  // (nearest_in_scale(); in C major only B's fifth moves, F# to F).
  key_fifths = 1,
  // "random": a random note of the key, on the next string up from the
  // note before (next_random_note()).
  random = 2,
};
inline constexpr std::array<const char *, 3> tokkel_mode_names{"fifths", "key_fifths", "random"};

// The TokkelMode called `name`, as a number; -1 if there's none.
inline int tokkel_mode_index(const std::string &name) {
  for (std::size_t i = 0; i < tokkel_mode_names.size(); ++i)
    if (name == tokkel_mode_names[i])
      return static_cast<int>(i);
  return -1;
}

// The chord on `degree` of `scale` stacked in thirds (every other note of
// the scale): `size` 3 a triad, 4 a seventh chord.
template <std::size_t N>
std::vector<int> scale_chord(const Scale<N> &scale, int root, int degree, int size = 3) {
  std::vector<int> notes;
  for (int i = 0; i < size; ++i)
    notes.push_back(scale_note(scale, root, degree + 2 * i));
  return notes;
}

} // namespace tokkel
