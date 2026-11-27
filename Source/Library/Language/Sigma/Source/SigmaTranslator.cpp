#include <KAI/Language/Rho/RhoTranslator.h>
#include <KAI/Language/Sigma/SigmaTranslator.h>

#include <algorithm>
#include <cctype>
#include <optional>
#include <utility>

KAI_BEGIN

namespace {

using Ast = SigmaAstNodeEnumType;
using Tok = SigmaTokenEnumType;
using NodePtr = SigmaAstNodePtr;

/// Lowers a checked Sigma AST to Rho source.
///
/// Every operator expression is parenthesised, so the result does not depend
/// on Rho's precedence rules (Rho parses `-1 + 5` as `-1`, for example), and
/// compound assignments are expanded because Rho's `+=` family is not
/// implemented at runtime.
//
/// A variadic template becomes one Rho function per pack length, `name__N`,
/// whose pack parameter `xs` is spelled out as `xs__0, ..., xs__N-1`.
/// Expansions, folds and `xs.size()` are written out for that length, and a
/// condition on a pack's length keeps only the branch it selects.
class RhoEmitter {
   public:
    explicit RhoEmitter(const SigmaChecker &checker)
        : checker_(checker), widened_(&checker.GetWidened()), variadics_(checker.GetVariadics()) {}

    /// For each line of the Rho that Program wrote, where it came from in the
    /// Sigma source (unknown for code from an earlier input).
    [[nodiscard]] const std::vector<SourceLocation> &GetOrigins() const { return origins_; }

    std::string Program(const NodePtr &root) {
        std::string out;
        // Instances of variadic templates defined by earlier session inputs.
        for (auto const &inst : checker_.GetVariadicInstances()) {
            const auto &top = root->GetChildren();
            if (std::find(top.begin(), top.end(), inst.fun) == top.end()) {
                // Its nodes belong to an earlier input's text, not this one.
                foreign_ = true;
                Instance(out, inst, 0);
                foreign_ = false;
            }
        }
        // Top-level functions are hoisted: the checker lets a call come before
        // its definition, and Rho binds a name only when the `fun` runs.
        const auto isFunction = [](const NodePtr &st) { return st->GetType() == Ast::Function; };
        for (auto const &st : root->GetChildren())
            if (isFunction(st)) Statement(out, st, 0);
        for (auto const &st : root->GetChildren())
            if (!isFunction(st)) Statement(out, st, 0);
        return out;
    }

   private:
    std::vector<SourceLocation> origins_;
    bool foreign_ = false;
    const SigmaChecker &checker_;
    const std::unordered_set<const SigmaAstNode *> *widened_;
    std::unordered_map<std::string, int> variadics_;  // name -> parameters before the pack
    std::unordered_map<std::string, int> packs_;      // pack parameter -> its length, in an instance

    bool Widened(const NodePtr &node) const { return widened_->contains(node.get()); }

    static std::string Mangle(const std::string &name, int arity) { return name + "__" + std::to_string(arity); }

    static bool IsVariadic(const NodePtr &fun) {
        const auto &ch = fun->GetChildren();
        return ch.size() > 3 && !ch[3]->GetChildren().empty() && ch[3]->GetChildren().back()->GetType() == Ast::Expand;
    }

    void Instance(std::string &out, const SigmaChecker::VariadicInstance &inst, int depth) {
        const auto &ch = inst.fun->GetChildren();
        std::string params;
        const auto &ps = ch[0]->GetChildren();
        for (size_t n = 0; n < ps.size(); ++n) {
            if (n + 1 == ps.size()) {
                for (int e = 0; e < inst.arity; ++e) params += (params.empty() ? "" : ", ") + Mangle(ps[n]->Text(), e);
                packs_[ps[n]->Text()] = inst.arity;
            } else {
                params += (params.empty() ? "" : ", ") + ps[n]->Text();
            }
        }
        auto outer = std::exchange(widened_, &inst.widened);
        Line(out, inst.fun, Indent(depth) + "fun " + Mangle(inst.fun->Text(), inst.arity) + "(" + params + ")");
        Block(out, ch[2], depth + 1);
        widened_ = outer;
        packs_.clear();
    }

