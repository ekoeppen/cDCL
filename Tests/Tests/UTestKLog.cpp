// SPDX-License-Identifier: CC0-1.0

#include <doctest/doctest.h>

#include <K/Log/KLog.h>
#include <K/Log/KLogSinks.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

namespace
{

constexpr std::string_view kTestAlpha = "Test.Alpha";
constexpr std::string_view kTestBeta = "Test.Beta";

struct LogTestGuard
{
	LogTestGuard()
	{
		K::Log::Reset();
	}
	~LogTestGuard()
	{
		K::Log::Reset();
	}
};

struct TempFileGuard
{
	std::string path;

	explicit TempFileGuard( const std::string& inName )
	{
		std::error_code ec;
		std::filesystem::path tempDir = std::filesystem::temp_directory_path( ec );
		if ( ec )
		{
			path = inName;
		}
		else
		{
			path = ( tempDir / inName ).string();
		}
		std::filesystem::remove( path, ec );
	}

	~TempFileGuard()
	{
		std::error_code ec;
		std::filesystem::remove( path, ec );
	}
};

} // namespace

TEST_CASE( "K::Log level parsing and formatting" )
{
	CHECK( K::LogLevelToString( K::LogLevel::Off ) == "OFF" );
	CHECK( K::LogLevelToString( K::LogLevel::Fatal ) == "FATAL" );
	CHECK( K::LogLevelToString( K::LogLevel::Error ) == "ERROR" );
	CHECK( K::LogLevelToString( K::LogLevel::Warn ) == "WARN" );
	CHECK( K::LogLevelToString( K::LogLevel::Info ) == "INFO" );
	CHECK( K::LogLevelToString( K::LogLevel::Debug ) == "DEBUG" );
	CHECK( K::LogLevelToString( K::LogLevel::Trace ) == "TRACE" );

	CHECK( K::ParseLogLevel( "trace" ) == K::LogLevel::Trace );
	CHECK( K::ParseLogLevel( "TRACE" ) == K::LogLevel::Trace );
	CHECK( K::ParseLogLevel( "Warn" ) == K::LogLevel::Warn );
	CHECK( K::ParseLogLevel( "warning" ) == K::LogLevel::Warn );
	CHECK( K::ParseLogLevel( "err" ) == K::LogLevel::Error );
	CHECK( K::ParseLogLevel( "dbg" ) == K::LogLevel::Debug );
	CHECK( K::ParseLogLevel( "off" ) == K::LogLevel::Off );
	CHECK( K::ParseLogLevel( "none" ) == K::LogLevel::Off );
	CHECK_FALSE( K::ParseLogLevel( "bogus" ).has_value() );
}

TEST_CASE( "K::Log filtering, Configure, and MemorySink" )
{
	LogTestGuard guard;
	auto sink = std::make_shared<K::MemorySink>();
	K::Log::AddSink( sink );

	// Default level is Warn
	CHECK( K::Log::GetDefaultLevel() == K::LogLevel::Warn );
	CHECK( K::Log::IsEnabled( kTestAlpha, K::LogLevel::Warn ) );
	CHECK_FALSE( K::Log::IsEnabled( kTestAlpha, K::LogLevel::Info ) );

	K_LOG_INFO( kTestAlpha, "filtered out %d", 1 );
	K_LOG_WARN( kTestAlpha, "kept %d", 2 );
	REQUIRE( sink->Size() == 1 );
	CHECK( sink->Records()[0].category == "Test.Alpha" );
	CHECK( sink->Records()[0].level == K::LogLevel::Warn );
	CHECK( sink->Records()[0].message == "kept 2" );

	// Additive per-module override
	CHECK( K::Log::Configure( "Test.Alpha=Trace" ) );
	CHECK( K::Log::GetCategoryLevel( kTestAlpha ) == K::LogLevel::Trace );
	CHECK( K::Log::GetCategoryLevel( kTestBeta ) == K::LogLevel::Warn );

	K_LOG_TRACE( kTestAlpha, "alpha trace" );
	K_LOG_TRACE( kTestBeta, "beta trace filtered" );
	REQUIRE( sink->Size() == 2 );
	CHECK( sink->Records()[1].message == "alpha trace" );

	// Global reset + override in one spec
	CHECK( K::Log::Configure( "ERROR, Test.Beta=Debug" ) );
	CHECK( K::Log::GetCategoryLevel( kTestAlpha ) == K::LogLevel::Error );
	CHECK( K::Log::GetCategoryLevel( kTestBeta ) == K::LogLevel::Debug );

	// Invalid token returns false but valid tokens still apply
	CHECK_FALSE( K::Log::Configure( "Test.Alpha=Info,BadToken" ) );
	CHECK( K::Log::GetCategoryLevel( kTestAlpha ) == K::LogLevel::Info );
}

TEST_CASE( "K::Log override applies to arbitrary category strings" )
{
	LogTestGuard guard;
	CHECK( K::Log::Configure( "WARN,Test.Late=Trace" ) );

	constexpr std::string_view lateCat = "Test.Late";
	CHECK( K::Log::GetCategoryLevel( lateCat ) == K::LogLevel::Trace );
	CHECK( K::Log::GetCategoryLevel( "Test.Other" ) == K::LogLevel::Warn );
}

