#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "KAI/Core/Console.h"
#include "TestLangCommon.h"

using namespace kai;

// A runtime error is reported at the line and column of the instruction that
// threw, with the source line and a caret, as lexer and parser errors are:
//
//   Error: 1:7: CannotResolve: label=undefinedvar
//
//   print(undefinedvar)
//         ^
//
// Sigma runs as generated Rho, so its positions are mapped back to the Sigma
// source.

namespace {

struct ConsoleRuntimeErrorTests : TestLangCommon {
    // What Console::Process reports for `code` in `lang`.
    std::string Report(Language lang, const std::string &code) {
        console_.SetLanguage(lang);
        return console_.Process(String(code)).StdString();
    }

    // The first line of that report.
    std::string FirstLine(Language lang, const std::string &code) {
        const std::string report = Report(lang, code);
        return report.substr(0, report.find('\n'));
    }
};

}  // namespace

TEST_F(ConsoleRuntimeErrorTests, UndefinedNameInRho) {
    EXPECT_EQ(Report(Language::Rho, "print(undefinedvar)"),
              "Error: 1:7: CannotResolve: label=undefinedvar\n"
              "\n"
              "print(undefinedvar)\n"
              "      ^\n");
}

TEST_F(ConsoleRuntimeErrorTests, UndefinedNameOnALaterLine) {
    EXPECT_EQ(FirstLine(Language::Rho, "x = 1\ny = x + nope\nprint(y)"),
              "Error: 2:9: CannotResolve: label=nope");
}

TEST_F(ConsoleRuntimeErrorTests, DivisionByZeroAtTheOperator) {
    EXPECT_EQ(FirstLine(Language::Rho, "print(1/0)"), "Error: 1:8: Division by zero");
}

TEST_F(ConsoleRuntimeErrorTests, ErrorInsideAFunctionBody) {
    EXPECT_EQ(Report(Language::Rho, "fun f(n)\n    return n / 0\nprint(f(3))"),
              "Error: 2:14: Division by zero\n"
              "\n"
              "    return n / 0\n"
              "             ^\n");
}

TEST_F(ConsoleRuntimeErrorTests, ErrorInsideAnIfBlock) {
    EXPECT_EQ(FirstLine(Language::Rho, "x = 3\nif x > 1\n    print(missing)"),
              "Error: 3:11: CannotResolve: label=missing");
}

TEST_F(ConsoleRuntimeErrorTests, FunctionFromAnEarlierInputPointsAtItsDefinition) {
    ASSERT_EQ(Report(Language::Rho, "fun g(n)\n    return n / 0"), "");
    EXPECT_EQ(Report(Language::Rho, "print(g(1))"),
              "Error: 2:14: Division by zero\n"
              "\n"
              "    return n / 0\n"
              "             ^\n");
}

// A run that throws used to leave the Executor stopped (break_ set, its
// frames on the context stack), so every later input did nothing and no
// later error was reported: the REPL went quiet after its first error.
TEST_F(ConsoleRuntimeErrorTests, AfterARuntimeErrorTheNextInputRuns) {
    ASSERT_EQ(FirstLine(Language::Rho, "print(nope)"), "Error: 1:7: CannotResolve: label=nope");
    EXPECT_EQ(Report(Language::Rho, "y = 1 + 1"), "");
    console_.Process(String("y"));
    ASSERT_FALSE(data_->Empty());
    EXPECT_EQ(ConstDeref<int>(data_->Top()), 2);
}

TEST_F(ConsoleRuntimeErrorTests, EveryRuntimeErrorIsReported) {
    EXPECT_EQ(FirstLine(Language::Rho, "print(1/0)"), "Error: 1:8: Division by zero");
    EXPECT_EQ(FirstLine(Language::Rho, "print(nope)"), "Error: 1:7: CannotResolve: label=nope");
    EXPECT_EQ(FirstLine(Language::Pi, "1 0 /"), "Error: 1:5: Division by zero");
}

TEST_F(ConsoleRuntimeErrorTests, UndefinedNameInPi) {
    EXPECT_EQ(FirstLine(Language::Pi, "1 2 + nope"), "Error: 1:7: CannotResolve: path=nope");
}

TEST_F(ConsoleRuntimeErrorTests, LiteralDivisionByZeroInPiIsNotFoldedAway) {
    // Constant folding used to turn `1 0 /` into 0 at translation time.
    EXPECT_EQ(FirstLine(Language::Pi, "1 0 /"), "Error: 1:5: Division by zero");
}

