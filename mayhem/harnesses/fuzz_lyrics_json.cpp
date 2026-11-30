// lrclib.net lyrics responses as LyricsApi parses them: JsonUtil::parse<Lyrics> (get),
// JsonUtil::parseList<Lyrics> (search) and JsonUtil::parse<LyricsError>; Lyrics::fromJson splits
// syncedLyrics into LyricsLine objects whose ctor parses the LRC "[mm:ss.xx] text" timestamp.
// The raw input is also fed straight to LyricsLine, the LRC line parser.
#include <cstdint>
#include <cstddef>

#include <QByteArray>
#include <QString>

#include "common.hpp"
#include "lib/json.hpp"
#include "lib/lyrics/error.hpp"
#include "lib/lyrics/line.hpp"
#include "lib/lyrics/lyrics.hpp"

static void touch(const Lyrics &lyrics)
{
	(void) lyrics.id();
	(void) lyrics.trackName().size();
	(void) lyrics.duration();
	(void) lyrics.instrumental();
	(void) lyrics.plainLyrics().size();
	for (const LyricsLine &line: lyrics.syncedLyrics())
	{
		(void) line.timestamp();
		(void) line.text().size();
	}
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	fuzz_log_reset();
	const QByteArray bytes(reinterpret_cast<const char *>(data), static_cast<qsizetype>(size));

	const auto one = JsonUtil::parse<Lyrics>(bytes);
	if (one.success())
	{
		touch(one.value());
	}

	const auto list = JsonUtil::parseList<Lyrics>(bytes);
	if (list.success())
	{
		for (const Lyrics &lyrics: list.value())
		{
			touch(lyrics);
		}
	}

	const auto error = JsonUtil::parse<LyricsError>(bytes);
	if (error.success())
	{
		(void) error.value().message().size();
		(void) error.value().statusCode();
	}

	const LyricsLine line(QString::fromUtf8(bytes));
	(void) line.timestamp();
	(void) line.text().size();
	return 0;
}
