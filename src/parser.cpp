#include "minidb/parser.hpp"
#include "minidb/lexer.hpp"
#include <charconv>
#include <cmath>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace minidb {
namespace {

class Parser {
public:
    explicit Parser(std::string_view sql) : tokens_(lex(sql)){}


    Statement statement() {
        auto result =command();
        take(";");
        if (head().kind != TokenKind::end) fail("expected end of statement");

        return result;
    }


private:
    const Token& head() const {return tokens_[position_]; }

    [[noreturn]] void fail(const std::string& message) const {
        throw std::runtime_error("SQL byte " + std::to_string(head().offset+1) + ": " + message);
    }
    bool take(std::string_view text) {
        if((head().kind != TokenKind::keyword && head().kind != TokenKind::punctuation &&
                head().kind != TokenKind::comparison) || head().text != text) return false;
        ++position_;
        return true;
   }


    void expect(std::string_view text){
        if(!take(text)) fail("expected " + std::string(text));
    }

    std::string name(){
         if(head().kind != TokenKind::identifier || !validName(head().text)) fail("expected a valid identifier");
        return tokens_[position_++].text;
    }

    Value literal() {
        if(take("TRUE")) return true;
        if (take("FALSE")) return false;
         if (head().kind == TokenKind::string) return tokens_[position_++].text;
        if(head().kind != TokenKind::number) fail("expected a numeric, string or Boolean literal");
        const auto& text=head().text;
        if(text.find_first_of(".eE") != std::string::npos) {
            std::istringstream stream(text);
            stream.imbue(std::locale::classic());
            double number{};
            if(!(stream >> number) || !stream.eof() || !std::isfinite(number)) fail("invalid FLOAT");
            ++position_;
            return number;
        }
        std::int64_t number{};
        const auto* begin = text.data() + (text.front() == '+' ? 1 : 0);
        const auto parsed =  std::from_chars(begin, text.data()+text.size(),number);
        if(parsed.ec != std::errc{} || parsed.ptr != text.data()+text.size()) fail("invalid or overflowing INT");
        ++position_;
        return number;
     }
    Type type() {
        if (take("INT")) return Type::integer;
        if (take("FLOAT")) return Type::floating;
        if(take("TEXT")) return Type::text;
        if (take("BOOLEAN")) return Type::boolean;
        fail("expected INT, FLOAT, TEXT or BOOLEAN");
    }
    std::optional<Filter> filter(){
        if( !take("WHERE")) return {};
        auto column =name();
        Compare op;
        if(take("=")) op = Compare::equal;
         else if(take("!=") || take("<>")) op=Compare::unequal;
        else if (take("<=")) op = Compare::atMost;
        else if(take(">=")) op = Compare::atLeast;
         else if( take("<")) op =Compare::less;
        else if (take(">")) op=Compare::greater;
        else fail("expected a comparison operator");
        return Filter{std::move(column),op,literal()};
    }


    Select select() {
        std::vector<std::string> columns;
        if (!take("*")) {
            do { columns.push_back(name());} while (take(","));
        }
        expect("FROM");
         Select result{name(), std::move(columns) , filter(),{}, {}};
        if(take("ORDER"))  {
            expect("BY");
            auto column= name();
            const bool descending =  take("DESC");
            if (!descending) take("ASC");
            result.order = Order{std::move(column), descending};
        }
        if(take("LIMIT")) {
            const auto value = literal();
            const auto* number = std::get_if<std::int64_t>(&value);
            if(!number || *number < 0 || *number > 1000000) fail("LIMIT must be an integer from 0 to 1000000");
            result.limit=static_cast<std::size_t>(*number);
         }

        return result;
    }

    Statement command() {
         if( take("EXIT")) return Exit{};
        if( take("SELECT")) return select();
        if(take("USE")) return Use{name()};
        if(take("DESCRIBE")) return Describe{name()};
        if (take("SHOW")){
            if (take("DATABASES")) return Show{Listing::databases};
            expect("TABLES");

            return Show{Listing::tables};
        }
        if (take("DROP")) {expect("TABLE"); return DropTable{name()}; }
        if(take("DELETE")) {expect("FROM"); return Delete{name(),filter()}; }
        if (take("UPDATE")) {
            Update result{name(),{} , {}};
            expect("SET");
            do {
                auto column =name();
                expect("=");
                result.changes.emplace_back(std::move(column),literal());
            } while(take(","));
            result.filter = filter();
            return result;
        }
         if (take("CREATE")){
            if (take("DATABASE")) return CreateDatabase{name()};
             expect("TABLE");
            CreateTable result{name(), {}};
            expect("(");
            do { result.columns.push_back({name(), type()}); } while (take(","));
            expect(")");
            return result;
        }
        if(take("INSERT")) {
            expect("INTO");
            Insert result{name(), {}};
            expect("VALUES");
            do {
                expect("(");
                 Row row;
                do { row.push_back(literal()); } while (take(","));
                expect(")");
               result.rows.push_back(std::move(row));
            } while (take(","));
            return result;
        }
       fail("unknown SQL statement");
    }

    const std::vector<Token> tokens_;
    std::size_t position_{};
};

}

Statement parse(std::string_view sql) {
    return Parser(sql).statement();
}

}