TEST_F(ConsoleRuntimeErrorTests, SigmaErrorAtTheSigmaSource) {
    EXPECT_EQ(Report(Language::Sigma, "x: int = 0\ny: int = 10 / x"),
              "Error: 2:13: Division by zero\n"
              "\n"
              "y: int = 10 / x\n"
              "            ^\n");
}

TEST_F(ConsoleRuntimeErrorTests, SigmaErrorInAHoistedFunction) {
    // The function is written ahead of the call in the generated Rho.
    EXPECT_EQ(FirstLine(Language::Sigma,
                        "r: int = half(7)\n"
                        "fun half(n: int) -> int\n"
                        "    d: int = 0\n"
                        "    return n / d"),
              "Error: 4:14: Division by zero");
}

TEST_F(ConsoleRuntimeErrorTests, SigmaErrorInsideAnIfBlock) {
    EXPECT_EQ(FirstLine(Language::Sigma, "a: int = 1\nif a > 0\n    b: int = a / (a - 1)"),
              "Error: 3:16: Division by zero");
}

// An index past either end is an error at its '[', not an empty value the
// program runs on with (reads) or a write that is dropped.
TEST_F(ConsoleRuntimeErrorTests, ListIndexPastTheEnd) {
    EXPECT_EQ(Report(Language::Rho, "xs = [1, 2]\nprint(xs[5])"),
              "Error: 2:9: Index out of range: index=5, size=2\n"
              "\n"
              "print(xs[5])\n"
              "        ^\n");
}

TEST_F(ConsoleRuntimeErrorTests, NegativeListIndex) {
    EXPECT_EQ(FirstLine(Language::Rho, "xs = [1, 2]\ny = xs[-1]"),
              "Error: 2:7: Index out of range: index=-1, size=2");
}

TEST_F(ConsoleRuntimeErrorTests, WritePastTheEndOfAList) {
    EXPECT_EQ(FirstLine(Language::Rho, "xs = [1, 2]\nxs[5] = 3"),
              "Error: 2:3: Index out of range: index=5, size=2");
}

TEST_F(ConsoleRuntimeErrorTests, StringIndexPastTheEnd) {
    EXPECT_EQ(FirstLine(Language::Rho, "s = \"ab\"\ny = s[5]"),
              "Error: 2:6: Index out of range: index=5, size=2");
}

TEST_F(ConsoleRuntimeErrorTests, ListIndexThatIsNotAnInt) {
    EXPECT_EQ(FirstLine(Language::Rho, "xs = [1, 2]\ny = xs[\"a\"]"),
              "Error: 2:7: Type Mismatch: expected=Signed32, got=String");
}

TEST_F(ConsoleRuntimeErrorTests, IndexingAValueThatIsNotAList) {
    EXPECT_EQ(FirstLine(Language::Rho, "x = 3\ny = x[0]"),
              "Error: 2:6: Type Mismatch: expected=Array, got=Signed32");
}

// Loops rethrow what their body throws; the details must survive that.
TEST_F(ConsoleRuntimeErrorTests, IndexErrorInsideAWhileLoopKeepsItsDetails) {
    EXPECT_EQ(FirstLine(Language::Rho, "xs = [1]\ni = 0\nwhile i <= 1\n    y = xs[i]\n    i = i + 1"),
              "Error: 4:11: Index out of range: index=1, size=1");
}

TEST_F(ConsoleRuntimeErrorTests, UndefinedNameInsideAForLoopKeepsItsDetails) {
    EXPECT_EQ(FirstLine(Language::Rho, "for i = 0; i < 2; i = i + 1\n    y = nope"),
              "Error: 2:9: CannotResolve: label=nope");
}

// Pi's `at` checks as [ ] does: it used to give nothing past the end of a
// string and std::vector's own message past the end of a list.
TEST_F(ConsoleRuntimeErrorTests, PiAtPastTheEndOfAString) {
    EXPECT_EQ(FirstLine(Language::Pi, "\"hello\" 9 at"), "Error: 1:11: Index out of range: index=9, size=5");
}

TEST_F(ConsoleRuntimeErrorTests, PiAtPastTheEndOfAList) {
    EXPECT_EQ(FirstLine(Language::Pi, "[10 20 30] 9 at"), "Error: 1:14: Index out of range: index=9, size=3");
}

TEST_F(ConsoleRuntimeErrorTests, PiAtWithANonIntIndex) {
    EXPECT_EQ(FirstLine(Language::Pi, "\"hello\" \"x\" at"), "Error: 1:13: Type Mismatch: expected=Signed32, got=String");
}

