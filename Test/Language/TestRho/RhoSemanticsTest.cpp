#include <gtest/gtest.h>

#include <KAI/Language/Rho/RhoTranslator.h>

#include "TestLangCommon.h"

using namespace kai;

// Rho semantics that Sigma used to work around when it wrote Rho:
// compound assignment, short-circuit && and ||, escapes in strings, and a
// leading sign applying to its term only.

namespace {

struct RhoSemanticsTest : TestLangCommon {
    void SetUp() override {
        TestLangCommon::SetUp();
        console_.SetLanguage(Language::Rho);
    }

    template <class T>
    T Value(const std::string &code) {
        data_->Clear();
        console_.Execute(code.c_str(), Structure::Program);
        EXPECT_FALSE(data_->Empty()) << code;
        if (data_->Empty()) return T();
        EXPECT_TRUE(data_->Top().IsType<T>()) << code;
        return data_->Top().IsType<T>() ? ConstDeref<T>(data_->Top()) : T();
    }

    std::string FirstLineOfReport(const std::string &code) {
        const std::string report = console_.Process(String(code)).StdString();
        return report.substr(0, report.find('\n'));
    }

    std::string TranslateError(const std::string &code) {
        RhoTranslator rho(console_.GetRegistry());
        rho.Translate(code.c_str(), Structure::Program);
        return rho.failed ? rho.error.substr(0, rho.error.find('\n')) : "";
    }
};

}  // namespace

// --- a leading sign

TEST_F(RhoSemanticsTest, LeadingMinusAppliesToItsTermOnly) {
    EXPECT_EQ(Value<int>("-1 + 5"), 4);
    EXPECT_EQ(Value<int>("3 + -1"), 2);
    EXPECT_EQ(Value<int>("x = 2\n-x * 3"), -6);
}

// --- compound assignment: target op= value is target = target op value

TEST_F(RhoSemanticsTest, PlusAssign) { EXPECT_EQ(Value<int>("x = 1\nx += 2\nx"), 3); }
TEST_F(RhoSemanticsTest, MinusAssign) { EXPECT_EQ(Value<int>("x = 10\nx -= 3\nx"), 7); }
TEST_F(RhoSemanticsTest, MulAssign) { EXPECT_EQ(Value<int>("x = 4\nx *= 3\nx"), 12); }
TEST_F(RhoSemanticsTest, DivAssign) { EXPECT_EQ(Value<int>("x = 14\nx /= 4\nx"), 3); }
TEST_F(RhoSemanticsTest, ModAssign) { EXPECT_EQ(Value<int>("x = 7\nx %= 4\nx"), 3); }

TEST_F(RhoSemanticsTest, PlusAssignConcatenatesStrings) {
    EXPECT_EQ(Value<String>("s = \"ab\"\ns += \"cd\"\ns"), String("abcd"));
}

TEST_F(RhoSemanticsTest, CompoundAssignToAListElement) {
    // This used to store the right side alone: xs[0] became 5.
    EXPECT_EQ(Value<int>("xs = [1, 2]\nxs[0] += 5\nxs[0]"), 6);
}

TEST_F(RhoSemanticsTest, CompoundAssignInALoop) {
    EXPECT_EQ(Value<int>("i = 0\ntotal = 0\nwhile i < 5\n    total += i\n    i += 1\ntotal"), 10);
}

TEST_F(RhoSemanticsTest, CompoundAssignToAParameter) {
    EXPECT_EQ(Value<int>("fun f(n)\n    n *= 3\n    return n\nf(4)"), 12);
}

TEST_F(RhoSemanticsTest, CompoundAssignErrorsArePositioned) {
    EXPECT_EQ(FirstLineOfReport("x = 1\nx += nope"), "Error: 2:6: CannotResolve: label=nope");
    EXPECT_EQ(FirstLineOfReport("xs = [1]\nxs[3] += 1"), "Error: 2:3: Index out of range: index=3, size=1");
}

// --- && and || evaluate their right side only when it decides the result

TEST_F(RhoSemanticsTest, AndSkipsTheRightSideWhenTheLeftIsFalse) {
    const char *code =
        "calls = []\n"
        "fun f()\n"
        "    calls.push(1)\n"
        "    return true\n"
        "r = false && f()\n";
    EXPECT_FALSE(Value<bool>(std::string(code) + "r"));
    EXPECT_EQ(Value<int>(std::string(code) + "calls.size()"), 0);
}

TEST_F(RhoSemanticsTest, OrSkipsTheRightSideWhenTheLeftIsTrue) {
    const char *code =
        "calls = []\n"
        "fun f()\n"
        "    calls.push(1)\n"
        "    return false\n"
        "r = true || f()\n";
    EXPECT_TRUE(Value<bool>(std::string(code) + "r"));
    EXPECT_EQ(Value<int>(std::string(code) + "calls.size()"), 0);
}

TEST_F(RhoSemanticsTest, TheRightSideRunsWhenItDecides) {
    EXPECT_TRUE(Value<bool>("fun t()\n    return true\ntrue && t()"));
    EXPECT_TRUE(Value<bool>("fun t()\n    return true\nfalse || t()"));
    EXPECT_FALSE(Value<bool>("true && false"));
    EXPECT_TRUE(Value<bool>("1 < 2 && 2 < 3 || false"));
}

TEST_F(RhoSemanticsTest, ShortCircuitGuardsAnIndex) {
    // The classic use: the right side would fail if it ran.
    EXPECT_FALSE(Value<bool>("xs = []\nxs.size() > 0 && xs[0] == 1"));
}

// --- escapes in string literals

TEST_F(RhoSemanticsTest, NewlineEscape) {
    EXPECT_EQ(Value<int>("\"a\\nb\".size()"), 3);
    EXPECT_EQ(Value<String>("\"a\\nb\""), String("a\nb"));
}

TEST_F(RhoSemanticsTest, OtherEscapes) {
    EXPECT_EQ(Value<String>("\"a\\tb\""), String("a\tb"));
    EXPECT_EQ(Value<String>("\"say \\\"hi\\\"\""), String("say \"hi\""));
    EXPECT_EQ(Value<String>("\"back\\\\slash\""), String("back\\slash"));
    EXPECT_EQ(Value<String>("'it\\'s'"), String("it's"));
}

TEST_F(RhoSemanticsTest, AnUnknownEscapeIsAnError) {
    EXPECT_EQ(TranslateError("s = \"a\\qb\""), "1:8: Bad escape sequence q");
}
