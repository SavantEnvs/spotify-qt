// The on-disk settings file: the input is written as the config file, then lib::settings's
// constructor loads it (settings.cpp load -> from_json for general/spotify/account/qt, enum
// conversions). The loaded settings are re-serialised and saved, as the app does on exit.
#include <cstdint>
#include <cstddef>
#include <fstream>

#include "common.hpp"
#include "lib/settings.hpp"

static const fuzz_paths &paths()
{
	static const fuzz_paths p;
	return p;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	fuzz_log_reset();
	const fuzz_paths &p = paths();
	p.reset();
	{
		std::ofstream file(p.config_file(), std::ios::binary);
		file.write(reinterpret_cast<const char *>(data), static_cast<std::streamsize>(size));
	}

	// No try/catch: load() catches nlohmann::json::exception itself and the app constructs its
	// settings unguarded at startup, so anything else escaping is a crash there too.
	lib::settings settings(p);
	(void) settings.to_json().dump();
	(void) settings.get_dark_theme();
	settings.save();
	return 0;
}
