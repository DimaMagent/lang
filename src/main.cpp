#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <variant>
#include <memory>
#include <cctype>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <stack>

// МОДЕЛЬ ДАННЫХ

struct Value;
using Array = std::vector<Value>;

struct Value {
    std::variant<long long, Array> data;

    Value() : data(0LL) {}
    Value(long long v) : data(v) {}
    Value(const Array& a) : data(a) {}

    bool isNumber() const { return std::holds_alternative<long long>(data); }
    bool isArray() const { return std::holds_alternative<Array>(data); }

    long long asNumber() const {
        if (!isNumber()) throw std::runtime_error("Ожидалось числовое значение");
        return std::get<long long>(data);
    }

    const Array& asArray() const {
        if (!isArray()) throw std::runtime_error("Ожидался массив");
        return std::get<Array>(data);
    }
};

//ЛЕКСЕР

enum class TokenType {
    NUMBER,
    IDENT,
    LBRACKET,   // [
    RBRACKET,   // ]
    COLON,      // :
    SEMICOLON,  // ;
    PIPE,       // |
    PLUS,       // +
    MINUS,      // -
    STAR,       // *
    LPAREN,     // (
    RPAREN,     // )
    COMMA,      // ,
    END_OF_FILE
};

struct Token {
    TokenType type;
    std::string text;
    size_t line;
    size_t col;
};

class Lexer {
    std::string src;
    size_t pos = 0;
    size_t line = 1;
    size_t col = 1;

    char peek(size_t offset = 0) const {
        if (pos + offset >= src.size()) return '\0';
        return src[pos + offset];
    }

    char advance() {
        char c = peek();
        if (c == '\0') return c;
        pos++;
        if (c == '\n') {
            line++;
            col = 1;
        } else {
            col++;
        }
        return c;
    }

    void skipWhitespaceAndComments() {
        while (pos < src.size()) {
            char c = peek();
            if (std::isspace(static_cast<unsigned char>(c))) {
                advance();
            } else if (c == '\\') {
                while (pos < src.size() && peek() != '\n') advance();
            } else if (c == '#') {
                while (pos < src.size() && peek() != '\n') advance();
            } else {
                break;
            }
        }
    }

    Token readNumber(size_t startLine, size_t startCol) {
        std::string text;
        if (peek() == '+' || peek() == '-') {
            text += advance();
        }
        while (std::isdigit(static_cast<unsigned char>(peek()))) {
            text += advance();
        }
        return {TokenType::NUMBER, text, startLine, startCol};
    }

    Token readIdent(size_t startLine, size_t startCol) {
        std::string text;
        while (std::isalpha(static_cast<unsigned char>(peek())) || peek() == '_') {
            text += advance();
        }
        return {TokenType::IDENT, text, startLine, startCol};
    }

public:
    explicit Lexer(const std::string& input) : src(input) {}

    std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        while (true) {
            skipWhitespaceAndComments();
            if (pos >= src.size()) break;

            size_t startLine = line;
            size_t startCol = col;
            char c = peek();

            if (std::isdigit(static_cast<unsigned char>(c)) ||
                ((c == '+' || c == '-') && std::isdigit(static_cast<unsigned char>(peek(1))))) {
                tokens.push_back(readNumber(startLine, startCol));
            } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                tokens.push_back(readIdent(startLine, startCol));
            } else {
                advance();
                switch (c) {
                    case '[': tokens.push_back({TokenType::LBRACKET, "[", startLine, startCol}); break;
                    case ']': tokens.push_back({TokenType::RBRACKET, "]", startLine, startCol}); break;
                    case ':': tokens.push_back({TokenType::COLON, ":", startLine, startCol}); break;
                    case ';': tokens.push_back({TokenType::SEMICOLON, ";", startLine, startCol}); break;
                    case '|': tokens.push_back({TokenType::PIPE, "|", startLine, startCol}); break;
                    case '+': tokens.push_back({TokenType::PLUS, "+", startLine, startCol}); break;
                    case '-': tokens.push_back({TokenType::MINUS, "-", startLine, startCol}); break;
                    case '*': tokens.push_back({TokenType::STAR, "*", startLine, startCol}); break;
                    case '(': tokens.push_back({TokenType::LPAREN, "(", startLine, startCol}); break;
                    case ')': tokens.push_back({TokenType::RPAREN, ")", startLine, startCol}); break;
                    case ',': tokens.push_back({TokenType::COMMA, ",", startLine, startCol}); break;
                    default:
                        throw std::runtime_error(
                            "Лексическая ошибка на строке " + std::to_string(startLine) +
                            ", столбце " + std::to_string(startCol) +
                            ": неизвестный символ '" + std::string(1, c) + "'"
                        );
                }
            }
        }
        tokens.push_back({TokenType::END_OF_FILE, "", line, col});
        return tokens;
    }
};

