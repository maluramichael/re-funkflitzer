#ifndef SOUND_DISPATCH_H
#define SOUND_DISPATCH_H

// the calls of TBSoundDevice on whoever owns sound p_id, names invented; -1 = every device
int PlayDeviceSound(unsigned int p_id, unsigned int p_priority, unsigned int p_flags, int p_pan, int p_volume,
                    int p_frequency);                  // 0x440a20
void StopDeviceSound(int p_id);                        // 0x440a60
int IsDeviceSoundPlaying(unsigned int p_id);           // 0x440aa0
int UnloadDeviceSound(int p_id);                       // 0x440ac0
int SetDeviceEnabled(int p_id, int p_enabled);         // 0x440b10
int SetDeviceVolume(unsigned int p_id, int p_volume);  // 0x440b50

#endif
