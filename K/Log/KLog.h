// SPDX-License-Identifier: CC0-1.0

#ifndef _KLOG_H
#define _KLOG_H

#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace K
{

enum class LogLevel : uint8_t
{
	Off = 0,
	Fatal = 1,
	Error = 2,
	Warn = 3,
	Info = 4,
	Debug = 5,
	Trace = 6
};

constexpr std::string_view
LogLevelToString( LogLevel inLevel ) noexcept
{
	switch ( inLevel )
	{
	case LogLevel::Off:
		return "OFF";
	case LogLevel::Fatal:
		return "FATAL";
	case LogLevel::Error:
		return "ERROR";
	case LogLevel::Warn:
		return "WARN";
	case LogLevel::Info:
		return "INFO";
	case LogLevel::Debug:
		return "DEBUG";
	case LogLevel::Trace:
		return "TRACE";
	}
	return "UNKNOWN";
}

constexpr std::optional<LogLevel>
ParseLogLevel( std::string_view inStr ) noexcept
{
	auto eqIgnoreCase = []( std::string_view a, std::string_view b ) constexpr -> bool
	{
		if ( a.size() != b.size() )
		{
			return false;
		}
		for ( size_t i = 0; i < a.size(); ++i )
		{
			char ca = a[i];
			char cb = b[i];
			if ( ca >= 'A' && ca <= 'Z' )
				ca = static_cast<char>( ca - 'A' + 'a' );
			if ( cb >= 'A' && cb <= 'Z' )
				cb = static_cast<char>( cb - 'A' + 'a' );
			if ( ca != cb )
				return false;
		}
		return true;
	};

	if ( eqIgnoreCase( inStr, "off" ) || eqIgnoreCase( inStr, "none" ) )
		return LogLevel::Off;
	if ( eqIgnoreCase( inStr, "fatal" ) )
		return LogLevel::Fatal;
	if ( eqIgnoreCase( inStr, "error" ) || eqIgnoreCase( inStr, "err" ) )
		return LogLevel::Error;
	if ( eqIgnoreCase( inStr, "warn" ) || eqIgnoreCase( inStr, "warning" ) )
		return LogLevel::Warn;
	if ( eqIgnoreCase( inStr, "info" ) )
		return LogLevel::Info;
	if ( eqIgnoreCase( inStr, "debug" ) || eqIgnoreCase( inStr, "dbg" ) )
		return LogLevel::Debug;
	if ( eqIgnoreCase( inStr, "trace" ) )
		return LogLevel::Trace;
	return std::nullopt;
}

struct LogRecord
{
	std::chrono::system_clock::time_point timestamp;
	std::string_view category;
	LogLevel level;
	const char* file;
	int line;
	std::string_view message;
};

class ILogSink
{
public:
	virtual ~ILogSink() = default;
	virtual bool NeedsFormattedText() const { return true; }
	virtual void Write( const LogRecord& inRecord, std::string_view inFormatted ) = 0;
	virtual void
	Flush()
	{
	}
};

class ScopedLogLevel
{
public:
	ScopedLogLevel( std::string_view inCategory, LogLevel inLevel );
	~ScopedLogLevel();

	ScopedLogLevel( const ScopedLogLevel& ) = delete;
	ScopedLogLevel& operator=( const ScopedLogLevel& ) = delete;

private:
	std::string mCategory;
	LogLevel mPreviousLevel;
	bool mHadOverride;
};

class Log
{
public:
	static void SetDefaultLevel( LogLevel inLevel );
	static LogLevel GetDefaultLevel() noexcept;

	static void SetCategoryLevel( std::string_view inCategory, LogLevel inLevel );
	static void ClearCategoryLevel( std::string_view inCategory );
	static LogLevel GetCategoryLevel( std::string_view inCategory );
	static bool IsEnabled( std::string_view inCategory, LogLevel inLevel ) noexcept;

	/// Parse a comma-separated log spec such as "WARN,DCL.MNP=Trace,Network=Debug".
	/// A bare level token sets the default level and clears category overrides.
	/// A "name=level" token sets an explicit override for that category.
	/// Returns false if any token is invalid.
	static bool Configure( std::string_view inSpec );

	/// Configure from an environment variable if set and non-empty.
	/// Returns true if the variable was set and parsed without errors.
	static bool ConfigureFromEnv( const char* inEnvVarName );

	static void AddSink( std::shared_ptr<ILogSink> inSink );
	static void RemoveSink( const std::shared_ptr<ILogSink>& inSink );
	static void ClearSinks();
	static void FlushAll();

	/// Reset default level to Warn, clear category overrides, and clear sinks.
	static void Reset();

	static void LogMessage( std::string_view inCategory, LogLevel inLevel, const char* inFile, int inLine,
	                        std::string_view inMessage );

	static void LogV( std::string_view inCategory, LogLevel inLevel, const char* inFile, int inLine,
	                  const char* inFormat, va_list inArgs );

#if defined( __GNUC__ ) || defined( __clang__ )
	__attribute__( ( format( printf, 5, 6 ) ) )
#endif
	static void
	LogF( std::string_view inCategory, LogLevel inLevel, const char* inFile, int inLine, const char* inFormat, ... );

	/// Emit a hex+ASCII dump of a buffer under the given label.
	static void LogHexDump( std::string_view inCategory, LogLevel inLevel, const char* inFile, int inLine,
	                        std::string_view inLabel, const void* inData, size_t inSize );

	/// Format a hex+ASCII dump of a buffer (16 bytes per row).
	static std::string FormatHexDump( std::string_view inLabel, const void* inData, size_t inSize );

	/// Format a record as "HH:MM:SS.mmm LEVEL Category message" (repeating the prefix on each line).
	static std::string FormatRecord( const LogRecord& inRecord );
};

} // namespace K

