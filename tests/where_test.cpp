#include <gtest/gtest.h>
#include "../include/Lexer.h"
#include "../include/Parser.h"
#include "../include/SemanticAnalyzer.h"
#include "../include/SymbolTable.h"

// Helper to build AST from SQL string
std::unique_ptr<SelectNode> buildAst(const std::string& sql) {
    Lexer lexer(sql);
    std::vector<Token> tokens = lexer.tokenize();
    Parser parser(tokens);
    return parser.parse();
}

TEST(WhereTest, ValidWhereProducesNoErrors) {
    std::string sql = "SELECT * FROM usuarios WHERE edad > 18;";
    auto ast = buildAst(sql);

    SymbolTable st;
    SemanticAnalyzer analyzer(st);
    bool ok = analyzer.analyze(ast.get());

    EXPECT_TRUE(ok);
    EXPECT_TRUE(analyzer.getErrors().empty());
}

TEST(WhereTest, UnknownWhereColumnReportsDiagnostic) {
    std::string sql = "SELECT * FROM usuarios WHERE no_existe > 10;";
    auto ast = buildAst(sql);

    SymbolTable st;
    SemanticAnalyzer analyzer(st);
    bool ok = analyzer.analyze(ast.get());

    EXPECT_FALSE(ok);
    const auto& errs = analyzer.getErrors();
    bool found = false;
    for (const auto& e : errs) {
        if (e.find("SEMANTIC_UNKNOWN_WHERE_COLUMN") != std::string::npos) {
            found = true; break;
        }
    }
    EXPECT_TRUE(found);
}

TEST(WhereTest, TypeMismatchReportsDiagnostic) {
    // nombre is VARCHAR, comparing with a number should report type mismatch
    std::string sql = "SELECT * FROM usuarios WHERE nombre > 5;";
    auto ast = buildAst(sql);

    SymbolTable st;
    SemanticAnalyzer analyzer(st);
    bool ok = analyzer.analyze(ast.get());

    EXPECT_FALSE(ok);
    const auto& errs = analyzer.getErrors();
    bool found = false;
    for (const auto& e : errs) {
        if (e.find("SEMANTIC_TYPE_MISMATCH") != std::string::npos) {
            found = true; break;
        }
    }
    EXPECT_TRUE(found);
}

TEST(WhereTest, MissingOperandRaisesSyntaxError) {
    std::string sql = "SELECT * FROM usuarios WHERE edad > ;";
    Lexer lexer(sql);
    auto tokens = lexer.tokenize();
    Parser parser(tokens);

    try {
        auto ast = parser.parse();
        // If parse() returns, it's an error
        FAIL() << "Expected runtime_error due to missing WHERE operand";
    } catch (const std::runtime_error& e) {
        std::string msg = e.what();
        EXPECT_NE(msg.find("SYNTACTIC_EXPECTED_WHERE_OPERAND"), std::string::npos);
    }
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
