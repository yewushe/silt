#include <ctype.h>
#include <string.h>

#include "common.h"
#include "lexer.h"

typedef struct {
	const char* start;
	const char* current;
	int line;
} Scanner;

static Scanner scanner;

void initLexer(const char* source) {
	scanner.start = source;
	scanner.current = source;
	scanner.line = 1;
}

static bool isAtEnd(void) {
	return *scanner.current == '\0';
}

static char advance(void) {
	return *scanner.current++;
}

static char peek(void) {
	return *scanner.current;
}

static char peekNext(void) {
	if (isAtEnd()) {
		return '\0';
	}
	return scanner.current[1];
}

static bool match(char expected) {
	if (isAtEnd()) {
		return false;
	}
	if (*scanner.current != expected) {
		return false;
	}
	scanner.current++;
	return true;
}

static Token makeToken(TokenType type) {
	Token token;
	token.type = type;
	token.start = scanner.start;
	token.length = (int)(scanner.current - scanner.start);
	token.line = scanner.line;
	return token;
}

static Token errorToken(const char* message) {
	Token token;
	token.type = TOKEN_ERROR;
	token.start = message;
	token.length = (int)strlen(message);
	token.line = scanner.line;
	return token;
}

static bool skipWhitespace(void) {
	for (;;) {
		char c = peek();
		switch (c) {
			case ' ':
			case '\r':
			case '\t':
				advance();
				break;
			case '\n':
				scanner.line++;
				advance();
				break;
			case '/':
				if (peekNext() == '/') {
					while (peek() != '\n' && !isAtEnd()) {
						advance();
					}
				} else if (peekNext() == '*') {
					advance(); // '/'
					advance(); // '*'
					bool closed = false;
					while (!isAtEnd()) {
						if (peek() == '\n') {
							scanner.line++;
						}
						if (peek() == '*' && peekNext() == '/') {
							advance(); // '*'
							advance(); // '/'
							closed = true;
							break;
						}
						advance();
					}
					if (!closed) {
						return false;
					}
				} else {
					return true;
				}
				break;
			default:
				return true;
		}
	}
}

typedef struct {
	const char* word;
	int length;
	TokenType type;
} Keyword;

static const Keyword keywords[] = {
	{"and",    3, TOKEN_AND},
	{"class",  5, TOKEN_CLASS},
	{"else",   4, TOKEN_ELSE},
	{"false",  5, TOKEN_FALSE},
	{"for",    3, TOKEN_FOR},
	{"fn",     2, TOKEN_FUN},
	{"if",     2, TOKEN_IF},
	{"nil",    3, TOKEN_NIL},
	{"or",     2, TOKEN_OR},
	{"return", 6, TOKEN_RETURN},
	{"super",  5, TOKEN_SUPER},
	{"this",   4, TOKEN_THIS},
	{"true",   4, TOKEN_TRUE},
	{"var",    3, TOKEN_VAR},
	{"while",  5, TOKEN_WHILE},
	{"let",    3, TOKEN_LET},
	{"break", 5, TOKEN_BREAK},
	{"continue", 8, TOKEN_CONTINUE},
	{"import",   6, TOKEN_IMPORT},
};

static TokenType identifierType(void) {
	int length = (int)(scanner.current - scanner.start);
	int count = (int)(sizeof(keywords) / sizeof(keywords[0]));

	for (int i = 0; i < count; i++) {
		if (keywords[i].length == length &&
		    memcmp(scanner.start, keywords[i].word, (size_t)length) == 0) {
			return keywords[i].type;
		}
	}
	return TOKEN_IDENTIFIER;
}

static Token identifier(void) {
	while (isalnum((unsigned char)peek()) || peek() == '_') {
		advance();
	}
	return makeToken(identifierType());
}

static Token number(void) {
	while (isdigit((unsigned char)peek())) {
		advance();
	}

	if (peek() == '.' && isdigit((unsigned char)peekNext())) {
		advance(); // consume '.'
		while (isdigit((unsigned char)peek())) {
			advance();
		}
	}

	return makeToken(TOKEN_NUMBER);
}

static Token string(void) {
	while (peek() != '"' && !isAtEnd()) {
		if (peek() == '\n') {
			scanner.line++;
		}
		advance();
	}

	if (isAtEnd()) {
		return errorToken("Unterminated string.");
	}

	advance(); // closing '"'
	return makeToken(TOKEN_STRING);
}


Token scanToken(void) {
	if (!skipWhitespace()) {
		return errorToken("Unterminated block comment.");
	}

	scanner.start = scanner.current;

	if (isAtEnd()) {
		return makeToken(TOKEN_EOF);
	}

	char c = advance();

	if (isalpha((unsigned char)c) || c == '_') {
		return identifier();
	}
	if (isdigit((unsigned char)c)) {
		return number();
	}

	switch (c) {
		case '(': return makeToken(TOKEN_LEFT_PAREN);
		case ')': return makeToken(TOKEN_RIGHT_PAREN);
		case '{': return makeToken(TOKEN_LEFT_BRACE);
		case '}': return makeToken(TOKEN_RIGHT_BRACE);
		case ';': return makeToken(TOKEN_SEMICOLON);
		case ',': return makeToken(TOKEN_COMMA);
		case '.': return makeToken(TOKEN_DOT);
		case '-': return makeToken(TOKEN_MINUS);
		case '+': return makeToken(TOKEN_PLUS);
		case '/': return makeToken(TOKEN_SLASH);
		case '*': return makeToken(TOKEN_STAR);
		case '%': return makeToken(TOKEN_PERCENT);
		case '?': return makeToken(TOKEN_QUESTION);
		case ':': return makeToken(TOKEN_COLON);
		case '[': return makeToken(TOKEN_LEFT_BRACKET);
		case ']': return makeToken(TOKEN_RIGHT_BRACKET);
		case '!':
			return makeToken(match('=') ? TOKEN_BANG_EQUAL : TOKEN_BANG);
		case '=':
			return makeToken(match('=') ? TOKEN_EQUAL_EQUAL : TOKEN_EQUAL);
		case '<':
			return makeToken(match('=') ? TOKEN_LESS_EQUAL : TOKEN_LESS);
		case '>':
			return makeToken(match('=') ? TOKEN_GREATER_EQUAL : TOKEN_GREATER);
		case '"':
			return string();
	}

	return errorToken("Unexpected character.");
}