    std::optional<bool> Static(const NodePtr &condition) const {
        return SigmaChecker::StaticCondition(condition, [this](const std::string &name) -> std::optional<int> {
            auto found = packs_.find(name);
            return found == packs_.end() ? std::nullopt : std::optional<int>(found->second);
        });
    }

    // Arguments or list elements, with `xs...` spelled out.
    std::string Items(const std::vector<NodePtr> &nodes, int *count = nullptr) {
        std::string items;
        int n = 0;
        for (auto const &a : nodes) {
            if (a->GetType() == Ast::Expand) {
                const std::string pack = a->GetChild(0)->Text();
                const int length = packs_.at(pack);
                for (int e = 0; e < length; ++e, ++n) items += (items.empty() ? "" : ", ") + Mangle(pack, e);
            } else {
                items += (items.empty() ? "" : ", ") + Expr(a);
                ++n;
            }
        }
        if (count) *count = n;
        return items;
    }

    // (xs op ...) is x0 op (x1 op (... op init)); (... op xs) is ((init op x0) op x1) ...
    std::string FoldOut(const NodePtr &node) {
        const auto &left = node->GetChild(0);
        const auto &right = node->GetChild(1);
        const bool fromRight = left->GetType() != Ast::None && packs_.contains(left->Text()) &&
                               left->GetType() == Ast::TokenType;
        const NodePtr &packNode = fromRight ? left : right;
        const NodePtr &init = fromRight ? right : left;
        const std::string pack = packNode->Text();
        const int length = packs_.at(pack);
        const std::string op = node->Text();
        std::vector<std::string> terms;
        for (int e = 0; e < length; ++e) terms.push_back(Mangle(pack, e));
        if (init->GetType() != Ast::None) {
            if (fromRight)
                terms.push_back(Expr(init));
            else
                terms.insert(terms.begin(), Expr(init));
        }
        if (terms.empty()) return node->GetToken().type == Tok::And ? "true" : "false";
        if (fromRight) {
            std::string acc = terms.back();
            for (size_t n = terms.size() - 1; n-- > 0;) acc = "(" + terms[n] + " " + op + " " + acc + ")";
            return acc;
        }
        std::string acc = terms.front();
        for (size_t n = 1; n < terms.size(); ++n) acc = "(" + acc + " " + op + " " + terms[n] + ")";
        return acc;
    }

    static std::string Indent(int depth) { return std::string(static_cast<size_t>(depth) * 4, ' '); }

    // Writes one line of Rho, noting the Sigma node it came from.
    void Line(std::string &out, const NodePtr &from, const std::string &text) {
        out += text + "\n";
        origins_.push_back(foreign_ ? SourceLocation{} : Origin(from));
    }

    // The source position of a node: its own token, or its first child's.
    static SourceLocation Origin(const NodePtr &node) {
        if (!node) return {};
        const auto &tok = node->GetToken();
        if (tok.lexer != nullptr) return {tok.lineNumber, tok.slice.Start};
        for (auto const &ch : node->GetChildren())
            if (auto where = Origin(ch); where.Known()) return where;
        return {};
    }

    void Block(std::string &out, const NodePtr &block, int depth) {
        for (auto const &st : block->GetChildren()) Statement(out, st, depth);
    }

    void If(std::string &out, const NodePtr &node, int depth, const std::string &prefix) {
        Line(out, node, Indent(depth) + prefix + "if " + Expr(node->GetChild(0)));
        Block(out, node->GetChild(1), depth + 1);
        if (node->GetChildren().size() < 3) return;
        const auto &other = node->GetChild(2);
        if (other->GetType() == Ast::If && Static(other->GetChild(0))) {
            Line(out, node, Indent(depth) + "else");
            Statement(out, other, depth + 1);
        } else if (other->GetType() == Ast::If) {
            If(out, other, depth, "else ");
        } else {
            Line(out, node, Indent(depth) + "else");
            Block(out, other, depth + 1);
        }
    }

