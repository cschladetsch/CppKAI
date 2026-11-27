// xs.at(i), s.at(i) and m.at(k): [ ] as a method, so they also work on list
// and string literals, [10, 20].at(0) and "hi".at(0). Indexing a literal
// with [ ] is rejected, since Rho would read [10, 20][0] as two lists.

#include <gtest/gtest.h>

#include "KAI/Language/Sigma/SigmaTranslator.h"
#include "TestLangCommon.h"

using namespace kai;

struct SigmaListAtTests : TestLangCommon {
    void SetUp() override {
        TestLangCommon::SetUp();
        console_.SetLanguage(Language::Sigma);
    }

    std::string FirstError(const std::string &code) {
        SigmaTranslator sigma(*reg_);
        sigma.Compile(code.c_str());
        return sigma.GetErrors().empty() ? "" : sigma.GetErrors().front();
    }

    template <class T>
    T Run(const std::string &code) {
        data_->Clear();
        console_.Execute(code.c_str(), Structure::Program);
        EXPECT_FALSE(data_->Empty()) << "no result for:\n" << code << "\n" << FirstError(code);
        if (data_->Empty()) return T();
        Object top = data_->Top();
        EXPECT_TRUE(top.IsType<T>()) << "wrong result type for:\n" << code;
        return top.IsType<T>() ? ConstDeref<T>(top) : T();
    }
};

TEST_F(SigmaListAtTests, ReadsAnElementOfANamedList) {
    EXPECT_EQ(Run<int>("xs: List[int] = [10, 20]\nxs.at(1)"), 20);
}

TEST_F(SigmaListAtTests, ReadsAnElementOfALiteral) {
    EXPECT_EQ(Run<int>("[10, 20].at(0)"), 10);
}

TEST_F(SigmaListAtTests, Chains) {
    EXPECT_EQ(Run<int>("[[1, 2], [3]].at(0).at(1)"), 2);
}

TEST_F(SigmaListAtTests, OtherMethodsWorkOnALiteral) {
    EXPECT_EQ(Run<int>("[1, 2, 3].size()"), 3);
}

TEST_F(SigmaListAtTests, ReadsAMapValue) {
    EXPECT_EQ(Run<int>("m: Map[str, int] = {\"a\": 1, \"b\": 2}\nm.at(\"b\")"), 2);
}

TEST_F(SigmaListAtTests, TheResultHasTheElementType) {
    EXPECT_EQ(FirstError("y: str = [10, 20].at(0)"), "1:21: cannot initialise 'y': expected str, got int");
}

TEST_F(SigmaListAtTests, TheIndexMustBeAnInt) {
    EXPECT_EQ(FirstError("x: int = [10, 20].at(\"a\")"), "1:22: argument 1 of 'at': expected int, got str");
}

// A character of a string is a one-character str, by [ ] or .at.
TEST_F(SigmaListAtTests, IndexesAString) {
    EXPECT_EQ(Run<String>("s: str = \"hello\"\ns[1]"), String("e"));
}

TEST_F(SigmaListAtTests, AtOnAString) {
    EXPECT_EQ(Run<String>("s: str = \"hello\"\ns.at(4)"), String("o"));
}

TEST_F(SigmaListAtTests, AtOnAStringLiteral) {
    EXPECT_EQ(Run<String>("\"hi\".at(0)"), String("h"));
}

TEST_F(SigmaListAtTests, ACharacterIsAStr) {
    EXPECT_EQ(FirstError("s: str = \"ab\"\nn: int = s.at(0)"), "2:14: cannot initialise 'n': expected int, got str");
}

TEST_F(SigmaListAtTests, IndexingAStringLiteralIsRejected) {
    EXPECT_EQ(FirstError("c: str = \"ab\"[0]"),
              "1:14: a string literal cannot be indexed with [ ]; use .at(i) (found '[')");
}

TEST_F(SigmaListAtTests, StringIndexOutOfRange) {
    const std::string report = console_.Process(String("s: str = \"hello\"\nprint(s[9])")).StdString();
    EXPECT_EQ(report.substr(0, report.find('\n')), "Error: 2:8: Index out of range: index=9, size=5");
}

TEST_F(SigmaListAtTests, IndexingALiteralIsRejected) {
    EXPECT_EQ(FirstError("x: int = [10, 20][0]"),
              "1:18: a list literal cannot be indexed with [ ]; use .at(i) (found '[')");
}

TEST_F(SigmaListAtTests, OutOfRangeIsAnErrorAtTheAt) {
    const std::string report = console_.Process(String("print([10, 20].at(5))")).StdString();
    EXPECT_EQ(report.substr(0, report.find('\n')), "Error: 1:16: Index out of range: index=5, size=2");
}
