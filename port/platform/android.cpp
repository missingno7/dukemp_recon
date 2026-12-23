// What port/android's GameActivity calls. SDL has nothing for the audio focus: while another app speaks, the game is silent but goes on. It also does not
// notice when only the refresh rate of the screen changes.
#ifdef __ANDROID__
#include <jni.h>
#include "port.h"

extern "C" JNIEXPORT void JNICALL Java_org_dukemp_port_GameActivity_silence(JNIEnv *, jclass, jboolean on) { port_sound_silence(on); }

void port_screen_changed(float rate);  // sdl_window.cpp
extern "C" JNIEXPORT void JNICALL Java_org_dukemp_port_GameActivity_refreshRate(JNIEnv *, jclass, jfloat rate) { port_screen_changed(rate); }
#endif
