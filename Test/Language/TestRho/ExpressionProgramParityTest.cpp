#include <gtest/gtest.h>

#include <KAI/Language/Rho/RhoTranslator.h>

#include "TestLangCommon.h"

using namespace kai;

struct ExpressionProgramParityTest : TestLangCommon {};

TEST_F(ExpressionProgramParityTest, CompactArithmeticMatchesBetweenEntryPoints) {
    console_.SetLanguage(Language::Rho);

    data_->Clear();
    console_.Execute("1+2", Structure::Expression);
    ASSERT_FALSE(data_->Empty()) << "Expression entrypoint produced no result";
    Object expr_result = data_->Top();
    ASSERT_TRUE(expr_result.IsType<int>())
        << "Expression result type mismatch: "
        << expr_result.GetClass()->GetName();
    EXPECT_EQ(3, ConstDeref<int>(expr_result));

    data_->Clear();
    console_.Execute("1+2", Structure::Program);
    ASSERT_FALSE(data_->Empty()) << "Program entrypoint produced no result";
    Object prog_result = data_->Top();
    ASSERT_TRUE(prog_result.IsType<int>())
        << "Program result type mismatch: " << prog_result.GetClass()->GetName();
    EXPECT_EQ(3, ConstDeref<int>(prog_result));
}

TEST_F(ExpressionProgramParityTest, ConsoleProcessProducesValueForCompactArithmetic) {
    console_.SetLanguage(Language::Rho);

    data_->Clear();
    String output = console_.Process("1+2");
    EXPECT_TRUE(output.Empty()) << output.CStr();

    ASSERT_FALSE(data_->Empty()) << "Console::Process produced no stack value";
    Object result = data_->Top();
    ASSERT_TRUE(result.IsType<int>())
        << "Process result type mismatch: " << result.GetClass()->GetName();
    EXPECT_EQ(3, ConstDeref<int>(result));
}

// Console::Process runs every line, not only the first.
TEST_F(ExpressionProgramParityTest, ConsoleProcessRunsEveryLine) {
    console_.SetLanguage(Language::Rho);

    data_->Clear();
    String output = console_.Process("1+2\n3+4");
    EXPECT_TRUE(output.Empty()) << output.CStr();

    ASSERT_EQ(2, data_->Size()) << "the second line did not run";
    EXPECT_EQ(7, ConstDeref<int>(data_->Top()));
}

// As an expression, text after the first expression is an error, not dropped.
TEST_F(ExpressionProgramParityTest, ExpressionRejectsTrailingInput) {
    RhoTranslator trailing(console_.GetRegistry());
    EXPECT_FALSE(trailing.Translate("1+2\n3+4", Structure::Expression).Exists());
    EXPECT_TRUE(trailing.failed);

    // Trailing newlines alone are fine.
    RhoTranslator newlines(console_.GetRegistry());
    EXPECT_TRUE(newlines.Translate("1+2\n\n", Structure::Expression).Exists());
    EXPECT_FALSE(newlines.failed) << newlines.error;
}
