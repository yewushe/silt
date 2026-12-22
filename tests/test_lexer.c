#include "test_helpers.h"
#include <string.h>
#include "../src/lexer.h"

static bool tokenEquals(Token tok, TokenType expectedType, const char* expectedLexeme, int expectedLine) {
    return tok.type == expectedType &&
           tok.line == expectedLine &&
           (int)strlen(expectedLexeme) == tok.length &&
           memcmp(tok.start, expectedLexeme, (size_t)tok.length) == 0;
}

void run_lexer_tests(void) {
    // 1. Single-char & two-char operators + EOF
    {
        initLexer("(){},.-+;/ *% ! != = == > >= < <=");
        Token t;

        t = scanToken(); assert(tokenEquals(t, TOKEN_LEFT_PAREN, "(", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_RIGHT_PAREN, ")", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_LEFT_BRACE, "{", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_RIGHT_BRACE, "}", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_COMMA, ",", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_DOT, ".", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_MINUS, "-", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_PLUS, "+", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_SEMICOLON, ";", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_SLASH, "/", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_STAR, "*", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_PERCENT, "%", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_BANG, "!", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_BANG_EQUAL, "!=", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_EQUAL, "=", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_EQUAL_EQUAL, "==", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_GREATER, ">", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_GREATER_EQUAL, ">=", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_LESS, "<", 1));
        t = scanToken(); assert(tokenEquals(t, TOKEN_LESS_EQUAL, "<=", 1));
        t = scanToken(); assert(t.type == TOKEN_EOF);
    }

    // 2. Keywords vs. identifiers & line counting
    {
        const char* src =
            "and class else false for fun if nil or\n"
            "print return super this true var while\n"
            "foo_bar _baz123 android true_story";
        initLexer(src);

        assert(scanToken().type == TOKEN_AND);
        assert(scanToken().type == TOKEN_CLASS);
        assert(scanToken().type == TOKEN_ELSE);
        assert(scanToken().type == TOKEN_FALSE);
        assert(scanToken().type == TOKEN_FOR);
        assert(scanToken().type == TOKEN_FUN);
        assert(scanToken().type == TOKEN_IF);
        assert(scanToken().type == TOKEN_NIL);
        assert(scanToken().type == TOKEN_OR);
        assert(scanToken().type == TOKEN_PRINT);
        assert(scanToken().type == TOKEN_RETURN);
        assert(scanToken().type == TOKEN_SUPER);
        assert(scanToken().type == TOKEN_THIS);
        assert(scanToken().type == TOKEN_TRUE);
        assert(scanToken().type == TOKEN_VAR);
        assert(scanToken().type == TOKEN_WHILE);

        Token id1 = scanToken();
        assert(tokenEquals(id1, TOKEN_IDENTIFIER, "foo_bar", 3));
        Token id2 = scanToken();
        assert(tokenEquals(id2, TOKEN_IDENTIFIER, "_baz123", 3));
        Token id3 = scanToken();
        assert(tokenEquals(id3, TOKEN_IDENTIFIER, "android", 3));
        Token id4 = scanToken();
        assert(tokenEquals(id4, TOKEN_IDENTIFIER, "true_story", 3));
        assert(scanToken().type == TOKEN_EOF);
    }

    // 3. Numbers (int, decimal, trailing dot not consumed)
    {
        initLexer("42 3.14 0.5 10.");
        assert(tokenEquals(scanToken(), TOKEN_NUMBER, "42", 1));
        assert(tokenEquals(scanToken(), TOKEN_NUMBER, "3.14", 1));
        assert(tokenEquals(scanToken(), TOKEN_NUMBER, "0.5", 1));
        assert(tokenEquals(scanToken(), TOKEN_NUMBER, "10", 1));
        assert(tokenEquals(scanToken(), TOKEN_DOT, ".", 1));
        assert(scanToken().type == TOKEN_EOF);
    }

    // 4. Strings (single-line & multiline)
    {
        initLexer("\"hello\" \"line1\nline2\"");
        assert(tokenEquals(scanToken(), TOKEN_STRING, "\"hello\"", 1));
        assert(tokenEquals(scanToken(), TOKEN_STRING, "\"line1\nline2\"", 2));
        assert(scanToken().type == TOKEN_EOF);
    }

    // 5. Line & block comments (including multiline line numbers)
    {
        const char* src =
            "// ignored comment\n"
            "/* block\n"
            "   comment */\n"
            "123";
        initLexer(src);
        assert(tokenEquals(scanToken(), TOKEN_NUMBER, "123", 4));
        assert(scanToken().type == TOKEN_EOF);
    }

    // 6. Error tokens: unexpected char, unterminated string, unterminated block comment
    {
        initLexer("@");
        Token err1 = scanToken();
        assert(err1.type == TOKEN_ERROR);
        assert(strcmp(err1.start, "Unexpected character.") == 0);

        initLexer("\"oops");
        Token err2 = scanToken();
        assert(err2.type == TOKEN_ERROR);
        assert(strcmp(err2.start, "Unterminated string.") == 0);

        initLexer("/* unclosed");
        Token err3 = scanToken();
        assert(err3.type == TOKEN_ERROR);
        assert(strcmp(err3.start, "Unterminated block comment.") == 0);
        assert(scanToken().type == TOKEN_EOF);
    }

    printf("[PASS] lexer.c\n");
}
