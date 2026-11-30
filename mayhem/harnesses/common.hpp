// Shared helpers for the spotify-qt-lib harnesses.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <unistd.h>

#include "lib/paths/paths.hpp"

// lib::paths is abstract (config_file()/cache()); point it at a per-process scratch dir under
// $TMPDIR so the on-disk readers (settings, json_cache) can be driven from fuzz input.
class fuzz_paths: public lib::paths
{
public:
	fuzz_paths()
	{
		const char *tmp = std::getenv("TMPDIR");
		root = std::filesystem::path(tmp != nullptr && *tmp != '\0' ? tmp : "/tmp")
			/ ("spotify-qt-fuzz-" + std::to_string(getpid()));
		std::filesystem::create_directories(root);
	}

	auto config_file() const -> std::filesystem::path override
	{
		return root / "spotify-qt.json";
	}

	auto cache() const -> std::filesystem::path override
	{
		return root / "cache";
	}

	// Each input starts from an empty scratch dir.
	void reset() const
	{
		std::error_code ec;
		std::filesystem::remove_all(root, ec);
		std::filesystem::create_directories(root);
	}

	std::filesystem::path root;
};

#include "lib/logging.hpp"

// lib::log routes through Logging::message, which calls the Qt handler saved by
// Logging::installMessageHandler() (the app installs it in main()). Like upstream's unit tests,
// keep messages off stdout (so no handler is needed) and drop the message history before each
// input so nothing accumulates across inputs.
inline void fuzz_log_reset()
{
	Logging::setLogToStdout(false);
	Logging::clear();
}
