#pragma once

#include "next-race.hpp"

#include <cstdint>

// Reads iRacing's telemetry shared memory.
class IRacing {
public:
	~IRacing();

	// The upcoming race of the current event; empty when there is none or the sim is not running.
	NextRace poll();

	// Parses a telemetry memory block (the shared memory map's contents).
	// Returns false if the sim is not connected.
	static bool read_state(const char *base, NextRace &race, int &tick);

private:
	void close();

	void *map_ = nullptr;
	const char *view_ = nullptr;
	int last_tick_ = -1;
	uint64_t last_tick_ms_ = 0;
};
