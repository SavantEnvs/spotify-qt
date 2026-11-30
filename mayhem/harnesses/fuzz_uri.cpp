// User-pasted Spotify links and URIs: lib::uri (protocol/host/path/query parsing and rebuilding,
// percent-encoding) and the lib::spt link helpers url_to_uri / uri_to_id / to_relative_url /
// get_device_url, which do find/rfind/substr index arithmetic on the string.
#include <cstdint>
#include <cstddef>
#include <stdexcept>
#include <string>

#include "common.hpp"
#include "lib/spotify/device.hpp"
#include "lib/spotify/util.hpp"
#include "lib/uri.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	fuzz_log_reset();
	const std::string s(reinterpret_cast<const char *>(data), size);

	try
	{
		// The ctor throws std::runtime_error on a string with no "://" or "." (its contract).
		lib::uri u(s);
		(void) u.hostname();
		(void) u.origin();
		(void) u.pathname();
		(void) u.protocol();
		const auto params = u.get_search_params();
		u.set_search_params(params);
		(void) u.get_url();
	}
	catch (const std::runtime_error &)
	{
	}

	(void) lib::uri::encode(s);
	(void) lib::spt::url_to_uri(s);
	(void) lib::spt::uri_to_id(s);
	(void) lib::spt::to_relative_url(s);
	(void) lib::spt::to_full_url(s);

	lib::spt::device device;
	device.id = "d";
	try
	{
		// Builds a lib::uri from the url, so the same documented runtime_error applies.
		(void) lib::spt::get_device_url(s, device);
	}
	catch (const std::runtime_error &)
	{
	}
	return 0;
}
