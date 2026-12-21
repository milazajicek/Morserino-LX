// SPDX-License-Identifier: GPL-3.0-or-later
// CW Logic: Koch-aware logic puzzle and optional adaptive listening drill.
#include "MorseLogic.h"
#ifdef CONFIG_CW_LOGIC

#include "morsedefs.h"
#include "MorseLogicCore.h"
#include "MorseOutput.h"
#include "MorsePreferences.h"
#include "MorseMenu.h"
#include "MorseGame.h"
#include "MorseCwEngine.h"
#include "ClickButton.h"

extern int checkEncoder();
extern void serialEvent();
extern boolean checkPaddles();
extern boolean doPaddleIambic(boolean, boolean);
extern boolean leftKey, rightKey, speedChanged;
extern KEYERSTATES keyerState;
extern M32MorseTable keyerTable;
extern unsigned char keyerControl;
extern boolean ultDitMemory, ultDahMemory;
extern unsigned long interWordTimer;
extern encoderMode encoderState;
extern void clearPaddleLatches();
extern void displayCWspeed();
extern void changeSpeed(int);
extern void changeVolume(int);
extern void updateTopLine();
extern void repaintModeScreen();

namespace {
using namespace MorseLogicCore;

enum Phase { LOBBY, RELEASE, RX_PLAY, RX_COPY, GUESS, FEEDBACK, RESULT };
static uint8_t length = 4;
static Practice practice; // RAM only, retained across rounds until reboot.

void write(const String& text, FONT_ATTRIB style = REGULAR) {
    MorseOutput::printToScroll(style, text, true, encoderState == scrollMode);
}

void resetKeyer() {
    MorseCwEngine::playStop();
    keyOut(false, true, 0, MorsePreferences::sidetoneVolume);
    keyerState = IDLE_STATE;
    keyerControl = 0;
    ultDitMemory = ultDahMemory = false;
    interWordTimer = 4294967000UL;
    keyerTable.resetTable();
    clearPaddleLatches();
    gameCharBuffer = 0;
    keyDecoder.setup();
}

void play(const String& message) {
    MorseCwEngine::playStop();
    const MorseCwEngine::PlayOpts opts = {
        (uint16_t) MorseOutput::notes[MorsePreferences::pliste[posPitch].value],
        0, false, 0, nullptr, nullptr
    };
    MorseCwEngine::playStart(message, opts);
}

void leaveScroll() {
    encoderState = speedSettingMode;
    MorseOutput::relPos = MorseOutput::maxPos;
    MorseOutput::refreshScrollArea(MorseOutput::relPos);
    MorseOutput::displayScrollBar(false);
}

void showLobby(bool adaptive, const Alphabet& pool) {
    MorseMenu::cleanupScreen();
    write(adaptive ? "CW Logic RX\n" : "CW Logic\n");
    write("Length " + String(length) + " Click\n");
    write(pool.count >= 2 ? "Paddle: Start" : "Need 2 chars");
}
}

