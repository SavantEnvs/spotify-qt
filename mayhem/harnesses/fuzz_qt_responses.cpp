// Spotify responses on the QJsonDocument path (lib::spt::request::parseJson, private, mirrored
// here step for step): error-object detection + message extraction (SpotifyErrorUtil), then
// SpotifySavedItems / Void / PlaylistSnapshot::fromJson. Also the nlohmann-side error helpers.
#include <cstdint>
#include <cstddef>

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

#include "common.hpp"
#include "lib/spotify/error.hpp"
#include "lib/spotify/playlistsnapshot.hpp"
#include "lib/spotify/saveditems.hpp"
#include "lib/spotify/void.hpp"
#include "thirdparty/json.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	fuzz_log_reset();
	const QByteArray bytes(reinterpret_cast<const char *>(data), static_cast<qsizetype>(size));

	QJsonParseError parseError;
	const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
	if (!doc.isNull())
	{
		if (SpotifyErrorUtil::isErrorObject(doc.object()))
		{
			(void) SpotifyErrorUtil::errorMessage(doc.object()).size();
		}
		(void) SpotifySavedItems::fromJson(doc).values().size();
		(void) Void::fromJson(doc);
		(void) PlaylistSnapshot::fromJson(doc.toVariant()).snapshotId().size();
	}

	try
	{
		const nlohmann::json j = nlohmann::json::parse(bytes.constData(),
			bytes.constData() + bytes.size());
		if (SpotifyErrorUtil::isErrorObject(j))
		{
			(void) SpotifyErrorUtil::errorMessage(j).size();
		}
		if (lib::spt::error::is(j))
		{
			(void) lib::spt::error::error_message(j);
		}
	}
	catch (const std::exception &)
	{
	}
	return 0;
}
