#ifndef SOUNDDEVICE_H
#define SOUNDDEVICE_H

// the sound devices of the library, not rebuilt yet, names invented
int OpenWaveDevice(unsigned int p_first, int p_count);  // 0x440e80, 0 = failed
void ReleaseSoundDevices();                             // 0x4409c0
int UnloadDeviceSound(int p_sound);                     // 0x440ac0
void ClearAnnouncements();                                 // 0x40cd90

#endif
