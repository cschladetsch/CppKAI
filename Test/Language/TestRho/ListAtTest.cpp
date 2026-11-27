#include <gtest/gtest.h>

#include <KAI/Language/Rho/RhoTranslator.h>

#include "TestLangCommon.h"

using namespace kai;

// `xs.at(i)` is `xs[i]` as a method, so it also works on a list literal:
// `[1, 2].at(0)`. Indexing a literal with `[ ]` is an error, since
// `[1, 2][0]` reads as two lists.

namespace {

struct ListAtTest : TestLangCommon {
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

    // The first line of the error from translating `code`, or "" if none.
    std::string TranslateError(const std::string &code) {
        RhoTranslator rho(console_.GetRegistry());
        rho.Translate(code.c_str(), Structure::Program);
        return rho.failed ? rho.error.substr(0, rho.error.find('\n')) : "";
    }
};

}  // namespace

TEST_F(ListAtTest, ReadsAnElementOfANamedList) {
    EXPECT_EQ(Value<int>("xs = [10, 20]\nxs.at(1)"), 20);
}

TEST_F(ListAtTest, ReadsAnElementOfALiteral) {
    EXPECT_EQ(Value<int>("[10, 20].at(0)"), 10);
}

TEST_F(ListAtTest, Chains) {
    EXPECT_EQ(Value<int>("[[1, 2], [3]].at(0).at(1)"), 2);
}

TEST_F(ListAtTest, AnIndexMayFollowTheCall) {
    // `[ ]` after a call is fine: it is not right after the literal.
    EXPECT_EQ(Value<int>("[[1, 2], [3]].at(1)[0]"), 3);
}

TEST_F(ListAtTest, WorksOnAString) {
    EXPECT_EQ(Value<String>("s = \"abc\"\ns.at(2)"), String("c"));
}

TEST_F(ListAtTest, OtherMethodsWorkOnALiteral) {
    EXPECT_EQ(Value<int>("[1, 2, 3].size()"), 3);
}

TEST_F(ListAtTest, OutOfRangeIsReportedAtTheAt) {
    const std::string report = console_.Process(String("[1, 2].at(5)")).StdString();
    EXPECT_EQ(report.substr(0, report.find('\n')), "Error: 1:8: Index out of range: index=5, size=2");
}

TEST_F(ListAtTest, IndexingALiteralIsAnError) {
    EXPECT_EQ(TranslateError("x = [1, 2][0]"), "1:11: A list literal cannot be indexed with [ ]; use .at(i)");
}

TEST_F(ListAtTest, TheFirstErrorIsTheOneReported) {
    // Inside a call, the ')' check fails after the literal does; the
    // literal's error is the one to keep.
    EXPECT_EQ(TranslateError("print([1, 2][1])"), "1:13: A list literal cannot be indexed with [ ]; use .at(i)");
}

TEST_F(ListAtTest, AStringLiteralTakesMethods) {
    EXPECT_EQ(Value<String>("\"hello\".at(1)"), String("e"));
    EXPECT_EQ(Value<int>("\"hello\".size()"), 5);
}

TEST_F(ListAtTest, IndexingAStringLiteralIsAnError) {
    EXPECT_EQ(TranslateError("c = \"ab\"[0]"), "1:9: A string literal cannot be indexed with [ ]; use .at(i)");
}

TEST_F(ListAtTest, AListLiteralOnItsOwnLineIsUnchanged) {
    EXPECT_EQ(TranslateError("x = [1, 2]\ny = [3]"), "");
}
