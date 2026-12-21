// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Hardware-independent CW puzzle rules. No heap allocation or Arduino dependency.
namespace MorseLogicCore {
constexpr uint8_t minLength = 3;
constexpr uint8_t maxLength = 6;
constexpr uint8_t attemptLimit = 10;
constexpr uint8_t alphabetSize = 36;

struct Score { uint8_t exact, misplaced; };

// Each symbol can contribute at most once, even with repeated symbols.
inline Score score(const char* secret, const char* guess, uint8_t length) {
    Score result = {0, 0};
    if (!secret || !guess || length < minLength || length > maxLength) return result;
    bool a[maxLength] = {}, b[maxLength] = {};
    for (uint8_t i = 0; i < length; ++i)
        if (secret[i] == guess[i]) { a[i] = b[i] = true; ++result.exact; }
    for (uint8_t i = 0; i < length; ++i) {
        if (b[i]) continue;
        for (uint8_t j = 0; j < length; ++j) {
            if (!a[j] && guess[i] == secret[j]) {
                a[j] = true; ++result.misplaced; break;
            }
        }
    }
    return result;
}

// Firmware generator/decoder use lower-case ASCII for normal letters;
// uppercase characters can be internal prosign codes and must not be folded.
inline int index(char c) {
    if (c >= 'a' && c <= 'z') return c - 'a';
    if (c >= '0' && c <= '9') return 26 + c - '0';
    return -1;
}

struct Alphabet {
    char chars[alphabetSize + 1] = {};
    uint8_t count = 0;
    void set(const char* input) {
        count = 0;
        bool seen[alphabetSize] = {};
        if (input) for (; *input; ++input) {
            int i = index(*input);
            if (i >= 0 && !seen[i]) { seen[i] = true; chars[count++] = *input; }
        }
        chars[count] = 0;
    }
    bool contains(char c) const {
        for (uint8_t i = 0; i < count; ++i) if (chars[i] == c) return true;
        return false;
    }
};

// Only actual receive/copy errors change these weights. A wrong logical guess
// is not evidence that the player cannot recognize a Morse character.
struct Practice {
    uint8_t weights[alphabetSize];
    Practice() { for (auto& w : weights) w = 1; }
    void record(char expected, bool correct) {
        int i = index(expected);
        if (i < 0) return;
        uint8_t& w = weights[i];
        if (correct && w > 1) --w;
        if (!correct && w < 8) ++w;
    }
    unsigned total(const Alphabet& pool) const {
        unsigned sum = 0;
        for (uint8_t i = 0; i < pool.count; ++i) sum += weights[index(pool.chars[i])];
        return sum;
    }
    char pick(const Alphabet& pool, unsigned ticket) const {
        const unsigned sum = total(pool);
        if (!sum) return 0;
        ticket %= sum;
        for (uint8_t i = 0; i < pool.count; ++i) {
            unsigned w = weights[index(pool.chars[i])];
            if (ticket < w) return pool.chars[i];
            ticket -= w;
        }
        return 0;
    }
};
}
