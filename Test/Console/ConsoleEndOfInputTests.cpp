#include <gtest/gtest.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <future>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

#include "KAI/Core/Console.h"
#include "TestLangCommon.h"

using namespace kai;

// Console::Run() must return when its input ends, as if `exit` was typed.
// It used to ignore end of input on Windows and macOS and prompt forever, so
// `Console script.rho` with nothing on stdin never exited.
//
// These tests feed Run() through std::cin. On Linux the REPL reads the
// terminal directly (file descriptor 0), not std::cin, so they are skipped
// there.

namespace {

// Points HOME at a scratch directory while a Console exists, so its history
// is read from and saved there rather than to the real ~/.kai_history.
class ScratchHome {
   public:
    ScratchHome() {
        dir_ = std::filesystem::temp_directory_path() / "kai_console_eof_test";
        std::filesystem::create_directories(dir_);
        if (const char *home = std::getenv("HOME")) old_ = home;
        Set(dir_.string().c_str());
    }
    ~ScratchHome() { Set(old_ ? old_->c_str() : nullptr); }

   private:
    static void Set(const char *value) {
#ifdef _WIN32
        _putenv_s("HOME", value ? value : "");
#else
        if (value) setenv("HOME", value, 1);
        else unsetenv("HOME");
#endif
    }

    std::filesystem::path dir_;
    std::optional<std::string> old_;
};

struct RunResult {
    bool returned = false;
    int code = -1;
    std::string out;
};

class ConsoleEndOfInputTests : public ::testing::Test {
   protected:
    void SetUp() override {
#ifdef __linux__
        GTEST_SKIP() << "the Linux REPL reads file descriptor 0, not std::cin";
#endif
        console_ = std::make_unique<Console>();
        TestLangCommon::SetupTranslatorsForConsole(*console_);
    }

    // Runs the REPL on `input` and waits for it to return.
    RunResult Run(const std::string &input) {
        std::istringstream in(input);
        std::ostringstream out;
        std::streambuf *oldIn = std::cin.rdbuf(in.rdbuf());
        std::streambuf *oldOut = std::cout.rdbuf(out.rdbuf());
        std::cin.clear();

        auto pending = std::async(std::launch::async, [this] { return console_->Run(); });
        RunResult result;
        if (pending.wait_for(std::chrono::seconds(10)) == std::future_status::ready) {
            result.returned = true;
            result.code = pending.get();
        }

        std::cout.rdbuf(oldOut);
        std::cin.rdbuf(oldIn);
        std::cin.clear();
        result.out = out.str();

        if (!result.returned) {
            // Run() never returns, so neither would this test: its thread
            // still reads the stream above. Report and leave.
            std::cerr << "FAILED: Console::Run() did not return at end of input\n"
                      << result.out << std::endl;
            std::_Exit(1);
        }
        return result;
    }

    auto Data() const { return console_->GetExecutor()->GetDataStack(); }

    ScratchHome home_;
    std::unique_ptr<Console> console_;
};

}  // namespace

TEST_F(ConsoleEndOfInputTests, EmptyInputReturns) {
    const auto result = Run("");
    EXPECT_EQ(result.code, 0);
}

TEST_F(ConsoleEndOfInputTests, RunsEveryLineThenReturns) {
    const auto result = Run("1 2 +\n");
    EXPECT_EQ(result.code, 0);
    ASSERT_EQ(Data()->Size(), 1);
    EXPECT_EQ(ConstDeref<int>(Data()->Top()), 3);
}

TEST_F(ConsoleEndOfInputTests, RunsLastLineWithoutNewline) {
    const auto result = Run("1 2 +\n3 *");
    EXPECT_EQ(result.code, 0);
    ASSERT_EQ(Data()->Size(), 1);
    EXPECT_EQ(ConstDeref<int>(Data()->Top()), 9);
}

TEST_F(ConsoleEndOfInputTests, ReturnsInsideUnclosedBrace) {
    // An open `{` asks for more lines; at end of input there are none.
    const auto result = Run("rho\nx = {\n");
    EXPECT_EQ(result.code, 0);
}

TEST_F(ConsoleEndOfInputTests, ExitStopsBeforeLaterLines) {
    const auto result = Run("exit\n1 2 +\n");
    EXPECT_EQ(result.code, 0);
    EXPECT_EQ(Data()->Size(), 0) << "a line after exit ran";
}
