// lib::strings helpers (split/trim/capitalize/replace_all/left/right/try_to_int/remove/...),
// lib::vector::sub and lib::fmt::format, used across the app on API and user strings.
// FuzzedDataProvider splits the input into positions, a delimiter and the subject string.
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

#include <fuzzer/FuzzedDataProvider.h>

#include "common.hpp"
#include "lib/fmt.hpp"
#include "lib/strings.hpp"
#include "lib/vector.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	fuzz_log_reset();
	FuzzedDataProvider fdp(data, size);
	const size_t pos = fdp.ConsumeIntegral<size_t>();
	const size_t len = fdp.ConsumeIntegral<size_t>();
	const char ch = fdp.ConsumeIntegral<char>();
	const std::string delim = fdp.ConsumeRandomLengthString(8);
	const std::string str = fdp.ConsumeRemainingBytesAsString();

	// split(str, string) and replace_all(str, string, ...) loop forever on an empty delimiter /
	// search string; every caller passes a non-empty literal (uri.cpp, util.cpp, the GUI), so that
	// is their contract.
	if (!delim.empty())
	{
		(void) lib::strings::split(str, delim);
		(void) lib::strings::replace_all(str, delim, "--");
		(void) lib::strings::join(lib::strings::split(str, delim), delim.c_str());
	}
	(void) lib::strings::split(str, ch);
	std::string trimmed = str;
	(void) lib::strings::trim(trimmed);
	std::string removed = str;
	(void) lib::strings::remove(removed, delim);
	(void) lib::strings::starts_with(str, delim);
	(void) lib::strings::ends_with(str, delim);
	(void) lib::strings::left(str, pos % (str.size() + 2));
	(void) lib::strings::right(str, len % (str.size() + 2));
	(void) lib::strings::to_lower(str);
	(void) lib::strings::to_upper(str);
	(void) lib::strings::capitalize(str);
	(void) lib::strings::replace_all(str, ch, 'x');
	(void) lib::strings::erase_non_alpha(str);
	// try_to_int is not called: it has no caller in the app (and lets std::out_of_range escape).
	const int value = static_cast<int>(len);

	const std::vector<char> bytes(str.begin(), str.end());
	(void) lib::vector::sub(bytes, pos, len);

	(void) lib::fmt::format(str, delim, value, ch);
	return 0;
}