    void Statement(std::string &out, const NodePtr &node, int depth) {
        const auto &ch = node->GetChildren();
        switch (node->GetType()) {
            case Ast::Function: {
                if (IsVariadic(node)) {
                    for (auto const &inst : checker_.GetVariadicInstances())
                        if (inst.fun == node) Instance(out, inst, depth);
                    return;
                }
                std::string params;
                for (auto const &p : ch[0]->GetChildren()) params += (params.empty() ? "" : ", ") + p->Text();
                Line(out, node, Indent(depth) + "fun " + node->Text() + "(" + params + ")");
                Block(out, ch[2], depth + 1);
                return;
            }
            case Ast::If:
                // Decided by a pack's length: keep only the branch it selects.
                if (auto taken = Static(ch[0])) {
                    if (*taken)
                        Block(out, ch[1], depth);
                    else if (ch.size() > 2)
                        Statement(out, ch[2], depth);
                    return;
                }
                If(out, node, depth, "");
                return;
            case Ast::While:
                Line(out, node, Indent(depth) + "while " + Expr(ch[0]));
                Block(out, ch[1], depth + 1);
                return;
            case Ast::DoWhile:
                Line(out, node, Indent(depth) + "do");
                Block(out, ch[0], depth + 1);
                Line(out, ch[1], Indent(depth) + "while " + Expr(ch[1]));
                return;
            case Ast::For:
                Line(out, node, Indent(depth) + "for " + Simple(ch[0]) + "; " + Optional(ch[1]) + "; " + Simple(ch[2]));
                Block(out, ch[3], depth + 1);
                return;
            case Ast::ForEach:
                Line(out, node, Indent(depth) + "for " + node->Text() + " in " + Expr(ch[0]));
                Block(out, ch[1], depth + 1);
                return;
            case Ast::Block: Block(out, node, depth); return;
            default: Line(out, node, Indent(depth) + Simple(node)); return;
        }
    }

    std::string Optional(const NodePtr &node) { return node->GetType() == Ast::None ? "" : Expr(node); }

    // A statement that fits on one line (also used in for-loop headers).
    std::string Simple(const NodePtr &node) {
        const auto &ch = node->GetChildren();
        switch (node->GetType()) {
            case Ast::None: return "";
            case Ast::Declaration: return node->Text() + " = " + Expr(ch[1]);
            case Ast::Assignment: {
                const auto op = node->GetToken().type;
                const std::string target = Raw(ch[0]);
                if (op == Tok::Assign) return target + " = " + Expr(ch[1]);
                std::string text = node->Text();  // "+=", "-=", ...
                text.pop_back();
                std::string value = "(" + target + " " + text + " " + Expr(ch[1]) + ")";
                if (Widened(node)) value = "(" + value + " + 0.0)";
                return target + " = " + value;
            }
            case Ast::Return: return ch.empty() ? "return" : "return " + Expr(ch[0]);
            case Ast::Break: return "break";
            case Ast::Continue: return "continue";
            case Ast::Assert: return "assert(" + Expr(ch[0]) + ")";
            case Ast::ExprStatement: return Expr(ch[0]);
            default: return Expr(node);
        }
    }

    std::string Expr(const NodePtr &node) {
        std::string text = Raw(node);
        return Widened(node) ? "(" + text + " + 0.0)" : text;
    }

    static std::string StringLiteral(const NodePtr &node) {
        const auto &tok = node->GetToken();
        const std::string text = tok.Text();
        const auto &line = tok.lexer->GetLine(tok.lineNumber);
        const bool single = tok.slice.Start > 0 && line[tok.slice.Start - 1] == '\'';
        if (!single) return "\"" + text + "\"";

        // Rho strings have no escapes, so pick the quote character that does
        // not occur in the text. The lexer has already rejected text that
        // needs both kinds.
        std::string value;
        for (size_t n = 0; n < text.size(); ++n) {
            if (text[n] == '\\' && n + 1 < text.size() && text[n + 1] == '\'') {
                value += '\'';
                ++n;
            } else {
                value += text[n];
            }
        }
        const char quote = value.find('"') != std::string::npos ? '\'' : '"';
        return quote + value + quote;
    }

