// GitHub (releases, contributors) and DuckDuckGo instant-answer responses, parsed the way
// lib::gh::api / lib::ddg::api do: nlohmann::json::parse then get<T>() into the project's from_json.
// Byte 0 picks the type.
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

#include "common.hpp"
#include "lib/github/contributor.hpp"
#include "lib/github/release.hpp"
#include "lib/search/link.hpp"
#include "lib/search/results.hpp"
#include "thirdparty/json.hpp"

static void touch(const std::vector<lib::ddg::link> &links)
{
	for (const auto &l: links)
	{
		(void) l.url();
		(void) l.title();
	}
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
		switch (selector % 4)
		{
			case 0:
				(void) j.get<lib::gh::release>().body.size();
				break;
			case 1:
				(void) j.get<std::vector<lib::gh::contributor>>().size();
				break;
			case 2:
			{
				auto r = j.get<lib::ddg::results>();
				touch(r.content);
				touch(r.meta);
				break;
			}
			case 3:
			{
				auto l = j.get<lib::ddg::link>();
				(void) l.url();
				(void) l.title();
				break;
			}
		}
	}
	catch (const std::exception &)
	{
	}
	return 0;
}
