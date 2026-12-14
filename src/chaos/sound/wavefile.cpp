// loading of wave files, "TBW1" ones are unpacked
// NO-EH (the original has no unwind tables here)
#include "chaos/io/bfile.h"
#include "chaos/misc/memory.h"
#include "chaos/sound/device.h"

#include <string.h>

WaveData* __fastcall UnpackWave(WaveData* p_wave); // 0x440cf0

// FUNCTION: RCRACERS 0x00440bf0
WaveData* ReadWave(const char* p_name, int p_headOnly)
{
    TBFile file;

    if (!file.Open(p_name, "rb")) {
        return 0;
    }

    file.Seek(0, 2);
    unsigned int size = file.Tell();
    file.Seek(0, 0);

    if (p_headOnly && size > 0x2c) {
        size = 0x2c;
    }

    WaveData* wave = (WaveData*) AllocMemory(size, 0);

    if (!wave) {
        Trace("TBSound::ReadWave();\nUnable to allocate memory for wave file (%s).  %d bytes needed.", p_name, size);
        return 0;
    }

    file.Read(wave, size);

    if (wave->m_tag == '1WBT') {
        if (!p_headOnly) {
            wave = UnpackWave(wave);
        }
    }
    else if (wave->m_tag != 'FFIR' || *(int*) ((char*) wave + 8) != 'EVAW' || *(int*) ((char*) wave + 0xc) != ' tmf' ||
             *(int*) ((char*) wave + 0x24) != 'atad') {
        FreeMemory(wave);
        wave = 0;
    }

    return wave;
}

// FUNCTION: RCRACERS 0x00440cf0
WaveData* __fastcall UnpackWave(WaveData* p_wave)
{
    WaveData header;
    WaveData* wave;
    memcpy(&header, p_wave, 0x2c);
    wave = (WaveData*) AllocMemory(header.m_size + 0x2c, 0);
    short bits;

    if (!wave) {
        Trace("TBSound::Decompress();\nDecompression failed.");

        if (p_wave) {
            FreeMemory(p_wave);
        }

        return 0;
    }

    memcpy(wave, &header, 0x2c);
    bits = header.m_bits;
    AdpcmState state;
    memset(&state, 0, sizeof(state));
    state.m_sourceSize = (int) header.m_size / (bits / 4);
    state.m_bits = bits;
    state.m_source = p_wave->m_data;
    state.m_targetSize = header.m_size;
    state.m_target = wave->m_data;
    state.m_step = 7;
    UnpackAdpcm(&state, header.m_size);
    FreeMemory(p_wave);
    return wave;
}
