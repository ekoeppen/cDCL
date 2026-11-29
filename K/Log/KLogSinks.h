// SPDX-License-Identifier: CC0-1.0

#ifndef _KLOGSINKS_H
#define _KLOGSINKS_H

#include <K/Log/KLog.h>

#include <cstdio>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace K
{

/// Base sink that writes formatted log records to a FILE* stream.
class StreamSink : public ILogSink
{
public:
	StreamSink( FILE* inStream, bool inOwnsStream );
	~StreamSink() override;

	StreamSink( const StreamSink& ) = delete;
	StreamSink& operator=( const StreamSink& ) = delete;

	bool
	IsOpen() const noexcept
	{
		return mStream != nullptr;
	}

	void Write( const LogRecord& inRecord, std::string_view inFormatted ) override;
	void Flush() override;

protected:
	FILE* mStream;
	bool mOwnsStream;
	std::mutex mMutex;
};

/// Writes formatted log records to stderr (default) or stdout. No ANSI colors.
class ConsoleSink final : public StreamSink
{
public:
	explicit ConsoleSink( bool inUseStdout = false );
};

/// Appends formatted log records to a file.
class FileSink final : public StreamSink
{
public:
	explicit FileSink( const std::string& inPath, bool inAppend = true );
};

struct OwnedLogRecord
{
	std::chrono::system_clock::time_point timestamp;
	std::string category;
	LogLevel level;
	std::string file;
	int line;
	std::string message;
};

/// Stores log records in memory (useful for unit tests and in-memory capture).
class MemorySink final : public ILogSink
{
public:
	explicit MemorySink( size_t inMaxRecords = 0 );
	~MemorySink() override = default;

	bool NeedsFormattedText() const override { return false; }
	void Write( const LogRecord& inRecord, std::string_view inFormatted ) override;

	std::vector<OwnedLogRecord> Records() const;
	size_t Size() const;
	void Clear();

private:
	size_t mMaxRecords;
	mutable std::mutex mMutex;
	std::deque<OwnedLogRecord> mRecords;
};

} // namespace K

#endif // _KLOGSINKS_H
