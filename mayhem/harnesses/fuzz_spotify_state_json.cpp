// Spotify player-state responses (playback, devices, queue, context, user, track info, playlist
// details), parsed the way lib::spt::api does: nlohmann::json::parse then j.get<T>() running the
// project's from_json (playback.cpp, device.cpp, queue.cpp, ...). Byte 0 picks the type.
#include <cstdint>
#include <cstddef>
#include <string>

#include "common.hpp"
#include "lib/spotify/context.hpp"
#include "lib/spotify/device.hpp"
#include "lib/spotify/error.hpp"
#include "lib/spotify/playback.hpp"
#include "lib/spotify/playlistdetails.hpp"
#include "lib/spotify/queue.hpp"
#include "lib/spotify/trackinfo.hpp"
#include "lib/spotify/user.hpp"
#include "thirdparty/json.hpp"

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
		// api::get checks every response for an error object first.
		if (lib::spt::error::is(j))
		{
			(void) lib::spt::error::error_message(j);
		}
		switch (selector % 7)
		{
			case 0:
			{
				lib::spt::playback p = j.get<lib::spt::playback>();
				(void) p.metadata().dump();
				(void) p.volume();
				(void) p.is_valid();
				nlohmann::json out = p;
				(void) out.dump();
				break;
			}
			case 1:
			{
				auto devices = j.get<std::vector<lib::spt::device>>();
				nlohmann::json out = devices;
				(void) out.dump();
				break;
			}
			case 2:
				(void) j.get<lib::spt::queue>();
				break;
			case 3:
				(void) j.get<lib::spt::context>();
				break;
			case 4:
			{
				lib::spt::user u = j.get<lib::spt::user>();
				nlohmann::json out = u;
				(void) out.dump();
				break;
			}
			case 5:
			{
				lib::spt::track_info i = j.get<lib::spt::track_info>();
				nlohmann::json out = i;
				(void) out.dump();
				break;
			}
			case 6:
			{
				lib::spt::playlist_details d = j.get<lib::spt::playlist_details>();
				nlohmann::json out = d;
				(void) out.dump();
				break;
			}
		}
	}
	catch (const std::exception &)
	{
	}
	return 0;
}