//ПАРСЕР И ВЫЧИСЛИТЕЛЬ

class Parser {
    std::vector<Token> tokens;
    size_t pos = 0;
    std::map<std::string, Value> constants;

    const Token& peek(size_t offset = 0) const {
        if (pos + offset >= tokens.size()) return tokens.back();
        return tokens[pos + offset];
    }

    const Token& advance() {
        const Token& t = peek();
        if (pos < tokens.size() - 1) pos++;
        return t;
    }

    const Token& expect(TokenType type, const std::string& msg) {
        if (peek().type != type) {
            throw std::runtime_error(
                "Синтаксическая ошибка на строке " + std::to_string(peek().line) +
                ", столбце " + std::to_string(peek().col) + ": " + msg +
                ", найдено '" + peek().text + "'"
            );
        }
        return advance();
    }

    // Вычисление постфиксного выражения внутри | ... |
    Value parseConstExpr() {
        expect(TokenType::PIPE, "Ожидался символ '|'");
        std::vector<Value> st;

        while (peek().type != TokenType::PIPE && peek().type != TokenType::END_OF_FILE) {
            const Token& t = peek();
            if (t.type == TokenType::NUMBER) {
                advance();
                st.emplace_back(std::stoll(t.text));
            } else if (t.type == TokenType::LBRACKET) {
                st.push_back(parseArray());
            } else if (t.type == TokenType::PLUS || t.type == TokenType::MINUS || t.type == TokenType::STAR) {
                advance();
                if (st.size() < 2) {
                    throw std::runtime_error("Недостаточно операндов для операции '" + t.text +
                                             "' на строке " + std::to_string(t.line));
                }
                long long b = st.back().asNumber(); st.pop_back();
                long long a = st.back().asNumber(); st.pop_back();
                if (t.type == TokenType::PLUS) st.emplace_back(a + b);
                else if (t.type == TokenType::MINUS) st.emplace_back(a - b);
                else st.emplace_back(a * b);
            } else if (t.type == TokenType::IDENT) {
                if (t.text == "min") {
                    advance();
                    // Поддержка вызова min() как функции (с аргументами в скобках или из стека)
                    if (peek().type == TokenType::LPAREN) {
                        advance();
                        std::vector<long long> args;
                        if (peek().type != TokenType::RPAREN) {
                            while (true) {
                                Value v = parseValue();
                                if (v.isNumber()) {
                                    args.push_back(v.asNumber());
                                } else {
                                    for (const auto& item : v.asArray()) {
                                        args.push_back(item.asNumber());
                                    }
                                }
                                if (peek().type == TokenType::COMMA) {
                                    advance();
                                } else {
                                    break;
                                }
                            }
                        }
                        expect(TokenType::RPAREN, "Ожидалась ')'");
                        if (args.empty()) throw std::runtime_error("min() требует хотя бы один аргумент");
                        st.emplace_back(*std::min_element(args.begin(), args.end()));
                    } else {
                        if (st.size() < 2) {
                            throw std::runtime_error("Недостаточно операндов для min на строке " +
                                                     std::to_string(t.line));
                        }
                        long long b = st.back().asNumber(); st.pop_back();
                        long long a = st.back().asNumber(); st.pop_back();
                        st.emplace_back(std::min(a, b));
                    }
                } else if (t.text == "abs") {
                    advance();
                    if (peek().type == TokenType::LPAREN) {
                        advance();
                        long long a = parseValue().asNumber();
                        expect(TokenType::RPAREN, "Ожидалась ')'");
                        st.emplace_back(std::llabs(a));
                    } else {
                        if (st.empty()) {
                            throw std::runtime_error("Недостаточно операндов для abs на строке " +
                                                     std::to_string(t.line));
                        }
                        long long a = st.back().asNumber(); st.pop_back();
                        st.emplace_back(std::llabs(a));
                    }
                } else {
                    advance();
                    auto it = constants.find(t.text);
                    if (it == constants.end()) {
                        throw std::runtime_error("Необъявленная константа '" + t.text +
                                                 "' на строке " + std::to_string(t.line));
                    }
                    st.push_back(it->second);
                }
            } else {
                throw std::runtime_error("Неожиданный токен '" + t.text +
                                         "' в константном выражении на строке " + std::to_string(t.line));
            }
        }

        expect(TokenType::PIPE, "Ожидался закрывающий символ '|'");
        if (st.size() != 1) {
            throw std::runtime_error("Некорректное постфиксное выражение: в стеке осталось значений: " +
                                     std::to_string(st.size()));
        }
        return st.back();
    }

