// Harness for test_train_station_text.py: the station tables, the GXT key
// tables and FindTrainStationText from stories/src/vehicles/Train.cpp are
// pasted in at TABLES and HELPER.
#include "stubs.h"
#include "scenarios.h"

/*@TABLES@*/

/*@HELPER@*/

static const float EL_LAST_NODE_T = 2700.0f;
static const float SUBWAY_LAST_NODE_T = 4000.0f;

static int32
El(float curT, float rear, int32 *station)
{
	*station = -1;
	return FindTrainStationText(rear, curT, EL_LAST_NODE_T, StationDist, 3, station);
}

static void
subway_table_is_ps2()
{
	// PS2 0x39a4b0
	assert(StationDist_S[0] == 57.0f);
	assert(StationDist_S[1] == 1389.5f);
	assert(StationDist_S[2] == 2333.5f);
	assert(StationDist_S[3] == 3988.0f);
	// PS2 0x39a4a0
	assert(StationDist[0] == 873.0f && StationDist[1] == 1522.0f && StationDist[2] == 2481.0f);
}

// Station 1 stop at 1537, mid = 1537 - (1537 - 873) / 2 = 1205; rear + 15 = 1015 is in (905, 1205).
static void
next_stop_window()
{
	int32 station;
	assert(El(1000.0f, 1000.0f, &station) == TRAIN_STATION_TEXT_NEXT);
	assert(station == 1);
}

// rear + 15 = 1530 is in (1507, 1537).
static void
current_stop_window()
{
	int32 station;
	assert(El(1510.0f, 1515.0f, &station) == TRAIN_STATION_TEXT_CURRENT);
	assert(station == 1);
}

// rear + 15 = 1315 is past mid (1205) and before the stop window (1507).
static void
gap_draws_nothing()
{
	int32 station;
	assert(El(1300.0f, 1300.0f, &station) == TRAIN_STATION_TEXT_NONE);
}

// Past the last station: station 0 is at 2700 + 873 + 1 = 3574, mid = 3027.5; 2815 is in (2727.5, 3027.5).
static void
wrap_to_station_zero()
{
	int32 station;
	assert(El(2600.0f, 2800.0f, &station) == TRAIN_STATION_TEXT_NEXT);
	assert(station == 0);
}

// Subway station 1 stop at 1389.5 + 15 = 1404.5; rear + 15 = 1395 is in (1374.5, 1404.5).
static void
subway_current_stop()
{
	int32 station = -1;
	assert(FindTrainStationText(1380.0f, 1380.0f, SUBWAY_LAST_NODE_T, StationDist_S, 4, &station) == TRAIN_STATION_TEXT_CURRENT);
	assert(station == 1);
}

static void
station_keys_order()
{
	assert(strcmp(ElStationTextKeys[0], "TRAIN_3") == 0);
	assert(strcmp(ElStationTextKeys[1], "TRAIN_2") == 0);
	assert(strcmp(ElStationTextKeys[2], "TRAIN_1") == 0);
	assert(strcmp(SubwayStationTextKeys[0], "SUBWAY4") == 0);
	assert(strcmp(SubwayStationTextKeys[1], "SUBWAY2") == 0);
	assert(strcmp(SubwayStationTextKeys[2], "SUBWAY1") == 0);
	assert(strcmp(SubwayStationTextKeys[3], "SUBWAY3") == 0);
}

int
main(int argc, char **argv)
{
	SCENARIOS_BEGIN
	SCENARIO(subway_table_is_ps2)
	SCENARIO(next_stop_window)
	SCENARIO(current_stop_window)
	SCENARIO(gap_draws_nothing)
	SCENARIO(wrap_to_station_zero)
	SCENARIO(subway_current_stop)
	SCENARIO(station_keys_order)
	SCENARIOS_END
}
