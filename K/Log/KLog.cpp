// SPDX-License-Identifier: CC0-1.0

#include <K/Log/KLog.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <map>
#include <mutex>

namespace K
{

namespace
{

struct LogState
{
	std::mutex mutex;
	std::atomic<uint8_t> defaultLevel{ static_cast<uint8_t>( LogLevel::Warn ) };
	std::atomic<uint8_t> maxEnabledLevel{ static_cast<uint8_t>( LogLevel::Warn ) };
	std::atomic<bool> hasOverrides{ false };
	std::map<std::string, LogLevel, std::less<>> overrides;
	using SinkList = std::vector<std::shared_ptr<ILogSink>>;
	std::shared_ptr<const SinkList> sinks = std::make_shared<const SinkList>();
};

LogState&
GetState()
{
	static LogState sState;
	return sState;
}

void
RecomputeBounds( LogState& inState ) noexcept
{
	uint8_t maxLevel = inState.defaultLevel.load( std::memory_order_relaxed );
	for ( const auto& [name, level] : inState.overrides )
	{
		maxLevel = std::max( maxLevel, static_cast<uint8_t>( level ) );
	}
	inState.hasOverrides.store( !inState.overrides.empty(), std::memory_order_relaxed );
	inState.maxEnabledLevel.store( maxLevel, std::memory_order_relaxed );
}

std::string_view
Trim( std::string_view inStr ) noexcept
{
	while ( !inStr.empty() &&
	        ( inStr.front() == ' ' || inStr.front() == '\t' || inStr.front() == '\r' || inStr.front() == '\n' ) )
	{
		inStr.remove_prefix( 1 );
	}
	while ( !inStr.empty() &&
	        ( inStr.back() == ' ' || inStr.back() == '\t' || inStr.back() == '\r' || inStr.back() == '\n' ) )
	{
		inStr.remove_suffix( 1 );
	}
	return inStr;
}

} // namespace

// ------------------------------------------------------------------------- //
//  * ScopedLogLevel
// ------------------------------------------------------------------------- //
ScopedLogLevel::ScopedLogLevel( std::string_view inCategory, LogLevel inLevel )
    : mCategory( inCategory ), mPreviousLevel( LogLevel::Warn ), mHadOverride( false )
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	auto it = state.overrides.find( mCategory );
	if ( it != state.overrides.end() )
	{
		mHadOverride = true;
		mPreviousLevel = it->second;
		it->second = inLevel;
	}
	else
	{
		state.overrides.emplace( mCategory, inLevel );
	}
	RecomputeBounds( state );
}

ScopedLogLevel::~ScopedLogLevel()
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	if ( mHadOverride )
	{
		state.overrides[mCategory] = mPreviousLevel;
	}
	else
	{
		state.overrides.erase( mCategory );
	}
	RecomputeBounds( state );
}

// ------------------------------------------------------------------------- //
//  * Log
// ------------------------------------------------------------------------- //
void
Log::SetDefaultLevel( LogLevel inLevel )
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	state.defaultLevel.store( static_cast<uint8_t>( inLevel ), std::memory_order_relaxed );
	state.overrides.clear();
	RecomputeBounds( state );
}

LogLevel
Log::GetDefaultLevel() noexcept
{
	return static_cast<LogLevel>( GetState().defaultLevel.load( std::memory_order_relaxed ) );
}

void
Log::SetCategoryLevel( std::string_view inCategory, LogLevel inLevel )
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	state.overrides.insert_or_assign( std::string( inCategory ), inLevel );
	RecomputeBounds( state );
}

void
Log::ClearCategoryLevel( std::string_view inCategory )
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	auto it = state.overrides.find( inCategory );
	if ( it != state.overrides.end() )
	{
		state.overrides.erase( it );
		RecomputeBounds( state );
	}
}

LogLevel
Log::GetCategoryLevel( std::string_view inCategory )
{
	auto& state = GetState();
	if ( !state.hasOverrides.load( std::memory_order_relaxed ) )
	{
		return static_cast<LogLevel>( state.defaultLevel.load( std::memory_order_relaxed ) );
	}
	std::lock_guard<std::mutex> lock( state.mutex );
	auto it = state.overrides.find( inCategory );
	if ( it != state.overrides.end() )
	{
		return it->second;
	}
	return static_cast<LogLevel>( state.defaultLevel.load( std::memory_order_relaxed ) );
}