    Value parseArray() {
        expect(TokenType::LBRACKET, "Ожидался '['");
        Array arr;
        while (peek().type != TokenType::RBRACKET && peek().type != TokenType::END_OF_FILE) {
            arr.push_back(parseValue());
        }
        expect(TokenType::RBRACKET, "Ожидался ']'");
        return Value(arr);
    }

    Value parseValue() {
        const Token& t = peek();
        if (t.type == TokenType::NUMBER) {
            advance();
            return Value(std::stoll(t.text));
        }
        if (t.type == TokenType::LBRACKET) {
            return parseArray();
        }
        if (t.type == TokenType::PIPE) {
            return parseConstExpr();
        }
        throw std::runtime_error(
            "Синтаксическая ошибка на строке " + std::to_string(t.line) +
            ", столбце " + std::to_string(t.col) +
            ": ожидалось значение (число, массив или выражение |...|), найдено '" + t.text + "'"
        );
    }

public:
    explicit Parser(const std::vector<Token>& toks) : tokens(toks) {}

    std::vector<std::pair<std::string, Value>> parseProgram() {
        std::vector<std::pair<std::string, Value>> ordered;
        while (peek().type != TokenType::END_OF_FILE) {
            // Объявление константы: имя: значение;
            if (peek().type == TokenType::IDENT && peek(1).type == TokenType::COLON) {
                std::string name = advance().text;
                advance(); // ':'
                Value val = parseValue();
                expect(TokenType::SEMICOLON, "Ожидалась ';' после объявления константы");
                constants[name] = val;
                ordered.emplace_back(name, val);
            } else {
                Value val = parseValue();
                ordered.emplace_back("value", val);
            }
        }
        return ordered;
    }
};

// ГЕНЕРАТОР XML

std::string escapeXml(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '&':  out += "&amp;";  break;
            case '<':  out += "&lt;";   break;
            case '>':  out += "&gt;";   break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default:   out += c;        break;
        }
    }
    return out;
}

void writeXmlValue(std::ostream& os, const Value& val, const std::string& tag, int indent) {
    std::string pad(indent, ' ');
    if (val.isNumber()) {
        os << pad << "<" << tag << ">" << val.asNumber() << "</" << tag << ">\n";
    } else {
        os << pad << "<" << tag << ">\n";
        for (const auto& item : val.asArray()) {
            writeXmlValue(os, item, "item", indent + 2);
        }
        os << pad << "</" << tag << ">\n";
    }
}

void toXml(std::ostream& os, const std::vector<std::pair<std::string, Value>>& items) {
    os << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    os << "<config>\n";
    for (const auto& [name, val] : items) {
        writeXmlValue(os, val, escapeXml(name), 2);
    }
    os << "</config>\n";
}

// MAIN

int main(int argc, char* argv[]) {
    std::string inputPath;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "-i" || arg == "--input") && i + 1 < argc) {
            inputPath = argv[++i];
        } else if (arg.rfind("--input=", 0) == 0) {
            inputPath = arg.substr(8);
        }
    }

    if (inputPath.empty()) {
        std::cerr << "Использование: " << (argc > 0 ? argv[0] : "app")
                  << " -i <путь_к_входному_файлу>\n";
        return 1;
    }

    std::ifstream file(inputPath);
    if (!file.is_open()) {
        std::cerr << "Ошибка: не удалось открыть файл '" << inputPath << "'\n";
        return 1;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();

    try {
        Lexer lexer(buffer.str());
        auto tokens = lexer.tokenize();

        Parser parser(tokens);
        auto result = parser.parseProgram();

        toXml(std::cout, result);
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }

    return 0;
}
