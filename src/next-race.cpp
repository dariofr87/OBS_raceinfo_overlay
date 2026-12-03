#include "next-race.hpp"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

std::string find_session_field(const char *yaml, size_t len, int session_num, const char *field)
{
	const std::string doc(yaml, strnlen(yaml, len));
	const std::string key = "SessionNum: " + std::to_string(session_num);
	const std::string name = std::string(field) + ": ";

	size_t pos = 0;
	while ((pos = doc.find(key, pos)) != std::string::npos) {
		pos += key.size();
		if (pos < doc.size() && std::isdigit(static_cast<unsigned char>(doc[pos])))
			continue; // e.g. SessionNum: 1 vs SessionNum: 10

		// The field belongs to this entry only if it comes before the next one.
		const size_t next = doc.find("SessionNum:", pos);
		const size_t found = doc.find(name, pos);
		if (found == std::string::npos || (next != std::string::npos && found > next))
			return {};

		const size_t start = found + name.size();
		const size_t end = doc.find_first_of("\r\n", start);
		return doc.substr(start, end == std::string::npos ? std::string::npos : end - start);
	}
	return {};
}

// Race, Heat Race, ...
static bool is_race(const std::string &session_type)
{
	return session_type.find("Race") != std::string::npos;
}

int find_series_id(const char *yaml, size_t len)
{
	const std::string doc(yaml, strnlen(yaml, len));
	const std::string key = " SeriesID: ";
	const size_t pos = doc.find(key);
	return pos == std::string::npos ? 0 : atoi(doc.c_str() + pos + key.size());
}

double seconds_to_race(const char *yaml, size_t len, int session_num, double time_remain)
{
	if (time_remain < 0 || is_race(find_session_field(yaml, len, session_num, "SessionType")))
		return -1.0;

	double total = time_remain;
	for (int n = session_num + 1;; n++) {
		const std::string type = find_session_field(yaml, len, n, "SessionType");
		if (type.empty())
			return -1.0;
		if (is_race(type))
			return total;

		// "600.0000 sec" or "unlimited".
		const std::string length = find_session_field(yaml, len, n, "SessionTime");
		char *end = nullptr;
		const double s = strtod(length.c_str(), &end);
		if (end == length.c_str() || s < 0)
			return -1.0;
		total += s;
	}
}

std::string format_countdown(double seconds)
{
	const long t = seconds > 0 ? static_cast<long>(std::ceil(seconds)) : 0;
	char buf[32];
	if (t >= 3600)
		snprintf(buf, sizeof(buf), "%ld:%02ld:%02ld", t / 3600, t / 60 % 60, t % 60);
	else
		snprintf(buf, sizeof(buf), "%ld:%02ld", t / 60, t % 60);
	return buf;
}

std::string next_race_text(const NextRace &race, const std::string &series_name)
{
	if (race.seconds < 0)
		return {};
	const std::string when = "starts in " + format_countdown(race.seconds);
	return series_name.empty() ? when : series_name + " - " + when;
}