bool
Log::IsEnabled( std::string_view inCategory, LogLevel inLevel ) noexcept
{
	if ( inLevel == LogLevel::Off )
	{
		return false;
	}
	const auto levelVal = static_cast<uint8_t>( inLevel );
	auto& state = GetState();
	if ( levelVal > state.maxEnabledLevel.load( std::memory_order_relaxed ) )
	{
		return false;
	}
	if ( !state.hasOverrides.load( std::memory_order_relaxed ) )
	{
		return levelVal <= state.defaultLevel.load( std::memory_order_relaxed );
	}
	std::lock_guard<std::mutex> lock( state.mutex );
	auto it = state.overrides.find( inCategory );
	const uint8_t effective = ( it != state.overrides.end() )
	                              ? static_cast<uint8_t>( it->second )
	                              : state.defaultLevel.load( std::memory_order_relaxed );
	return levelVal <= effective;
}

bool
Log::Configure( std::string_view inSpec )
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );

	bool allOk = true;
	size_t pos = 0;

	while ( pos <= inSpec.size() )
	{
		size_t comma = inSpec.find( ',', pos );
		std::string_view token =
		    ( comma == std::string_view::npos ) ? inSpec.substr( pos ) : inSpec.substr( pos, comma - pos );
		token = Trim( token );

		if ( !token.empty() )
		{
			size_t eq = token.find( '=' );
			if ( eq == std::string_view::npos )
			{
				auto level = ParseLogLevel( token );
				if ( level.has_value() )
				{
					state.defaultLevel.store( static_cast<uint8_t>( *level ), std::memory_order_relaxed );
					state.overrides.clear();
				}
				else
				{
					allOk = false;
				}
			}
			else
			{
				std::string_view name = Trim( token.substr( 0, eq ) );
				std::string_view levelStr = Trim( token.substr( eq + 1 ) );
				auto level = ParseLogLevel( levelStr );
				if ( !name.empty() && level.has_value() )
				{
					state.overrides.insert_or_assign( std::string( name ), *level );
				}
				else
				{
					allOk = false;
				}
			}
		}

		if ( comma == std::string_view::npos )
		{
			break;
		}
		pos = comma + 1;
	}

	RecomputeBounds( state );
	return allOk;
}

bool
Log::ConfigureFromEnv( const char* inEnvVarName )
{
	if ( inEnvVarName == nullptr || inEnvVarName[0] == '\0' )
	{
		return false;
	}
	const char* value = std::getenv( inEnvVarName );
	if ( value == nullptr || value[0] == '\0' )
	{
		return false;
	}
	return Configure( value );
}

