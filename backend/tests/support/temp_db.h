#pragma once

#include "db.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>

// A database per test, in the system temp directory, removed afterwards
// along with the two files SQLite creates beside it in WAL mode. Tests
// share a process, and Db keeps per-deployment state (the salt) in the
// file itself, so a shared database would let one test's rows change
// another's counts.
class TempDbTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        const auto unique
            = ::testing::UnitTest::GetInstance()->current_test_info()->name();
        dir_ = std::filesystem::temp_directory_path()
               / ("familiar-telemetry-test-" + std::string(unique));
        std::filesystem::remove_all(dir_);
        std::filesystem::create_directories(dir_);
        path_ = (dir_ / "test.db").string();

        std::string error;
        db_ = fam::Db::open(path_, error);
        ASSERT_NE(db_, nullptr) << error;
    }

    void TearDown() override
    {
        db_.reset();
        std::filesystem::remove_all(dir_);
    }

    std::filesystem::path dir_;
    std::string path_;
    std::unique_ptr<fam::Db> db_;
};
