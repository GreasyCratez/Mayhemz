// Written by tools/panel.py: do not edit. The order and the ids are permanent once released.
#pragma once
#include "mpc_plugin.h"
namespace mh {
enum Param { kvolume, kfxa, kfxb, kfxc, kdepth, kx, ky, ktail, khold, kmotion, kmute, kwrite, kslot, kdepa, kaxesa, kflipa, kwhena, kdepb, kaxesb, kflipb, kwhenb, kdepc, kaxesc, kflipc, kwhenc, kroute, krise, krelease, kglide, kmlen, kmspeed, kmdir, kmstep, kttime, kttone, ktwide, kkeeplow, kkey, kscale, krange, ksynth, kona, konb, konc, kmem, ktx, kty, kl1x, kl1y, kl2x, kl2y, kl3x, kl3y, klit, kmemlit, Count };
constexpr int kSound = 44, GRID = 8;
enum Fx { fOff, fLowPass, fHighPass, fBandPass, fDJFilter, fVowel, fDecimator, fDistortion, fRingMod, fFlanger, fPhaser, fChorus, fPitchShift, fSlicer, fWobble, fAutoPan, fEcho, fTapeEcho, fPingPong, fReverseEcho, fLooper, fReverseLoop, fPitchLoop, fGrainShift, fFreeze, fBrake, fReverb, fBigSpace, fVocoder, fLeadSynth, fSiren, fNoiseSweep, FxCount };
inline mpc::Param descriptor(int i) {
    switch (i) {
    case 0: return mpc::floatParam("volume","Volume",-40,6,0,"",1);
    case 1: return mpc::choiceParam("fxa","Effect A",{"Off","Low Pass","High Pass","Band Pass","DJ Filter","Vowel","Decimator","Distortion","Ring Mod","Flanger","Phaser","Chorus","Pitch Shift","Slicer","Wobble","Auto Pan","Echo","Tape Echo","Ping Pong","Reverse Echo","Looper","Reverse Loop","Pitch Loop","Grain Shift","Freeze","Brake","Reverb","Big Space","Vocoder","Lead Synth","Siren","Noise Sweep"},4);
    case 2: return mpc::choiceParam("fxb","Effect B",{"Off","Low Pass","High Pass","Band Pass","DJ Filter","Vowel","Decimator","Distortion","Ring Mod","Flanger","Phaser","Chorus","Pitch Shift","Slicer","Wobble","Auto Pan","Echo","Tape Echo","Ping Pong","Reverse Echo","Looper","Reverse Loop","Pitch Loop","Grain Shift","Freeze","Brake","Reverb","Big Space","Vocoder","Lead Synth","Siren","Noise Sweep"},0);
    case 3: return mpc::choiceParam("fxc","Effect C",{"Off","Low Pass","High Pass","Band Pass","DJ Filter","Vowel","Decimator","Distortion","Ring Mod","Flanger","Phaser","Chorus","Pitch Shift","Slicer","Wobble","Auto Pan","Echo","Tape Echo","Ping Pong","Reverse Echo","Looper","Reverse Loop","Pitch Loop","Grain Shift","Freeze","Brake","Reverb","Big Space","Vocoder","Lead Synth","Siren","Noise Sweep"},0);
    case 4: return mpc::floatParam("depth","Depth",0,100,100,"",0);
    case 5: return mpc::floatParam("x","X",0,100,50,"",1);
    case 6: return mpc::floatParam("y","Y",0,100,50,"",1);
    case 7: return mpc::floatParam("tail","Tail",0,100,35,"",0);
    case 8: return mpc::choiceParam("hold","Hold",{"Off","On"},0);
    case 9: return mpc::choiceParam("motion","Motion",{"Off","Record","Play"},0);
    case 10: return mpc::choiceParam("mute","Mute",{"Off","On"},0);
    case 11: return mpc::choiceParam("write","Write",{"Off","On"},0);
    case 12: return mpc::choiceParam("slot","Pick For",{"A","B","C"},0);
    case 13: return mpc::floatParam("depa","Depth A",0,100,100,"",0);
    case 14: return mpc::choiceParam("axesa","Axes A",{"X Y","Y X","X Only","Y Only"},0);
    case 15: return mpc::choiceParam("flipa","Flip A",{"None","X","Y","Both"},0);
    case 16: return mpc::choiceParam("whena","When A",{"Pad","Always","Never"},0);
    case 17: return mpc::floatParam("depb","Depth B",0,100,100,"",0);
    case 18: return mpc::choiceParam("axesb","Axes B",{"X Y","Y X","X Only","Y Only"},0);
    case 19: return mpc::choiceParam("flipb","Flip B",{"None","X","Y","Both"},0);
    case 20: return mpc::choiceParam("whenb","When B",{"Pad","Always","Never"},0);
    case 21: return mpc::floatParam("depc","Depth C",0,100,100,"",0);
    case 22: return mpc::choiceParam("axesc","Axes C",{"X Y","Y X","X Only","Y Only"},0);
    case 23: return mpc::choiceParam("flipc","Flip C",{"None","X","Y","Both"},0);
    case 24: return mpc::choiceParam("whenc","When C",{"Pad","Always","Never"},0);
    case 25: return mpc::choiceParam("route","Route",{"Series","Parallel"},0);
    case 26: return mpc::logParam("rise","Rise",1,2000,8,"",0);
    case 27: return mpc::logParam("release","Release",5,4000,40,"",0);
    case 28: return mpc::logParam("glide","Glide",1,2000,25,"",0);
    case 29: return mpc::choiceParam("mlen","Motion Length",{"1 Beat","2 Beats","1 Bar","2 Bars","4 Bars","8 Bars"},2);
    case 30: return mpc::choiceParam("mspeed","Motion Speed",{"1/4 x","1/2 x","1 x","2 x","4 x"},2);
    case 31: return mpc::choiceParam("mdir","Direction",{"Forward","Reverse","Swing"},0);
    case 32: return mpc::choiceParam("mstep","Motion Steps",{"Smooth","1/32","1/16","1/8","1/4"},0);
    case 33: return mpc::choiceParam("ttime","Tail Time",{"1/16","1/8 T","1/8","3/16","1/4","3/8","1/2"},3);
    case 34: return mpc::floatParam("ttone","Tail Tone",0,100,60,"",0);
    case 35: return mpc::floatParam("twide","Tail Wide",0,100,50,"",0);
    case 36: return mpc::floatParam("keeplow","Keep Low",0,400,0,"",0);
    case 37: return mpc::choiceParam("key","Key",{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},0);
    case 38: return mpc::choiceParam("scale","Scale",{"Free","Chromatic","Major","Minor","Penta Maj","Penta Min","Blues","Dorian","Harm Minor","Fifths"},5);
    case 39: return mpc::intParam("range","Range",1,4,2,"");
    case 40: return mpc::floatParam("synth","Synth Level",0,100,60,"",0);
    case 41: return mpc::choiceParam("ona","Switch A",{"Off","On"},1);
    case 42: return mpc::choiceParam("onb","Switch B",{"Off","On"},1);
    case 43: return mpc::choiceParam("onc","Switch C",{"Off","On"},1);
    case 44: return mpc::choiceParam("mem","Memory",{"None","1","2","3","4","5","6","7","8"},0);
    case 45: return mpc::floatParam("tx","Touch X",0,1,0,"",3);
    case 46: return mpc::floatParam("ty","Touch Y",0,1,0,"",3);
    case 47: return mpc::floatParam("l1x","Light 1 X",0,1,0.5,"",3);
    case 48: return mpc::floatParam("l1y","Light 1 Y",0,1,0.5,"",3);
    case 49: return mpc::floatParam("l2x","Light 2 X",0,1,0.5,"",3);
    case 50: return mpc::floatParam("l2y","Light 2 Y",0,1,0.5,"",3);
    case 51: return mpc::floatParam("l3x","Light 3 X",0,1,0.5,"",3);
    case 52: return mpc::floatParam("l3y","Light 3 Y",0,1,0.5,"",3);
    case 53: return mpc::choiceParam("lit","Lit",{"Off","On"},0);
    case 54: return mpc::choiceParam("memlit","Memory Lit",{"None","1","2","3","4","5","6","7","8"},0);
    default: return {};
    }
}
constexpr const char* unitOf[] = {"dB","","","","%","%","%","%","","","","","","%","","","","%","","","","%","","","","","ms","ms","ms","","","","","","%","%","Hz","","","oct","%","","","","","","","","","","","","","",""};
}
