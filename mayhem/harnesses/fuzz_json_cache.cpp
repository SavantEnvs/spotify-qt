// The JSON cache directory (lib::json_cache): byte 0 picks which cache file the rest of the input
// becomes (albuminfo/, playlist/, tracks/, trackInfo/, crash/), then the matching getter loads it
// through lib::json::load and the entity from_json.
#include <cstdint>
#include <cstddef>
#include <fstream>
#include <string>

#include "common.hpp"
#include "lib/cache/jsoncache.hpp"

static const fuzz_paths &paths()
{
	static const fuzz_paths p;
	return p;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	fuzz_log_reset();
	if (size < 1)
	{
		return -1;
	}
	const fuzz_paths &p = paths();
	p.reset();

	static const char *const dirs[] = {"albuminfo", "playlist", "playlist", "tracks", "trackInfo", "crash"};
	static const char *const files[] = {"x.json", "x.json", "playlists.json", "x.json", "x.json", "x.json"};
	const unsigned which = data[0] % 6;

	const auto dir = p.cache() / dirs[which];
	std::filesystem::create_directories(dir);
	{
		std::ofstream file(dir / files[which], std::ios::binary);
		file.write(reinterpret_cast<const char *>(data + 1), static_cast<std::streamsize>(size - 1));
	}

	lib::json_cache cache(p);
	try
	{
		switch (which)
		{
			case 0:
				(void) cache.get_album("x").name.size();
				break;
			case 1:
				(void) cache.get_playlist("x").tracks.size();
				break;
			case 2:
				(void) cache.get_playlists().size();
				break;
			case 3:
				(void) cache.get_tracks("x").size();
				(void) cache.all_tracks().size();
				break;
			case 4:
			{
				lib::spt::track track;
				track.id = "x";
				(void) cache.get_track_info(track).lyrics.size();
				break;
			}
			case 5:
				for (const auto &crash: cache.get_all_crashes())
				{
					(void) crash.to_string();
				}
				break;
		}
	}
	catch (const std::exception &)
	{
		// The app catches std::exception around these getters (from_json type mismatches).
	}
	return 0;
}