TEST_CASE( "K::Log ScopedLogLevel and lazy argument evaluation" )
{
	LogTestGuard guard;
	auto sink = std::make_shared<K::MemorySink>();
	K::Log::AddSink( sink );

	int evalCount = 0;
	auto compute = [&]()
	{
		++evalCount;
		return 42;
	};

	K_LOG_DEBUG( kTestAlpha, "val=%d", compute() );
	CHECK( evalCount == 0 );

	{
		K::ScopedLogLevel scoped( kTestAlpha, K::LogLevel::Debug );
		K_LOG_DEBUG( kTestAlpha, "val=%d", compute() );
		CHECK( evalCount == 1 );
	}

	CHECK( K::Log::GetCategoryLevel( kTestAlpha ) == K::LogLevel::Warn );
	K_LOG_DEBUG( kTestAlpha, "val=%d", compute() );
	CHECK( evalCount == 1 );
}

TEST_CASE( "K::Log long message dynamic overflow (>1024 bytes)" )
{
	LogTestGuard guard;
	auto sink = std::make_shared<K::MemorySink>();
	K::Log::AddSink( sink );
	K::Log::Configure( "Test.Alpha=Info" );

	std::string big( 2500, 'x' );
	K_LOG_INFO( kTestAlpha, "%s", big.c_str() );

	REQUIRE( sink->Size() == 1 );
	CHECK( sink->Records()[0].message == big );
}

TEST_CASE( "K::Log MemorySink capacity bound" )
{
	LogTestGuard guard;
	auto sink = std::make_shared<K::MemorySink>( 2 );
	K::Log::AddSink( sink );
	K::Log::Configure( "Test.Alpha=Info" );

	K_LOG_INFO( kTestAlpha, "one" );
	K_LOG_INFO( kTestAlpha, "two" );
	K_LOG_INFO( kTestAlpha, "three" );

	REQUIRE( sink->Size() == 2 );
	CHECK( sink->Records()[0].message == "two" );
	CHECK( sink->Records()[1].message == "three" );
}

TEST_CASE( "K::Log FileSink writes formatted records" )
{
	LogTestGuard guard;
	const std::string filename = "cdcl_klog_test_" +
	                               std::to_string( std::chrono::steady_clock::now().time_since_epoch().count() ) + ".log";
	TempFileGuard tempFile( filename );
	const std::string& path = tempFile.path;

	{
		auto fileSink = std::make_shared<K::FileSink>( path, false );
		REQUIRE( fileSink->IsOpen() );
		K::Log::AddSink( fileSink );
		K::Log::Configure( "Test.Alpha=Info" );
		K_LOG_INFO( kTestAlpha, "hello file %d", 7 );
		K::Log::FlushAll();
		K::Log::ClearSinks();
	}

	std::ifstream in( path );
	std::stringstream ss;
	ss << in.rdbuf();
	std::string content = ss.str();
	CHECK( content.find( " INFO  Test.Alpha hello file 7" ) != std::string::npos );
}

TEST_CASE( "K::Log LogHexDump formats hex and ASCII rows" )
{
	LogTestGuard guard;
	auto sink = std::make_shared<K::MemorySink>();
	K::Log::AddSink( sink );
	K::Log::Configure( "Test.Alpha=Trace" );

	const uint8_t payload[] = { 0x48, 0x65, 0x6c, 0x6c, 0x6f, 0x00, 0xff };
	K_LOG_HEXDUMP( kTestAlpha, Trace, "rx", payload, sizeof( payload ) );

	REQUIRE( sink->Size() == 1 );
	const std::string msg = sink->Records()[0].message;
	CHECK( msg.find( "[rx] 7 bytes" ) != std::string::npos );
	CHECK( msg.find( "00000000  48 65 6c 6c 6f 00 ff" ) != std::string::npos );
	CHECK( msg.find( "|Hello..|" ) != std::string::npos );

	K::LogRecord rec{ sink->Records()[0].timestamp, "Test.Alpha", K::LogLevel::Trace, __FILE__, __LINE__, msg };
	const std::string formatted = K::Log::FormatRecord( rec );
	size_t firstNl = formatted.find( '\n' );
	REQUIRE( firstNl != std::string::npos );
	CHECK( formatted.substr( firstNl + 1 ).find( " TRACE Test.Alpha 00000000" ) != std::string::npos );
}

TEST_CASE( "K::Log FormatRecord floors pre-epoch timestamps" )
{
	const auto preEpoch = std::chrono::system_clock::time_point{} - std::chrono::milliseconds( 250 );
	const K::LogRecord rec{ preEpoch, "Test.Alpha", K::LogLevel::Info, __FILE__, __LINE__, "pre" };
	const std::string formatted = K::Log::FormatRecord( rec );
	REQUIRE( formatted.size() >= 12 );
	CHECK( formatted[2] == ':' );
	CHECK( formatted[5] == ':' );
	CHECK( formatted.substr( 8, 4 ) == ".750" );
}
