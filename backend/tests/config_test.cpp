#include "config.h"

#include <gtest/gtest.h>

#include <cstdlib>
#include <string>
#include <vector>

namespace {

// parse_config() takes argv as char**, so the strings have to outlive
// the pointers handed to it.
class Argv
{
public:
    explicit Argv(std::vector<std::string> args)
        : storage_(std::move(args))
    {
        pointers_.reserve(storage_.size());
        for (auto& arg : storage_) {
            pointers_.push_back(arg.data());
        }
    }

    int argc() const { return static_cast<int>(pointers_.size()); }
    char** argv() { return pointers_.data(); }

private:
    std::vector<std::string> storage_;
    std::vector<char*> pointers_;
};

fam::ConfigResult parse(std::vector<std::string> args)
{
    args.insert(args.begin(), "familiar-telemetry");
    Argv argv(std::move(args));
    return fam::parse_config(argv.argc(), argv.argv());
}

constexpr char kTokenEnv[] = "FAMILIAR_TELEMETRY_STATS_TOKEN";

class ConfigTest : public ::testing::Test
{
protected:
    void SetUp() override { ::unsetenv(kTokenEnv); }
    void TearDown() override { ::unsetenv(kTokenEnv); }
};

} // namespace

// Loopback and no stats token: the defaults a bare run has to land on,
// because "binds every interface" and "stats endpoint open" are both
// states nobody should reach by forgetting a flag.
TEST_F(ConfigTest, DefaultsAreTheSafeOnes)
{
    const auto result = parse({});
    ASSERT_TRUE(result.config.has_value()) << result.message;
    EXPECT_EQ(result.config->address, "127.0.0.1");
    EXPECT_EQ(result.config->port, 8099);
    EXPECT_FALSE(result.config->trustProxy);
    EXPECT_TRUE(result.config->statsToken.empty());
    EXPECT_FALSE(result.helpRequested);
}

TEST_F(ConfigTest, FlagsAreApplied)
{
    const auto result = parse({"--addr",
                               "0.0.0.0",
                               "--port",
                               "9000",
                               "--db",
                               "/tmp/x.db",
                               "--threads",
                               "8",
                               "--rate-limit",
                               "0",
                               "--trust-proxy"});
    ASSERT_TRUE(result.config.has_value()) << result.message;
    EXPECT_EQ(result.config->address, "0.0.0.0");
    EXPECT_EQ(result.config->port, 9000);
    EXPECT_EQ(result.config->dbPath, "/tmp/x.db");
    EXPECT_EQ(result.config->threads, 8U);
    EXPECT_EQ(result.config->rateLimitPerMinute, 0U);
    EXPECT_TRUE(result.config->trustProxy);
}

TEST_F(ConfigTest, HelpIsNotAnError)
{
    for (const char* flag : {"-h", "--help"}) {
        const auto result = parse({flag});
        EXPECT_FALSE(result.config.has_value());
        EXPECT_TRUE(result.helpRequested);
        EXPECT_NE(result.message.find("Usage:"), std::string::npos);
    }
}

TEST_F(ConfigTest, RejectsBadValuesWithAMessage)
{
    for (const auto& args : std::vector<std::vector<std::string>>{
             {"--port", "0"},
             {"--port", "65536"},
             {"--port", "80x"},
             {"--port", ""},
             {"--threads", "0"},
             {"--threads", "257"},
             {"--rate-limit", "1000001"},
             {"--what"},
         }) {
        const auto result = parse(args);
        EXPECT_FALSE(result.config.has_value()) << args.front();
        EXPECT_FALSE(result.helpRequested) << args.front();
        EXPECT_FALSE(result.message.empty()) << args.front();
    }
}

// Reading one past the end of argv is the easy mistake here, so the
// "flag needs a value" path gets its own assertion.
TEST_F(ConfigTest, RejectsAFlagWithItsValueMissing)
{
    for (const char* flag :
         {"--addr", "--port", "--db", "--threads", "--rate-limit"}) {
        const auto result = parse({flag});
        EXPECT_FALSE(result.config.has_value()) << flag;
        EXPECT_NE(result.message.find("needs a value"), std::string::npos)
            << flag;
    }
}

// From the environment rather than argv, so the token does not sit in
// `ps` output for every user on the box.
TEST_F(ConfigTest, StatsTokenComesFromTheEnvironment)
{
    ::setenv(kTokenEnv, "s3cret", 1);
    const auto result = parse({});
    ASSERT_TRUE(result.config.has_value()) << result.message;
    EXPECT_EQ(result.config->statsToken, "s3cret");
}
