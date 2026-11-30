// Spotify Web API entity responses (tracks, albums, artists, playlists, shows, episodes, saved
// albums, search results, paged tracks), parsed the way lib::spt::api does: nlohmann::json::parse
// then j.get<T>(), which runs the project's from_json (track.cpp, album.cpp, ... date_time::parse).
// Byte 0 picks the response type; the rest is the JSON body. nlohmann throws on type mismatch by
// design and the app catches std::exception around every parse (request.hpp), so do we.
#include <cstdint>
#include <cstddef>
#include <string>

#include "common.hpp"
#include "lib/spotify/album.hpp"
#include "lib/spotify/artist.hpp"
#include "lib/spotify/episode.hpp"
#include "lib/spotify/page.hpp"
#include "lib/spotify/playlist.hpp"
#include "lib/spotify/savedalbum.hpp"
#include "lib/spotify/searchresults.hpp"
#include "lib/spotify/show.hpp"
#include "lib/spotify/track.hpp"
#include "thirdparty/json.hpp"

template<typename T>
static void roundtrip(const nlohmann::json &j)
{
	T item = j.get<T>();
	nlohmann::json out = item;
	(void) out.dump();
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	fuzz_log_reset();
	if (size < 1)
	{
		return -1;
	}
	const uint8_t selector = data[0];
	const std::string body(reinterpret_cast<const char *>(data + 1), size - 1);

	try
	{
		const nlohmann::json j = nlohmann::json::parse(body);
		switch (selector % 9)
		{
			case 0:
			{
				lib::spt::track t = j.get<lib::spt::track>();
				(void) t.title();
				(void) t.details();
				(void) t.image_small();
				(void) t.image_large();
				(void) t.is_valid();
				nlohmann::json out = t;
				(void) out.dump();
				break;
			}
			case 1:
				roundtrip<lib::spt::album>(j);
				break;
			case 2:
				roundtrip<lib::spt::artist>(j);
				break;
			case 3:
				roundtrip<lib::spt::playlist>(j);
				break;
			case 4:
				(void) j.get<lib::spt::show>();
				break;
			case 5:
				(void) j.get<lib::spt::episode>();
				break;
			case 6:
				roundtrip<lib::spt::saved_album>(j);
				break;
			case 7:
				roundtrip<lib::spt::search_results>(j);
				break;
			case 8:
			{
				auto page = j.get<lib::spt::page<lib::spt::track>>();
				for (const auto &t: page.items)
				{
					(void) t.title();
					(void) t.details();
				}
				break;
			}
		}
	}
	catch (const std::exception &)
	{
	}
	return 0;
}
