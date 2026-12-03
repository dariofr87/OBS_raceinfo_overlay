// Standalone test for session info parsing and telemetry reading:
//   g++ -std=c++17 -Isrc tests/test_logic.cpp src/iracing.cpp src/next-race.cpp -o test_logic && ./test_logic
#include "iracing.hpp"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

static const char YAML[] = "WeekendInfo:\n TrackName: spa\n SeriesID: 231\nSessionInfo:\n Sessions:\n"
			   " - SessionNum: 0\n   SessionLaps: unlimited\n   SessionTime: 1800.0000 sec\n"
			   "   SessionType: Practice\n"
			   " - SessionNum: 1\n   SessionTime: 480.0000 sec\n   SessionType: Lone Qualify\n"
			   " - SessionNum: 2\n   SessionType: Race\n"
			   " - SessionNum: 10\n   SessionType: Warmup\n";

// Builds a fake iRacing shared memory block.
static std::vector<char> make_memory(int status, int session, double remain)
{
	std::vector<char> mem(4096, 0);
	int *h = reinterpret_cast<int *>(mem.data());
	const char *names[] = {"SessionNum", "SessionTimeRemain"};
	h[1] = status;
	h[4] = sizeof(YAML); // sessionInfoLen
	h[5] = 2048;         // sessionInfoOffset
	h[6] = 2;            // numVars
	h[7] = 112;          // varHeaderOffset
	h[8] = 2;            // numBuf
	h[9] = 16;           // bufLen
	h[12] = 5;           // varBuf[0].tickCount (older)
	h[13] = 1024;        // varBuf[0].bufOffset
	h[16] = 6;           // varBuf[1].tickCount (newest)
	h[17] = 1536;        // varBuf[1].bufOffset
	for (int i = 0; i < 2; i++) {
		char *v = mem.data() + 112 + i * 144;
		int type = i == 0 ? 2 : 5, offset = i * 8;
		memcpy(v, &type, 4);
		memcpy(v + 4, &offset, 4);
		strcpy(v + 16, names[i]);
	}
	char *buf = mem.data() + 1536;
	memcpy(buf, &session, 4);
	memcpy(buf + 8, &remain, 8);
	const int stale = 2; // the older buffer must be ignored
	memcpy(mem.data() + 1024, &stale, 4);
	memcpy(mem.data() + 2048, YAML, sizeof(YAML));
	return mem;
}

int main()
{
	assert(find_session_field(YAML, sizeof(YAML), 0, "SessionType") == "Practice");
	assert(find_session_field(YAML, sizeof(YAML), 1, "SessionType") == "Lone Qualify");
	assert(find_session_field(YAML, sizeof(YAML), 10, "SessionType") == "Warmup");
	assert(find_session_field(YAML, sizeof(YAML), 1, "SessionTime") == "480.0000 sec");
	assert(find_session_field(YAML, sizeof(YAML), 2, "SessionTime").empty()); // not in this entry
	assert(find_session_field(YAML, sizeof(YAML), 3, "SessionType").empty());

	assert(find_series_id(YAML, sizeof(YAML)) == 231);
	assert(find_series_id("WeekendInfo:\n", 13) == 0);

	assert(seconds_to_race(YAML, sizeof(YAML), 0, 750.0) == 750.0 + 480.0);
	assert(seconds_to_race(YAML, sizeof(YAML), 1, 100.0) == 100.0);
	assert(seconds_to_race(YAML, sizeof(YAML), 2, 100.0) < 0);  // in the race
	assert(seconds_to_race(YAML, sizeof(YAML), 10, 100.0) < 0); // no race after
	assert(seconds_to_race(YAML, sizeof(YAML), 0, -1.0) < 0);
	static const char UNLIMITED[] = " - SessionNum: 0\n   SessionType: Practice\n"
					" - SessionNum: 1\n   SessionTime: unlimited\n   SessionType: Open Qualify\n"
					" - SessionNum: 2\n   SessionType: Heat Race\n";
	assert(seconds_to_race(UNLIMITED, sizeof(UNLIMITED), 0, 60.0) < 0);
	assert(seconds_to_race(UNLIMITED, sizeof(UNLIMITED), 1, 60.0) == 60.0);

	assert(format_countdown(754.0) == "12:34");
	assert(format_countdown(753.2) == "12:34");
	assert(format_countdown(3725.0) == "1:02:05");
	assert(format_countdown(-3.0) == "0:00");
	assert(next_race_text({231, 754.0}, "Formula Vee") == "Formula Vee - starts in 12:34");
	assert(next_race_text({0, 754.0}, "") == "starts in 12:34");
	assert(next_race_text({231, -1.0}, "Formula Vee").empty());

	NextRace race;
	int tick = 0;
	auto mem = make_memory(1, 0, 750.0);
	assert(IRacing::read_state(mem.data(), race, tick) && tick == 6);
	assert(race.series_id == 231 && race.seconds == 750.0 + 480.0);
	mem = make_memory(1, 2, 750.0);
	assert(IRacing::read_state(mem.data(), race, tick) && race.seconds < 0);
	mem = make_memory(0, 0, 750.0);
	assert(!IRacing::read_state(mem.data(), race, tick));

	puts("all tests passed");
	return 0;
}
