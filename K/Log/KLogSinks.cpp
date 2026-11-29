// SPDX-License-Identifier: CC0-1.0
 
#include <K/Log/KLogSinks.h>

namespace K
{

// ------------------------------------------------------------------------- //
//  * StreamSink
// ------------------------------------------------------------------------- //
StreamSink::StreamSink( FILE* inStream, bool inOwnsStream ) : mStream( inStream ), mOwnsStream( inOwnsStream )
{
}

StreamSink::~StreamSink()
{
	if ( mStream != nullptr && mOwnsStream )
	{
		std::fflush( mStream );
		std::fclose( mStream );
		mStream = nullptr;
	}
}

void
StreamSink::Write( const LogRecord& inRecord, std::string_view inFormatted )
{
	std::lock_guard<std::mutex> lock( mMutex );
	if ( mStream == nullptr )
	{
		return;
	}
	(void) std::fwrite( inFormatted.data(), 1, inFormatted.size(), mStream );
	(void) std::fputc( '\n', mStream );
	if ( inRecord.level == LogLevel::Error || inRecord.level == LogLevel::Fatal )
	{
		std::fflush( mStream );
	}
}

void
StreamSink::Flush()
{
	std::lock_guard<std::mutex> lock( mMutex );
	if ( mStream != nullptr )
	{
		std::fflush( mStream );
	}
}

// ------------------------------------------------------------------------- //
//  * ConsoleSink
// ------------------------------------------------------------------------- //
ConsoleSink::ConsoleSink( bool inUseStdout ) : StreamSink( inUseStdout ? stdout : stderr, false )
{
}

// ------------------------------------------------------------------------- //
//  * FileSink
// ------------------------------------------------------------------------- //
FileSink::FileSink( const std::string& inPath, bool inAppend )
    : StreamSink( std::fopen( inPath.c_str(), inAppend ? "a" : "w" ), true )
{
}

// ------------------------------------------------------------------------- //
//  * MemorySink
// ------------------------------------------------------------------------- //
MemorySink::MemorySink( size_t inMaxRecords ) : mMaxRecords( inMaxRecords )
{
}

void
MemorySink::Write( const LogRecord& inRecord, std::string_view /*inFormatted*/ )
{
	OwnedLogRecord owned{ inRecord.timestamp, std::string( inRecord.category ),
	                      inRecord.level,     inRecord.file ? std::string( inRecord.file ) : std::string(),
	                      inRecord.line,      std::string( inRecord.message ) };

	std::lock_guard<std::mutex> lock( mMutex );
	if ( mMaxRecords > 0 && mRecords.size() >= mMaxRecords )
	{
		mRecords.pop_front();
	}
	mRecords.push_back( std::move( owned ) );
}

std::vector<OwnedLogRecord>
MemorySink::Records() const
{
	std::lock_guard<std::mutex> lock( mMutex );
	return { mRecords.begin(), mRecords.end() };
}

size_t
MemorySink::Size() const
{
	std::lock_guard<std::mutex> lock( mMutex );
	return mRecords.size();
}

void
MemorySink::Clear()
{
	std::lock_guard<std::mutex> lock( mMutex );
	mRecords.clear();
}

} // namespace K