TEST_F(ConsoleRuntimeErrorTests, PiAtInRange) {
    EXPECT_EQ(Report(Language::Pi, "\"hello\" 1 at"), "");
    ASSERT_FALSE(data_->Empty());
    EXPECT_EQ(ConstDeref<String>(data_->Top()), String("e"));
}

TEST_F(ConsoleRuntimeErrorTests, IndexesInRangeStillWork) {
    EXPECT_EQ(Report(Language::Rho, "xs = [1, 2]\nxs[1] = 7\ny = xs[0] + xs[1]"), "");
    console_.Process(String("y"));
    ASSERT_FALSE(data_->Empty());
    EXPECT_EQ(ConstDeref<int>(data_->Top()), 8);
}

TEST_F(ConsoleRuntimeErrorTests, SigmaListIndexPastTheEnd) {
    EXPECT_EQ(Report(Language::Sigma, "xs: List[int] = [1, 2]\ny: int = xs[5]"),
              "Error: 2:12: Index out of range: index=5, size=2\n"
              "\n"
              "y: int = xs[5]\n"
              "           ^\n");
}

TEST_F(ConsoleRuntimeErrorTests, ErrorInsideAPiBlockInRho) {
    // The Pi tokens come from the Rho lexer, so they point into the Rho line.
    EXPECT_EQ(Report(Language::Rho, "x = 1\ny = pi { 1 1 + 3 == assert }"),
              "Error: 2:21: Assertion failed\n"
              "\n"
              "y = pi { 1 1 + 3 == assert }\n"
              "                    ^\n");
}

// Sigma columns come from the generated Rho's own tokens, so they are exact
// where Rho rewrites the statement: repeated operators, x op= e, widening.
TEST_F(ConsoleRuntimeErrorTests, SigmaColumnOfTheSecondOfTwoOperators) {
    EXPECT_EQ(FirstLine(Language::Sigma, "a: int = 1\nb: int = 4 / a / (a - 1)"), "Error: 2:16: Division by zero");
}

TEST_F(ConsoleRuntimeErrorTests, SigmaColumnInACompoundAssignment) {
    EXPECT_EQ(FirstLine(Language::Sigma, "xs: List[int] = [1, 2]\nx: int = 0\nx += xs[7]"),
              "Error: 3:8: Index out of range: index=7, size=2");
}

TEST_F(ConsoleRuntimeErrorTests, SigmaColumnInAWidenedExpression) {
    EXPECT_EQ(FirstLine(Language::Sigma, "n: int = 0\nf: float = 1.5 + 6 / n"), "Error: 2:20: Division by zero");
}

TEST_F(ConsoleRuntimeErrorTests, SigmaColumnOfTheThirdOfThreeIndexes) {
    EXPECT_EQ(FirstLine(Language::Sigma, "s: str = \"ab\"\nt: str = s[0] + s[0] + s[2]"),
              "Error: 2:25: Index out of range: index=2, size=2");
}

// The Console registers Map itself. The fixture above adds it to its own
// registry too, so this uses a Console of its own.
TEST(ConsoleMapTests, AMapWorksInAConsoleOfItsOwn) {
    Console console;
    TestLangCommon::SetupTranslatorsForConsole(console);
    console.SetLanguage(Language::Rho);
    EXPECT_EQ(console.Process(String("m = {\"a\": 1, \"b\": 2}\ny = m[\"b\"] + m.at(\"a\")")).StdString(), "");
    console.Process(String("y"));
    auto data = console.GetExecutor()->GetDataStack();
    ASSERT_FALSE(data->Empty());
    EXPECT_EQ(ConstDeref<int>(data->Top()), 3);
}

TEST_F(ConsoleRuntimeErrorTests, FileLineNumbersCountCommentsAndBlankLines) {
    const auto path = std::filesystem::temp_directory_path() / "kai_runtime_error_lines.rho";
    {
        std::ofstream file(path);
        file << "# a comment\n\nx = 1\nprint(x + nope)\n";
    }

    console_.SetLanguage(Language::Rho);
    std::ostringstream err;
    std::streambuf *old = std::cerr.rdbuf(err.rdbuf());
    const bool ok = console_.ExecuteFile(path.string().c_str());
    std::cerr.rdbuf(old);
    std::filesystem::remove(path);

    EXPECT_FALSE(ok);
    const std::string report = err.str();
    EXPECT_EQ(report.substr(0, report.find('\n')), "Error: 4:11: CannotResolve: label=nope");
}