    std::string Raw(const NodePtr &node) {
        const auto &ch = node->GetChildren();
        switch (node->GetType()) {
            case Ast::TokenType:
                if (node->GetToken().type == Tok::String) return StringLiteral(node);
                return node->Text();
            case Ast::PiBlock: return node->Text();
            case Ast::Binary: {
                std::string left = Expr(ch[0]);
                // Rho reads '&' after a call's ')' as the suspend operator
                // whatever the spacing, so `f(x) & m` needs the call wrapped.
                if (node->GetToken().type == Tok::BitAnd && ch[0]->GetType() == Ast::Call) left = "(" + left + ")";
                // Rho's && and || evaluate both sides; its ?: does not.
                if (node->GetToken().type == Tok::And)
                    return "(" + left + " ? " + Expr(ch[1]) + " : false)";
                if (node->GetToken().type == Tok::Or)
                    return "(" + left + " ? true : " + Expr(ch[1]) + ")";
                return "(" + left + " " + node->Text() + " " + Expr(ch[1]) + ")";
            }
            case Ast::Unary: return "(" + node->Text() + Expr(ch[0]) + ")";
            case Ast::Ternary:
                if (auto taken = Static(ch[0])) return Expr(*taken ? ch[1] : ch[2]);
                return "(" + Expr(ch[0]) + " ? " + Expr(ch[1]) + " : " + Expr(ch[2]) + ")";
            case Ast::Fold: return FoldOut(node);
            case Ast::Member: return Raw(ch[0]) + "." + node->Text();
            case Ast::Index: return Raw(ch[0]) + "[" + Expr(ch[1]) + "]";
            case Ast::Call: {
                // xs.size() is the pack's length, a constant in each instance.
                if (ch[0]->GetType() == Ast::Member && ch[0]->Text() == "size" &&
                    ch[0]->GetChild(0)->GetType() == Ast::TokenType && packs_.contains(ch[0]->GetChild(0)->Text()))
                    return std::to_string(packs_.at(ch[0]->GetChild(0)->Text()));
                int count = 0;
                const std::string args = Items(ch[1]->GetChildren(), &count);
                std::string callee = Raw(ch[0]);
                if (ch[0]->GetType() == Ast::TokenType)
                    if (auto v = variadics_.find(ch[0]->Text()); v != variadics_.end())
                        callee = Mangle(ch[0]->Text(), count - v->second);
                // A continuation operator stays glued to the ')', as Rho expects.
                return callee + "(" + args + ")" + (ch.size() > 2 ? ch[2]->Text() : std::string());
            }
            case Ast::List: return "[" + Items(ch) + "]";
            case Ast::Map: {
                std::string items;
                for (auto const &e : ch)
                    items += (items.empty() ? "" : ", ") + StringLiteral(e) + ": " + Expr(e->GetChild(0));
                return "{" + items + "}";
            }
            default: return "";
        }
    }
};

}  // namespace

bool SigmaTranslator::Compile(const char *text) {
    rho_.clear();
    origins_.clear();
    sigmaSource_.reset();
    errors_.clear();
    failed = false;
    error.clear();
    if (text == nullptr || text[0] == 0) return true;

    auto lex = std::make_shared<SigmaLexer>(text, *reg_);
    lex->Process();
    if (lex->failed) {
        errors_.push_back(lex->error);
        return false;
    }

    SigmaParser parser(*reg_);
    parser.Process(lex, Structure::Program);
    if (parser.failed) {
        errors_.push_back(parser.GetError());
        return false;
    }

    SigmaChecker checker(reg_);
    checker.SetSession(session_);
    checker.SetSource(lex);
    if (!checker.Check(parser.GetRoot())) {
        auto diagnostics = checker.GetDiagnostics();
        std::stable_sort(diagnostics.begin(), diagnostics.end(), [](auto const &a, auto const &b) {
            return a.line != b.line ? a.line < b.line : a.column < b.column;
        });
        for (auto const &d : diagnostics) errors_.push_back(d.ToString());
        return false;
    }

    RhoEmitter emitter(checker);
    rho_ = emitter.Program(parser.GetRoot());
    origins_ = emitter.GetOrigins();
    sigmaSource_ = std::make_shared<const std::string>(text);
    session_ = checker.GetGlobals();
    return true;
}

