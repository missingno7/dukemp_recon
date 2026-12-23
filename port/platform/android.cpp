// What port/android's GameActivity calls. SDL has nothing for the audio focus: while another app speaks, the game is silent but goes on.
#ifdef __ANDROID__
#include <jni.h>
#include "port.h"

extern "C" JNIEXPORT void JNICALL Java_org_dukemp_port_GameActivity_silence(JNIEnv *, jclass, jboolean on) { port_sound_silence(on); }
#endif