#define K_LOG( category, level, fmt, ... )                                                                             \
	do                                                                                                                 \
	{                                                                                                                  \
		if ( ::K::Log::IsEnabled( ( category ), ::K::LogLevel::level ) )                                               \
		{                                                                                                              \
			::K::Log::LogF( ( category ), ::K::LogLevel::level, __FILE__, __LINE__, (fmt)__VA_OPT__(, ) __VA_ARGS__ ); \
		}                                                                                                              \
	} while ( 0 )

#define K_LOG_FATAL( category, fmt, ... ) K_LOG( category, Fatal, fmt __VA_OPT__(, ) __VA_ARGS__ )
#define K_LOG_ERROR( category, fmt, ... ) K_LOG( category, Error, fmt __VA_OPT__(, ) __VA_ARGS__ )
#define K_LOG_WARN( category, fmt, ... ) K_LOG( category, Warn, fmt __VA_OPT__(, ) __VA_ARGS__ )
#define K_LOG_INFO( category, fmt, ... ) K_LOG( category, Info, fmt __VA_OPT__(, ) __VA_ARGS__ )
#define K_LOG_DEBUG( category, fmt, ... ) K_LOG( category, Debug, fmt __VA_OPT__(, ) __VA_ARGS__ )
#define K_LOG_TRACE( category, fmt, ... ) K_LOG( category, Trace, fmt __VA_OPT__(, ) __VA_ARGS__ )

#define K_LOG_HEXDUMP( category, level, label, data, size )                                                    \
	do                                                                                                         \
	{                                                                                                          \
		if ( ::K::Log::IsEnabled( ( category ), ::K::LogLevel::level ) )                                       \
		{                                                                                                      \
			::K::Log::LogHexDump( ( category ), ::K::LogLevel::level, __FILE__, __LINE__, ( label ), ( data ), \
			                      ( size ) );                                                                  \
		}                                                                                                      \
	} while ( 0 )

#endif // _KLOG_H
