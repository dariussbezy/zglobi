// Sunetul e sintetizat in intregime: nicio inregistrare, niciun fisier.
#pragma once

namespace zg {

enum Sfx { kSfxDrop, kSfxThud, kSfxMerge, kSfxPop, kSfxTap, kSfxTurbo, kSfxGift, kSfxShake, kSfxWiden, kSfxOver, kSfxRecord, kSfxWarn };

void sfx(Sfx kind, float a = 0, float b = 0);      // din firul jocului
void audioSettings(bool sound, bool music, float energy);
void audioRender(float* out, int frames, float rate);  // din firul audio

}  // namespace zg