namespace {

std::vector<std::string> SplitLines(const std::string &text) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start <= text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(std::move(line));
        start = end + 1;
    }
    return lines;
}

bool IsWordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

// The token starting at `column` of `line`: a name or number, or one or two
// operator characters. Empty at a space, a bracket or past the end.
std::string TokenAt(const std::string &line, int column) {
    const int size = static_cast<int>(line.size());
    if (column < 0 || column >= size) return {};
    const char c = line[column];
    if (c == ' ' || c == '(' || c == ')') return {};
    int end = column + 1;
    if (IsWordChar(c)) {
        while (end < size && IsWordChar(line[end])) ++end;
    } else if (end < size && line[end] == '=') {
        ++end;  // ==, <=, >=, !=
    }
    return line.substr(column, end - column);
}

// Columns where `token` starts in `line`; a name only as a whole word.
std::vector<int> Occurrences(const std::string &line, const std::string &token) {
    std::vector<int> at;
    if (token.empty()) return at;
    const bool word = IsWordChar(token[0]);
    for (std::size_t n = line.find(token); n != std::string::npos; n = line.find(token, n + 1)) {
        const bool before = n == 0 || !IsWordChar(line[n - 1]);
        const bool after = n + token.size() >= line.size() || !IsWordChar(line[n + token.size()]);
        if (!word || (before && after)) at.push_back(static_cast<int>(n));
    }
    return at;
}

}  // namespace

SourceLocation SigmaTranslator::ToSigma(SourceLocation inRho) const {
    if (!inRho.Known() || inRho.line >= static_cast<int>(origins_.size())) return {};
    const SourceLocation origin = origins_[inRho.line];
    if (!origin.Known() || !sigmaSource_) return {};

    // The line is the Sigma statement's. For the column, take the token that
    // failed in the Rho line and find the same occurrence of it in the Sigma
    // line. Rho adds parentheses and renames pack elements, so when the two
    // lines do not agree, use the statement's own column.
    const auto rhoLines = SplitLines(rho_);
    const auto sigmaLines = SplitLines(*sigmaSource_);
    if (inRho.line >= static_cast<int>(rhoLines.size()) || origin.line >= static_cast<int>(sigmaLines.size()))
        return origin;
    const std::string token = TokenAt(rhoLines[inRho.line], inRho.column);
    const auto inRhoLine = Occurrences(rhoLines[inRho.line], token);
    const auto inSigmaLine = Occurrences(sigmaLines[origin.line], token);
    const auto found = std::find(inRhoLine.begin(), inRhoLine.end(), inRho.column);
    if (found != inRhoLine.end() && inRhoLine.size() == inSigmaLine.size())
        return {origin.line, inSigmaLine[found - inRhoLine.begin()]};
    return origin;
}

Pointer<Continuation> SigmaTranslator::Translate(const char *text, Structure st) {
    if (!Compile(text)) {
        std::string report;
        for (auto const &e : errors_) report += e + "\n";
        Fail(report);
        return Object();
    }
    if (rho_.empty()) return Object();

    // A Sigma input is always a sequence of statements, whatever structure
    // the caller guessed (the console guesses Expression for most lines).
    (void)st;
    RhoTranslator rho(*reg_);
    rho.trace = trace;
    // Runtime errors are reported at the Sigma line and column, not the Rho's.
    rho.SetPositionMap([this](SourceLocation where) { return ToSigma(where); }, sigmaSource_);
    auto cont = rho.Translate(rho_.c_str(), Structure::Program);
    if (rho.failed) {
        errors_.push_back("internal error: the generated Rho did not translate: " + rho.error);
        Fail(errors_.back());
        return Object();
    }
    return cont;
}

KAI_END