void MorseLogic::run(bool adaptiveRx) {
    Alphabet pool;
    pool.set(koch.getCharSet().c_str());
    char secret[maxLength + 1] = {}, guess[maxLength + 1] = {};
    uint8_t used = 0, attempts = 0;
    char challenge = 0;
    String lastFeedback;
    Phase phase = LOBBY, afterRelease = GUESS, afterFeedback = GUESS;
    bool needRelease = true;
    bool finished = false;

    gameMode = true;
    encoderState = speedSettingMode;
    resetKeyer();
    showLobby(adaptiveRx, pool);
    Buttons::modeButton.clicks = Buttons::volButton.clicks = 0;
    MorseOutput::resetTOT();

    auto startChallenge = [&]() {
        challenge = practice.pick(pool, (unsigned) random((long) practice.total(pool)));
        write("Copy CW\n");
        play(String(challenge));
        phase = RX_PLAY;
    };
    auto startTurn = [&]() {
        used = 0;
        guess[0] = 0;
        if (adaptiveRx) startChallenge();
        else { write("> "); phase = GUESS; }
    };
    auto startRound = [&]() {
        if (pool.count < 2) return;
        attempts = 0;
        finished = false;
        lastFeedback = "";
        if (encoderState == scrollMode) leaveScroll();
        for (uint8_t i = 0; i < length; ++i) secret[i] = pool.chars[random(pool.count)];
        secret[length] = 0;
        MorseMenu::cleanupScreen();
        // Keep the alphabet visible in scroll history, even on the OLED.
        write("Set: " + String(pool.chars) + "\n");
        write("Exact/Other\n");
        startTurn();
    };

    while (true) {
        int t = checkEncoder();
        if (t) {
            MorseOutput::resetTOT();
            if (encoderState == speedSettingMode) changeSpeed(t);
            else if (encoderState == volumeSettingMode) changeVolume(t);
            else if (encoderState == scrollMode) {
                if (t > 0 && MorseOutput::relPos < MorseOutput::maxPos) ++MorseOutput::relPos;
                if (t < 0 && MorseOutput::relPos > 0) --MorseOutput::relPos;
                MorseOutput::refreshScrollArea(MorseOutput::relPos);
                MorseOutput::displayScrollBar(true);
            }
        }
        if (speedChanged) { speedChanged = false; displayCWspeed(); }

        Buttons::modeButton.Update();
        const int modeClicks = Buttons::modeButton.clicks;
        if (modeClicks) MorseOutput::resetTOT();
        if (modeClicks == -1) break;
        if (modeClicks == 2) {
            resetKeyer();
            MorsePreferences::setupPreferences(MorsePreferences::menuPtr);
            // Settings may change the lesson and timings; don't keep an old secret.
            koch.setup();
            pool.set(koch.getCharSet().c_str());
            resetKeyer();
            encoderState = speedSettingMode;
            phase = LOBBY;
            needRelease = true;
            showLobby(adaptiveRx, pool);
            Buttons::volButton.clicks = 0;
        } else if (modeClicks == 1) {
            if (phase == LOBBY) {
                length = length == maxLength ? minLength : length + 1;
                showLobby(adaptiveRx, pool);
            } else if (phase == RESULT) {
                resetKeyer();
                startRound();
            } else if (phase == RX_COPY || phase == RX_PLAY) {
                resetKeyer();
                play(String(challenge));
                phase = RX_PLAY;
            } else if (phase == GUESS) {
                resetKeyer();
                if (used) {
                    used = 0; guess[0] = 0;
                    write("\n> ");
                } else if (lastFeedback.length()) {
                    afterFeedback = GUESS;
                    play(lastFeedback);
                    phase = FEEDBACK;
                }
            }
        }
        Buttons::modeButton.clicks = 0;

        Buttons::volButton.Update();
        int volClicks = Buttons::volButton.clicks;
        if (volClicks) MorseOutput::resetTOT();
        if (volClicks == 1) {
            if (encoderState == scrollMode) leaveScroll();
            else {
                if (encoderState == volumeSettingMode) MorsePreferences::writeVolume();
                encoderState = encoderState == speedSettingMode ? volumeSettingMode : speedSettingMode;
            }
            displayCWspeed();
            MorseOutput::displayVolume(encoderState == speedSettingMode, MorsePreferences::sidetoneVolume);
        } else if (volClicks == -1) {
            if (encoderState == scrollMode) leaveScroll();
            else {
                if (encoderState == volumeSettingMode) MorsePreferences::writeVolume();
                encoderState = scrollMode;
                MorseOutput::displayScrollBar(true);
            }
        } else if (volClicks == 2) MorseOutput::decreaseBrightness();
        Buttons::volButton.clicks = 0;

        // During playback/lobbies do not send paddle input to the keyer.
        // On transition to input wait until a held paddle has been released.
        if (phase == LOBBY || phase == RELEASE || phase == RX_PLAY ||
            phase == FEEDBACK || phase == RESULT) {
            bool pressed = checkPaddles();
            if (pressed) MorseOutput::resetTOT();
            if (phase == LOBBY) {
                if (!pressed) needRelease = false;
                else if (!needRelease && pool.count >= 2) {
                    afterRelease = LOBBY;
                    phase = RELEASE;
                }
            } else if (phase == RELEASE && !pressed) {
                resetKeyer();
                if (afterRelease == LOBBY) startRound();
                else phase = afterRelease;
            } else if (phase == RX_PLAY && !MorseCwEngine::playTick()) {
                afterRelease = RX_COPY; phase = RELEASE;
            } else if (phase == FEEDBACK && !MorseCwEngine::playTick()) {
                if (finished) phase = RESULT;
                else if (afterFeedback == RX_PLAY) { resetKeyer(); startChallenge(); }
                else { afterRelease = GUESS; phase = RELEASE; }
            }
        } else {
            // Same tight polling path as upstream games, including straight key.
            switch (keyerState) {
                case DIT: case DAH: case KEY_START: break;
                default: checkPaddles(); break;
            }
            if (leftKey || rightKey || keyerState != IDLE_STATE) MorseOutput::resetTOT();
            bool busy = doPaddleIambic(leftKey, rightKey);
            char c = gameCharBuffer;
            gameCharBuffer = 0;
            if (c && c != ' ') {
                MorseOutput::resetTOT();
                if (phase == RX_COPY) {
                    {
                        bool correct = c == challenge;
                        practice.record(challenge, correct);
                        if (correct) {
                            write("OK " + String(c) + "\n");
                            write("> ");
                            phase = GUESS;
                        } else {
                            write("Try again\n");
                            resetKeyer();
                            play(String(challenge));
                            phase = RX_PLAY;
                        }
                    }
                } else if (pool.contains(c)) {
                    guess[used++] = c; guess[used] = 0;
#ifdef CONFIG_TFT
                    write(String(c), MORSE_REGULAR);
#else
                    write(String(c), REGULAR);
#endif
                    if (used == length) {
                        Score s = score(secret, guess, length);
                        ++attempts;
                        write(" " + String(s.exact) + "/" + String(s.misplaced) + "\n");
                        lastFeedback = String(s.exact) + " " + String(s.misplaced);
                        finished = s.exact == length || attempts >= attemptLimit;
                        used = 0; guess[0] = 0;
                        if (finished) {
                            write(s.exact == length ? "Solved " + String(attempts) + "\n" : "Code: " + String(secret) + "\n");
                            write("Click: Again");
                        } else if (!adaptiveRx) write("> ");
                        afterFeedback = adaptiveRx ? RX_PLAY : GUESS;
                        resetKeyer();
                        play(lastFeedback);
                        phase = FEEDBACK;
                    }
                } else {
                    write("\nNot in set\n> ");
                    used = 0; guess[0] = 0;
                }
            }
            if (busy) continue;
        }

        serialEvent();
        if (MorseOutput::takeRepaintRequest()) repaintModeScreen();
        checkShutDown(false);
        delay(2);
    }

    resetKeyer();
    gameMode = false;
    MorsePreferences::writeVolume();
    Buttons::modeButton.clicks = Buttons::volButton.clicks = 0;
}

#endif
