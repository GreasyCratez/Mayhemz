// Written by tools/bank.py: do not edit.
#pragma once
#include "mh_params.h"
namespace mh {
struct BankValue { int id; float value; };
struct BankProgram { const char* name; int count; BankValue values[24]; };
static const BankProgram factoryBank[] = {
    {"Mayhemz", 3, {{kfxa, 4}, {kfxb, 0}, {kfxc, 0}}},
    {"Catch The Echo", 6, {{kfxa, 16}, {kfxb, 0}, {kfxc, 0}, {ktail, 0}, {kx, 45}, {ky, 60}}},
    {"Loop It Smaller", 5, {{kfxa, 20}, {kfxb, 0}, {kfxc, 0}, {ktail, 20}, {ky, 100}}},
    {"Roll Up The Stairs", 4, {{kfxa, 22}, {kfxb, 0}, {kfxc, 0}, {ktail, 30}}},
    {"Power Cut", 7, {{kfxa, 25}, {kfxb, 0}, {kfxc, 0}, {ktail, 0}, {kx, 35}, {ky, 0}, {krelease, 15}}},
    {"Crushed Tin", 4, {{kfxa, 6}, {kfxb, 0}, {kfxc, 0}, {ktail, 25}}},
    {"Chopped Bar", 5, {{kfxa, 13}, {kfxb, 0}, {kfxc, 0}, {ktail, 20}, {ky, 60}}},
    {"Jet Overhead", 4, {{kfxa, 9}, {kfxb, 0}, {kfxc, 0}, {ktail, 40}}},
    {"Wet Wobble", 4, {{kfxa, 14}, {kfxb, 0}, {kfxc, 0}, {kkeeplow, 90}}},
    {"Slow Tape", 4, {{kfxa, 17}, {kfxb, 0}, {kfxc, 0}, {kglide, 60}}},
    {"Talking Hand", 4, {{kfxa, 5}, {kfxb, 0}, {kfxc, 0}, {ktail, 45}}},
    {"Robot On A String", 5, {{kfxa, 28}, {kfxb, 0}, {kfxc, 0}, {kscale, 5}, {ktail, 30}}},
    {"Ice Hold", 5, {{kfxa, 24}, {kfxb, 0}, {kfxc, 0}, {krelease, 600}, {ktail, 0}}},
    {"Sand And Glass", 4, {{kfxa, 23}, {kfxb, 0}, {kfxc, 0}, {ktail, 30}}},
    {"Walk Backwards", 4, {{kfxa, 21}, {kfxb, 0}, {kfxc, 0}, {ky, 100}}},
    {"Filter Into Echo", 5, {{kfxa, 1}, {kfxb, 16}, {kfxc, 0}, {kaxesb, 1}, {ktail, 0}}},
    {"Build And Drop", 5, {{kfxa, 2}, {kfxb, 26}, {kfxc, 0}, {kflipb, 0}, {ktail, 60}}},
    {"Looped And Sliced", 5, {{kfxa, 20}, {kfxb, 13}, {kfxc, 0}, {kaxesb, 1}, {ky, 100}}},
    {"Broken Radio", 5, {{kfxa, 6}, {kfxb, 3}, {kfxc, 0}, {kaxesb, 1}, {ktail, 30}}},
    {"Phaser Dub", 5, {{kfxa, 10}, {kfxb, 17}, {kfxc, 0}, {kaxesb, 1}, {krelease, 300}}},
    {"Ring Of Echoes", 5, {{kfxa, 8}, {kfxb, 18}, {kfxc, 0}, {kdepa, 60}, {ktail, 0}}},
    {"Pitch Rain", 4, {{kfxa, 12}, {kfxb, 19}, {kfxc, 0}, {ktail, 20}}},
    {"Frozen Room", 5, {{kfxa, 24}, {kfxb, 27}, {kfxc, 0}, {krelease, 1200}, {ktail, 0}}},
    {"Melting Record", 7, {{kfxa, 25}, {kfxb, 26}, {kfxc, 0}, {kx, 60}, {ky, 10}, {kaxesb, 2}, {ktail, 50}}},
    {"Total Mayhem", 6, {{kfxa, 22}, {kfxb, 6}, {kfxc, 18}, {kdepb, 60}, {kaxesb, 1}, {ktail, 50}}},
    {"Storm Front", 5, {{kfxa, 31}, {kfxb, 9}, {kfxc, 27}, {ktail, 70}, {ksynth, 45}}},
    {"Last Train", 5, {{kfxa, 23}, {kfxb, 3}, {kfxc, 17}, {kaxesb, 1}, {ktail, 60}}},
    {"Three Doors", 5, {{kfxa, 1}, {kfxb, 10}, {kfxc, 15}, {kaxesb, 1}, {kaxesc, 2}}},
    {"Side By Side", 7, {{kfxa, 12}, {kfxb, 16}, {kfxc, 5}, {kroute, 1}, {kdepa, 60}, {kdepb, 60}, {kdepc, 60}}},
    {"Lead In The Dark", 6, {{kfxa, 29}, {kfxb, 16}, {kfxc, 0}, {kaxesb, 3}, {ktail, 60}, {kscale, 3}}},
    {"Air Raid Dub", 6, {{kfxa, 30}, {kfxb, 17}, {kfxc, 0}, {kaxesb, 3}, {ktail, 80}, {ksynth, 50}}},
    {"Choir Of One", 5, {{kfxa, 28}, {kfxb, 11}, {kfxc, 26}, {kscale, 7}, {ktail, 40}}},
    {"Hands Free Filter", 8, {{kfxa, 4}, {kfxb, 10}, {kfxc, 0}, {khold, 1}, {kx, 38}, {ky, 45}, {kaxesb, 1}, {kdepb, 50}}},
    {"Always In A Hall", 7, {{kfxa, 26}, {kfxb, 20}, {kfxc, 0}, {kwhena, 1}, {kdepa, 35}, {ky, 60}, {ktail, 25}}},
};
static const BankProgram factoryMemory[] = {
    {"1", 3, {{kfxa, 4}, {kfxb, 0}, {kfxc, 0}}},
    {"2", 6, {{kfxa, 16}, {kfxb, 0}, {kfxc, 0}, {kx, 45}, {ky, 60}, {ktail, 0}}},
    {"3", 5, {{kfxa, 20}, {kfxb, 0}, {kfxc, 0}, {ky, 100}, {ktail, 20}}},
    {"4", 5, {{kfxa, 13}, {kfxb, 0}, {kfxc, 0}, {ky, 60}, {ktail, 20}}},
    {"5", 7, {{kfxa, 25}, {kfxb, 0}, {kfxc, 0}, {kx, 35}, {ky, 0}, {ktail, 0}, {krelease, 15}}},
    {"6", 5, {{kfxa, 6}, {kfxb, 18}, {kfxc, 0}, {kaxesb, 1}, {ktail, 30}}},
    {"7", 4, {{kfxa, 23}, {kfxb, 26}, {kfxc, 0}, {ktail, 40}}},
    {"8", 5, {{kfxa, 29}, {kfxb, 16}, {kfxc, 0}, {kaxesb, 3}, {ktail, 60}}},
};
}
