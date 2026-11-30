// Harness for test_radio_name_key.py: GetRadioNameKey from
// stories/src/audio/MusicManager.cpp is pasted in at FUNC.
#include <cstring>
#include "stubs.h"
#include "scenarios.h"

#ifndef nil
#define nil NULL
#endif

enum eRadioStation { WILDSTYLE, FLASH_FM, KCHAT, FEVER, V_ROCK, VCPR, RADIO_ESPANTOSO, EMOTION, WAVE, LCFR, RADIO_OFF = 10 };
// Values from stories/src/audio/audio_enums.h.
enum {
	STREAMED_SOUND_CITY_AMBIENT = 11,
	STREAMED_SOUND_AMBSIL_AMBIENT = 23,
	STREAMED_SOUND_RADIO_POLICE = 24,
	STREAMED_SOUND_RADIO_TAXI = 25,
	STREAMED_SOUND_MISSION_COMPLETED = 65,
	NO_TRACK = 67
};

/*@FUNC@*/

static void
stations_show_their_name()
{
	for (int i = 0; i < 10; i++) {
		char want[16];
		snprintf(want, sizeof(want), "FEA_FM%d", i);
		assert(GetRadioNameKey(i) && strcmp(GetRadioNameKey(i), want) == 0);
	}
}

// PS2 0x16aafc: 10-22 print "RADIO OFF".
static void
off_and_ambient_show_radio_off()
{
	for (int i = RADIO_OFF; i < STREAMED_SOUND_AMBSIL_AMBIENT; i++)
		assert(GetRadioNameKey(i) && strcmp(GetRadioNameKey(i), "FEA_NON") == 0);
}

// PS2 jump table 0x3aca00: 23 and above print nothing.
static void
police_taxi_and_rest_show_nothing()
{
	assert(GetRadioNameKey(STREAMED_SOUND_AMBSIL_AMBIENT) == nil);
	assert(GetRadioNameKey(STREAMED_SOUND_RADIO_POLICE) == nil);
	assert(GetRadioNameKey(STREAMED_SOUND_RADIO_TAXI) == nil);
	assert(GetRadioNameKey(STREAMED_SOUND_MISSION_COMPLETED) == nil);
	assert(GetRadioNameKey(NO_TRACK) == nil);
	assert(GetRadioNameKey(-1) == nil);
}

int
main(int argc, char **argv)
{
	SCENARIOS_BEGIN
	SCENARIO(stations_show_their_name)
	SCENARIO(off_and_ambient_show_radio_off)
	SCENARIO(police_taxi_and_rest_show_nothing)
	SCENARIOS_END
}
