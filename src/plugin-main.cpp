/*
OBS_raceinfo_overlay
Shows the upcoming iRacing race (series, logo, start countdown) in OBS sources.

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>

#include "iracing.hpp"

#include <QTimer>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

static constexpr int POLL_MS = 250;
// Sources the plugin fills, if the user has added them.
static constexpr const char *NEXT_RACE_TEXT = "iR Next Race";
static constexpr const char *SERIES_LOGO = "iR Series Logo";

static IRacing g_iracing;
static QTimer *g_timer = nullptr;
// series.json: { "<series id>": "<series name>", ... }
static obs_data_t *g_series = nullptr;

// Sets a string setting of a source by name, only if it changed. No-op if the source is missing.
static void set_source_string(const char *name, const char *key, const std::string &value)
{
	obs_source_t *source = obs_get_source_by_name(name);
	if (!source)
		return;
	obs_data_t *settings = obs_source_get_settings(source);
	if (value != obs_data_get_string(settings, key)) {
		obs_data_set_string(settings, key, value.c_str());
		obs_source_update(source, settings);
	}
	obs_data_release(settings);
	obs_source_release(source);
}

// Fills the "iR Next Race" text source and the "iR Series Logo" image source.
static void update_next_race(const NextRace &race)
{
	const std::string id = std::to_string(race.series_id);
	const bool upcoming = race.seconds >= 0;
	const std::string name = upcoming && g_series ? obs_data_get_string(g_series, id.c_str()) : "";
	set_source_string(NEXT_RACE_TEXT, "text", next_race_text(race, name));

	std::string logo;
	if (upcoming && race.series_id) {
		char *path = obs_module_file(("logos/" + id + ".png").c_str());
		if (path)
			logo = path;
		bfree(path);
	}
	set_source_string(SERIES_LOGO, "file", logo);
}

static void tick()
{
	update_next_race(g_iracing.poll());
}

static void frontend_event(enum obs_frontend_event event, void *)
{
	if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING && !g_timer) {
		g_timer = new QTimer();
		QObject::connect(g_timer, &QTimer::timeout, tick);
		g_timer->start(POLL_MS);
	} else if (event == OBS_FRONTEND_EVENT_EXIT && g_timer) {
		delete g_timer;
		g_timer = nullptr;
	}
}

bool obs_module_load(void)
{
	char *series = obs_module_file("series.json");
	g_series = series ? obs_data_create_from_json_file(series) : nullptr;
	bfree(series);

	obs_frontend_add_event_callback(frontend_event, nullptr);
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_unload(void)
{
	obs_frontend_remove_event_callback(frontend_event, nullptr);
	obs_data_release(g_series);
	g_series = nullptr;
	obs_log(LOG_INFO, "plugin unloaded");
}