namespace
{

std::string_view
FormatRecordToBuffer( const LogRecord& inRecord, char* inBuffer, size_t inBufferSize, std::string& outFallback )
{
	const auto secTp = std::chrono::floor<std::chrono::seconds>( inRecord.timestamp );
	const auto seconds = std::chrono::system_clock::to_time_t( secTp );

	thread_local bool sHasCachedTime = false;
	thread_local std::time_t sLastSec = 0;
	thread_local char sCachedTime[9] = {};
	if ( !sHasCachedTime || seconds != sLastSec )
	{
		std::tm local{};
#ifdef _WIN32
		localtime_s( &local, &seconds );
#else
		localtime_r( &seconds, &local );
#endif
		std::snprintf( sCachedTime, sizeof( sCachedTime ), "%02d:%02d:%02d", local.tm_hour, local.tm_min, local.tm_sec );
		sLastSec = seconds;
		sHasCachedTime = true;
	}

	const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>( inRecord.timestamp - secTp ).count();
	const std::string_view levelStr = LogLevelToString( inRecord.level );

	char header[64];
	int headerLen = std::snprintf( header, sizeof( header ), "%s.%03d %-5s ", sCachedTime, static_cast<int>( millis ),
	                               levelStr.data() );
	const size_t safeHeaderLen = headerLen > 0 ? static_cast<size_t>( headerLen ) : 0;
	const size_t prefixLen = safeHeaderLen + inRecord.category.size() + 1;

	if ( inRecord.message.find( '\n' ) == std::string_view::npos && prefixLen + inRecord.message.size() <= inBufferSize )
	{
		char* p = inBuffer;
		if ( safeHeaderLen > 0 )
		{
			std::memcpy( p, header, safeHeaderLen );
			p += safeHeaderLen;
		}
		if ( !inRecord.category.empty() )
		{
			std::memcpy( p, inRecord.category.data(), inRecord.category.size() );
			p += inRecord.category.size();
		}
		*p++ = ' ';
		if ( !inRecord.message.empty() )
		{
			std::memcpy( p, inRecord.message.data(), inRecord.message.size() );
			p += inRecord.message.size();
		}
		return std::string_view( inBuffer, static_cast<size_t>( p - inBuffer ) );
	}

	std::string prefix;
	prefix.reserve( prefixLen );
	if ( safeHeaderLen > 0 )
	{
		prefix.append( header, safeHeaderLen );
	}
	prefix.append( inRecord.category );
	prefix.push_back( ' ' );

	outFallback.clear();
	outFallback.reserve( prefix.size() + inRecord.message.size() );

	size_t start = 0;
	while ( true )
	{
		size_t nl = inRecord.message.find( '\n', start );
		outFallback.append( prefix );
		if ( nl == std::string_view::npos )
		{
			outFallback.append( inRecord.message.substr( start ) );
			break;
		}
		outFallback.append( inRecord.message.substr( start, nl - start ) );
		outFallback.push_back( '\n' );
		start = nl + 1;
	}

	return outFallback;
}

} // namespace

void
Log::AddSink( std::shared_ptr<ILogSink> inSink )
{
	if ( !inSink )
	{
		return;
	}
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	auto next = std::make_shared<LogState::SinkList>( *state.sinks );
	next->push_back( std::move( inSink ) );
	state.sinks = std::move( next );
}

void
Log::RemoveSink( const std::shared_ptr<ILogSink>& inSink )
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	auto next = std::make_shared<LogState::SinkList>( *state.sinks );
	next->erase( std::remove( next->begin(), next->end(), inSink ), next->end() );
	state.sinks = std::move( next );
}

void
Log::ClearSinks()
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	state.sinks = std::make_shared<const LogState::SinkList>();
}

void
Log::FlushAll()
{
	std::shared_ptr<const LogState::SinkList> sinksSnapshot;
	{
		auto& state = GetState();
		std::lock_guard<std::mutex> lock( state.mutex );
		sinksSnapshot = state.sinks;
	}
	for ( const auto& sink : *sinksSnapshot )
	{
		sink->Flush();
	}
}

void
Log::Reset()
{
	auto& state = GetState();
	std::lock_guard<std::mutex> lock( state.mutex );
	state.defaultLevel.store( static_cast<uint8_t>( LogLevel::Warn ), std::memory_order_relaxed );
	state.overrides.clear();
	RecomputeBounds( state );
	state.sinks = std::make_shared<const LogState::SinkList>();
}

void
Log::LogMessage( std::string_view inCategory, LogLevel inLevel, const char* inFile, int inLine,
                 std::string_view inMessage )
{
	if ( !IsEnabled( inCategory, inLevel ) )
	{
		return;
	}

	std::shared_ptr<const LogState::SinkList> sinksSnapshot;
	{
		auto& state = GetState();
		std::lock_guard<std::mutex> lock( state.mutex );
		sinksSnapshot = state.sinks;
	}
	if ( sinksSnapshot->empty() )
	{
		return;
	}

	LogRecord record{ std::chrono::system_clock::now(), inCategory, inLevel, inFile, inLine, inMessage };

	bool needsFormat = false;
	for ( const auto& sink : *sinksSnapshot )
	{
		if ( sink->NeedsFormattedText() )
		{
			needsFormat = true;
			break;
		}
	}

	char stackBuf[1024];
	std::string fallbackBuf;
	std::string_view formatted;
	if ( needsFormat )
	{
		formatted = FormatRecordToBuffer( record, stackBuf, sizeof( stackBuf ), fallbackBuf );
	}

	for ( const auto& sink : *sinksSnapshot )
	{
		sink->Write( record, formatted );
	}
}

