// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../Software/src/Version 6 and newer/MorseLogicCore.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <algorithm>
using namespace MorseLogicCore;

static void explicitTest(const char* secret, const char* guess, uint8_t exact, uint8_t other) {
    auto result = score(secret, guess, strlen(secret));
    assert(result.exact == exact && result.misplaced == other);
}

static void word(unsigned n, char* out, unsigned len) {
    for (unsigned i = 0; i < len; ++i) { out[i] = 'a' + n % 3; n /= 3; }
    out[len] = 0;
}

int main() {
    explicitTest("amkr", "kmrs", 1, 2);
    explicitTest("amkr", "akrm", 1, 3);
    explicitTest("amkr", "amkr", 4, 0);
    explicitTest("aabc", "aaaa", 2, 0);
    explicitTest("aabc", "bcaa", 0, 4);
    explicitTest("aaaaaa", "bbbbbb", 0, 0);
    explicitTest("abc", "cba", 1, 2);
    assert(score(nullptr, "abc", 3).exact == 0);
    assert(score("a", "a", 1).exact == 0);

    // Independent histogram oracle, exhaustive on ABC for every length 3..6.
    unsigned pairs = 0;
    for (unsigned len = minLength; len <= maxLength; ++len) {
        unsigned count = 1;
        for (unsigned k = 0; k < len; ++k) count *= 3;
        for (unsigned a = 0; a < count; ++a) for (unsigned b = 0; b < count; ++b) {
            char secret[7], guess[7]; word(a, secret, len); word(b, guess, len);
            unsigned exact = 0, s[3] = {}, g[3] = {};
            for (unsigned k = 0; k < len; ++k) {
                exact += secret[k] == guess[k]; ++s[secret[k]-'a']; ++g[guess[k]-'a'];
            }
            unsigned total = 0;
            for (unsigned k = 0; k < 3; ++k) total += std::min(s[k], g[k]);
            auto result = score(secret, guess, len);
            assert(result.exact == exact && result.misplaced == total-exact);
            ++pairs;
        }
    }

    Alphabet pool; pool.set("mmkk1H?Ka");
    assert(strcmp(pool.chars, "mk1a") == 0);
    assert(pool.contains('k') && !pool.contains('H') && !pool.contains('?'));
    Practice practice;
    const unsigned baseline = practice.total(pool);
    for (int i = 0; i < 20; ++i) practice.record('k', false);
    assert(practice.total(pool) == baseline + 7);
    unsigned kCount = 0;
    for (unsigned i = 0; i < practice.total(pool); ++i) kCount += practice.pick(pool, i) == 'k';
    assert(kCount == 8);
    for (int i = 0; i < 20; ++i) practice.record('k', true);
    assert(practice.total(pool) == baseline);
    pool.set(""); assert(practice.pick(pool, 42) == 0);
    printf("PASS: %u exhaustive scoring pairs; alphabet and adaptive weighting checks\n", pairs);
}
