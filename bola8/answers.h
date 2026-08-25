/*
  answers.h — Oracle answers per mode (Magic 8-Ball)
  --------------------------------------------------------------
  Draft, ~20 per mode. Short phrases, plain ASCII so the default
  font draws them correctly. Edit as you like.

  Array order MUST match MODES[] in the sketch:
     0 = Love   1 = Destiny   2 = Warning   3 = Yes/No
*/
#ifndef ANSWERS_H
#define ANSWERS_H

#include <Arduino.h>

const char* const ANS_LOVE[] = {
  "Love is coming",      "Be patient",           "Open your heart",
  "Someone watches you", "Let go of the past",   "A reunion is near",
  "Trust yourself",      "Do not force it",      "Fate unites you",
  "Trust your gut",      "A sign is coming",     "Be honest",
  "Give it time",        "Yes, they love you",   "Cherish what you have",
  "A new beginning",     "The silence speaks",   "Forgive and move on",
  "Your light attracts", "You will smile soon"
};

const char* const ANS_DESTINY[] = {
  "The path opens",      "Trust the process",    "Big changes ahead",
  "All in good time",    "Take the first step",  "The universe conspires",
  "One door closes",     "Another one opens",    "Follow your heart",
  "Luck smiles on you",  "Fear no change",       "Your moment is near",
  "Persist and prevail", "Chance favors you",    "Watch for the signs",
  "An unexpected turn",  "Sow today",            "You will reap later",
  "Destiny is yours",    "Advance without fear"
};

const char* const ANS_WARNING[] = {
  "Be careful",          "Do not trust so fast", "Think before acting",
  "Something is hidden", "Retrace your steps",   "Not all is as it seems",
  "Keep your secrets",   "Avoid that decision",  "Wait for a sign",
  "Watch your words",    "Someone is not honest","Stop and observe",
  "Trust your instinct", "Haste brings mistakes","Protect your energy",
  "Danger on the road",  "Do not lend it",       "Be prudent today",
  "Listen to that doubt","Look twice first"
};

const char* const ANS_YESNO[] = {
  "Yes",                 "No",                   "Maybe",
  "Without a doubt",     "Ask again later",      "All signs say yes",
  "Do not count on it",  "Very likely",          "I doubt it",
  "Trust me: yes",       "Better not",           "The future is unclear",
  "Definitely yes",      "Definitely no",        "The stars say yes",
  "Not the right time",  "Persist: it will be",  "The answer is no",
  "Perhaps soon",        "Yes, but wait"
};

// Table per mode + how many answers each one has
const char* const* const ANSWERS[4] = {
  ANS_LOVE, ANS_DESTINY, ANS_WARNING, ANS_YESNO
};
const uint8_t N_ANSWERS[4] = {
  sizeof(ANS_LOVE)    / sizeof(char*),
  sizeof(ANS_DESTINY) / sizeof(char*),
  sizeof(ANS_WARNING) / sizeof(char*),
  sizeof(ANS_YESNO)   / sizeof(char*)
};

#endif // ANSWERS_H