void
Log::LogV( std::string_view inCategory, LogLevel inLevel, const char* inFile, int inLine, const char* inFormat,
           va_list inArgs )
{
	if ( !IsEnabled( inCategory, inLevel ) || inFormat == nullptr )
	{
		return;
	}

	char stackBuf[1024];
	va_list argsCopy;
	va_copy( argsCopy, inArgs );
	int needed = std::vsnprintf( stackBuf, sizeof( stackBuf ), inFormat, inArgs );
	if ( needed < 0 )
	{
		va_end( argsCopy );
		return;
	}

	if ( static_cast<size_t>( needed ) < sizeof( stackBuf ) )
	{
		va_end( argsCopy );
		LogMessage( inCategory, inLevel, inFile, inLine, std::string_view( stackBuf, static_cast<size_t>( needed ) ) );
		return;
	}

	std::vector<char> heapBuf( static_cast<size_t>( needed ) + 1 );
	int written = std::vsnprintf( heapBuf.data(), heapBuf.size(), inFormat, argsCopy );
	va_end( argsCopy );
	if ( written > 0 )
	{
		LogMessage( inCategory, inLevel, inFile, inLine,
		            std::string_view( heapBuf.data(), static_cast<size_t>( written ) ) );
	}
}

void
Log::LogF( std::string_view inCategory, LogLevel inLevel, const char* inFile, int inLine, const char* inFormat, ... )
{
	if ( !IsEnabled( inCategory, inLevel ) )
	{
		return;
	}
	va_list args;
	va_start( args, inFormat );
	LogV( inCategory, inLevel, inFile, inLine, inFormat, args );
	va_end( args );
}

void
Log::LogHexDump( std::string_view inCategory, LogLevel inLevel, const char* inFile, int inLine,
                 std::string_view inLabel, const void* inData, size_t inSize )
{
	if ( !IsEnabled( inCategory, inLevel ) )
	{
		return;
	}
	LogMessage( inCategory, inLevel, inFile, inLine, FormatHexDump( inLabel, inData, inSize ) );
}

std::string
Log::FormatHexDump( std::string_view inLabel, const void* inData, size_t inSize )
{
	const auto* bytes = static_cast<const uint8_t*>( inData );

	std::string out;
	out.reserve( 48 + inLabel.size() + ( ( inSize + 15 ) / 16 ) * 80 );

	char line[128];
	if ( !inLabel.empty() )
	{
		out.push_back( '[' );
		out.append( inLabel );
		out.append( "] " );
	}
	std::snprintf( line, sizeof( line ), "%zu bytes", inSize );
	out += line;

	if ( bytes == nullptr || inSize == 0 )
	{
		return out;
	}

	for ( size_t offset = 0; offset < inSize; offset += 16 )
	{
		out.push_back( '\n' );
		int n = std::snprintf( line, sizeof( line ), "%08zx  ", offset );
		for ( size_t i = 0; i < 16; ++i )
		{
			if ( offset + i < inSize )
			{
				n += std::snprintf( line + n, sizeof( line ) - static_cast<size_t>( n ), "%02x ",
				                    static_cast<unsigned>( bytes[offset + i] ) );
			}
			else
			{
				n += std::snprintf( line + n, sizeof( line ) - static_cast<size_t>( n ), "   " );
			}
			if ( i == 7 )
			{
				line[n++] = ' ';
			}
		}
		line[n++] = ' ';
		line[n++] = '|';
		for ( size_t i = offset; i < inSize && i < offset + 16; ++i )
		{
			const uint8_t byte = bytes[i];
			line[n++] = ( byte >= 0x20 && byte < 0x7f ) ? static_cast<char>( byte ) : '.';
		}
		line[n++] = '|';
		line[n] = '\0';
		out += line;
	}

	return out;
}

std::string
Log::FormatRecord( const LogRecord& inRecord )
{
	char stackBuf[1024];
	std::string fallbackBuf;
	std::string_view formatted = FormatRecordToBuffer( inRecord, stackBuf, sizeof( stackBuf ), fallbackBuf );
	if ( !fallbackBuf.empty() )
	{
		return fallbackBuf;
	}
	return std::string( formatted );
}

} // namespace K
