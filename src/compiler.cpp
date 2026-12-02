// Single-pass translation from the pixel stream to C11. The language is a
// prefix-notation tree, so each construct maps directly onto its C counterpart.
#include "compiler.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>

#include "canvas.h"
#include "opcodes.h"
#include "runtime.h"

namespace pb {
namespace {

constexpr int kMaxDepth = 512;

class Compiler {
public:
    Compiler(const Image& image, const std::string& path, const SourceMap* map, const Loader& loader,
             bool module)
        : canvas_(image, path), path_(path), map_(map), loader_(loader), module_(module) {}

    Fragments run() {
        bool has_main = false;
        while (peek() != Op::Eof_) {
            const size_t start = at_;
            switch (peek()) {
                case Op::Main_:
                    take();
                    if (has_main) fail_at(start, "a program has only one main");
                    has_main = true;
                    start_of_main_ = start;
                    functions_ += line_directive(start) + "int main(void) {\n" + body(1) +
                                  "    return 0;\n}\n";
                    break;
                case Op::Func_: function(); break;
                case Op::Import_: {
                    take();
                    const std::string target = string_literal("the import path");
                    if (!loader_) fail_at(start, "import needs a loader");
                    Fragments module = loader_(path_, target);
                    includes_ += module.includes;
                    types_ += module.types;
                    prototypes_ += module.prototypes;
                    globals_ += module.globals;
                    functions_ += module.functions;
                    declared_.insert(module.declared.begin(), module.declared.end());
                    links_.insert(links_.end(), module.links.begin(), module.links.end());
                    break;
                }
                case Op::Inline_:
                case Op::Noreturn_: {
                    // Function specifiers come before func, in any order.
                    bool inlined = false, never_returns = false;
                    while (true) {
                        if (accept(Op::Inline_)) inlined = true;
                        else if (accept(Op::Noreturn_)) never_returns = true;
                        else break;
                    }
                    if (peek() != Op::Func_) fail_at(start, "inline and noreturn apply to func only");
                    function(inlined, never_returns);
                    break;
                }
                case Op::Extern_: external(); break;
                case Op::Struct_:
                case Op::Union_:
                case Op::Enum_:
                case Op::Typedef_: {
                    const std::string at = line_directive(start);
                    types_ += at + type_declaration(0);
                    break;
                }
                case Op::Var_:
                case Op::Let_:
                case Op::Static_:
                case Op::Alignas_:
                case Op::Attribute_:
                case Op::Threadlocal_:
                case Op::Constexpr_: {
                    const std::string at = line_directive(start);
                    file_scope_declaration_ = true;
                    globals_ += at + declaration() + ";\n";
                    file_scope_declaration_ = false;
                    break;
                }
                case Op::Directive_: {
                    // Raw C preprocessor text, passed through verbatim.
                    take();
                    types_ += string_literal("the directive text") + "\n";
                    break;
                }
                case Op::Static_assert_: {
                    take();
                    const std::string at = line_directive(start);
                    globals_ += at + static_assertion() + "\n";
                    break;
                }
                default: take(); fail_at(start, "expected a declaration, function or main");
            }
        }
        if (module_ && has_main) fail_at(start_of_main_, "an imported canvas may not have a main");
        if (!module_ && !has_main) fail_at(at_, "program has no main");
        for (const auto& [pixel, where] : uses_)
            if (!declared_.count(pixel))
                fail_at(where, "name " + spelling(pixel) +
                                   " is not an instruction and is never declared as a name");
        return Fragments{includes_, types_, prototypes_, globals_, functions_, links_, declared_, has_main};
    }

private:
    [[noreturn]] void fail_at(size_t index, const std::string& why) const {
        if (map_ && index < map_->lines.size())
            throw std::runtime_error(path_ + ":" + std::to_string(map_->lines[index]) + ": " + why);
        canvas_.fail(index, why);
    }

    std::string spelling(uint32_t pattern) const {
        if (map_) {
            const auto found = map_->names.find(pattern);
            if (found != map_->names.end()) return found->second;
        }
        return "#" + name_of(pattern).substr(2);
    }

    // Points the C compiler's messages at a source line, or else at a cell,
    // counting from one.
    std::string line_directive(size_t index) const {
        const size_t line = map_ && index < map_->lines.size() ? size_t(map_->lines[index]) : index + 1;
        return "#line " + std::to_string(line) + " " + c_string(path_) + "\n";
    }

    // The next significant token, with nops skipped.
    uint32_t look() {
        for (; at_ < canvas_.count(); ++at_) {
            const uint32_t token = canvas_.token(at_);
            if (token != kNop) return token;
        }
        fail_at(canvas_.count() - 1, "canvas ends without eof");
    }
    Op peek() { return Op(look()); }
    Op take() {
        const Op op = peek();
        ++at_;
        return op;
    }
    bool accept(Op op) {
        if (peek() != op) return false;
        ++at_;
        return true;
    }
    // Literal payloads are raw data: no nop skipping.
    uint32_t data() {
        if (at_ >= canvas_.count()) fail_at(canvas_.count() - 1, "literal runs off the canvas");
        return canvas_.data(at_++);
    }

    static std::string name_of(uint32_t pixel) {
        char buffer[12];
        std::snprintf(buffer, sizeof buffer, "c_%06X", pixel);
        return buffer;
    }
    std::string name() {
        const uint32_t pixel = look();
        if (const OpInfo* info = find_op(pixel))
            fail_at(at_, std::string("expected a name, found '") + info->mnemonic + "'");
        ++at_;
        return name_of(pixel);
    }
    std::string declare() {
        const uint32_t pixel = look();
        std::string result = name();
        declared_.insert(pixel);
        return result;
    }
    std::string use() {
        const uint32_t pixel = look();
        const size_t where = at_;
        std::string result = name();
        uses_.emplace(pixel, where);
        return result;
    }

    std::string bytes() {
        const uint32_t length = data();
        if (length > (canvas_.count() - at_) * 3) fail_at(at_ - 1, "literal runs off the canvas");
        std::string out;
        for (uint32_t i = 0; i < length; i += 3) {
            const uint32_t p = data();
            for (uint32_t j = 0; j < 3 && i + j < length; ++j) out += char((p >> (16 - 8 * j)) & 0xFF);
        }
        return out;
    }
    std::string string_literal(const char* what) {
        const size_t where = at_;
        if (take() != Op::Str_) fail_at(where, std::string("expected a string for ") + what);
        return bytes();
    }

    struct Depth {
        Depth(Compiler& c) : c_(c) {
            if (++c_.depth_ > kMaxDepth) c_.fail_at(c_.at_, "program is nested too deeply");
        }
        ~Depth() { --c_.depth_; }
        Compiler& c_;
    };

    // ---- types -----------------------------------------------------------

    // Builds a C declarator for `inner` having the type at the cursor.
    // `quals` are the qualifiers written before the type, applied to whatever
    // this declarator names: on a pointer they follow the '*', as in C.
    std::string typed(const std::string& inner, const std::string& quals = "") {
        const Depth guard(*this);
        const size_t where = (look(), at_);
        const Op op = take();
        const std::string& q = quals;
        const auto base = [&](const std::string& spelling) {
            if (q.find("restrict") != std::string::npos)
                fail_at(where, "restrict applies to pointers only");
            return q + spelling + (inner.empty() ? "" : " " + inner);
        };
        // Arrays and function pointers bind tighter than '*'.
        const std::string grouped = !inner.empty() && inner[0] == '*' ? "(" + inner + ")" : inner;
        switch (op) {
            case Op::Void_: return base("void");
            case Op::Bool_: return base("_Bool");
            case Op::Char_: return base("char");
            case Op::Schar_: return base("signed char");
            case Op::Uchar_: return base("unsigned char");
            case Op::Short_: return base("short");
            case Op::Ushort_: return base("unsigned short");
            case Op::Int_: return base("int");
            case Op::Uint_: return base("unsigned int");
            case Op::Long_: return base("long");
            case Op::Ulong_: return base("unsigned long");
            case Op::Llong_: return base("long long");
            case Op::Ullong_: return base("unsigned long long");
            case Op::Float_: return base("float");
            case Op::Double_: return base("double");
            case Op::Ldouble_: return base("long double");
            case Op::Structt_: return base("struct " + use());
            case Op::Uniont_: return base("union " + use());
            case Op::Enumt_: return base("enum " + use());
            case Op::Named_: return base(use());
            case Op::Valist_: return base("va_list");
            // auto infers a declaration's type from its initializer (C23), so the
            // declaration must be let, at block scope.
            case Op::Complex_: return base("double _Complex");
            case Op::Jmpbuf_: return base("jmp_buf");
            case Op::Thrdt_: return base("thrd_t");
            // Fixed-width integer types from <stdint.h>.
            case Op::I8t_: return base("int8_t");
            case Op::I16t_: return base("int16_t");
            case Op::I32t_: return base("int32_t");
            case Op::I64t_: return base("int64_t");
            case Op::U8t_: return base("uint8_t");
            case Op::U16t_: return base("uint16_t");
            case Op::U32t_: return base("uint32_t");
            case Op::U64t_: return base("uint64_t");
            // bitint N and ubitint N: C23 _BitInt(N) and unsigned _BitInt(N).
            case Op::Bitint_: return base("_BitInt(" + expression() + ")");
            case Op::Ubitint_: return base("unsigned _BitInt(" + expression() + ")");
            case Op::Mtxt_: return base("mtx_t");
            case Op::Cndt_: return base("cnd_t");
            case Op::Auto_:
                if (file_scope_declaration_) fail_at(where, "auto is only valid for a let at block scope");
                return base("auto");
            case Op::Typeof_: {
                // typeof EXPR names the type of an expression, C23.
                const std::string of = expression();
                return base("typeof(" + of + ")");
            }
            case Op::Const_: return typed(inner, q + "const ");
            case Op::Volatile_: return typed(inner, q + "volatile ");
            case Op::Restrict_: return typed(inner, q + "restrict ");
            case Op::Atomic_: return typed(inner, q + "_Atomic ");
            case Op::Ptr_: return typed("*" + q + inner);
            case Op::Array_: {
                const std::string extent = accept(Op::None_) ? "" : expression();
                return typed(grouped + "[" + extent + "]", q);
            }
            case Op::Fnptr_: {
                const std::string result_inner = "(*" + q + inner + ")";
                // The return type precedes the parameters in the stream but
                // wraps them in C, so parse it into a placeholder first.
                const std::string result = typed("\x01");
                std::string params;
                while (!accept(Op::End_)) params += (params.empty() ? "" : ", ") + typed("");
                std::string out = result;
                out.replace(out.find('\x01'), 1,
                            result_inner + "(" + (params.empty() ? "void" : params) + ")");
                return out;
            }
            default: fail_at(where, "expected a type");
        }
    }

    // ---- declarations ----------------------------------------------------

    // static_assert EXPR "message", checked by the C compiler at build time.
    std::string static_assertion() {
        const std::string condition = expression();
        const size_t where = (look(), at_);
        if (take() != Op::Str_) fail_at(where, "static_assert needs a message string");
        return "_Static_assert(" + condition + ", " + c_string(bytes()) + ");";
    }

    // [alignas N] [static] (var | let) TYPE NAME [INIT]
    std::string declaration() {
        // attribute "NAME" writes a C23 attribute before the declaration.
        const std::string attribute = accept(Op::Attribute_) ? "[[" + string_literal("the attribute name") + "]] " : "";
        const std::string aligned = accept(Op::Alignas_) ? "_Alignas(" + expression() + ") " : "";
        const std::string thread_storage = accept(Op::Threadlocal_) ? "_Thread_local " : "";
        const std::string storage = accept(Op::Static_) ? "static " : "";
        const std::string constant = accept(Op::Constexpr_) ? "constexpr " : "";
        const std::string prefix = attribute + aligned + thread_storage + storage + constant;
        const size_t where = (look(), at_);
        const Op op = take();
        if (op != Op::Var_ && op != Op::Let_) fail_at(where, "static and constexpr must precede var or let");
        // Reserve the name's place: the type comes first in the stream.
        std::string type = typed("\x01");
        type.replace(type.find('\x01'), 1, declare());
        // Atomic scalars take no braces in Clang, so they are zeroed by plain 0.
        const bool atomic = type.find("_Atomic") != std::string::npos;
        // An array whose extent names a variable is a variable-length array,
        // which C does not allow to be initialized.
        bool variable_length = false;
        for (size_t open = type.find('['); open != std::string::npos; open = type.find('[', open + 1)) {
            const size_t close = type.find(']', open);
            if (close != std::string::npos && type.substr(open, close - open).find("c_") != std::string::npos)
                variable_length = true;
        }
        if (variable_length && op == Op::Var_) return prefix + type;
        const std::string zero = atomic ? "0" : "{0}";
        return prefix + type + " = " + (op == Op::Let_ ? initializer() : zero);
    }

    std::string initializer() {
        const Depth guard(*this);
        if (!accept(Op::List_)) return expression();
        std::string out;
        while (!accept(Op::End_)) {
            std::string item;
            if (accept(Op::Dot_)) {
                const std::string field = use();
                item = "." + field + " = " + initializer();
            } else if (accept(Op::At_)) {
                const std::string index = expression();
                item = "[" + index + "] = " + initializer();
            } else {
                item = initializer();
            }
            out += (out.empty() ? "" : ", ") + item;
        }
        return "{" + (out.empty() ? std::string("0") : out) + "}";
    }

    std::string type_declaration(int indent) {
        const std::string pad(size_t(indent) * 4, ' ');
        const Op op = take();
        if (op == Op::Typedef_) {
            std::string type = typed("\x01");
            type.replace(type.find('\x01'), 1, declare());
            return pad + "typedef " + type + ";\n";
        }
        const std::string tag = declare();
        if (op == Op::Enum_) {
            std::string out = pad + "enum " + tag + " {\n";
            while (!accept(Op::End_)) {
                out += pad + "    " + declare();
                if (accept(Op::Set_)) out += " = " + expression();
                out += ",\n";
            }
            return out + pad + "};\n";
        }
        const std::string kind = op == Op::Struct_ ? "struct " : "union ";
        std::string out = pad + kind + tag + " {\n";
        while (!accept(Op::End_)) {
            const size_t where = (look(), at_);
            if (!accept(Op::Field_)) fail_at(where, "expected field or end");
            out += line_directive(where);
            std::string type = typed("\x01");
            type.replace(type.find('\x01'), 1, declare());
            // field TYPE NAME [bits WIDTH]: a bit-field of WIDTH bits.
            if (accept(Op::Bits_)) type += " : " + expression();
            out += pad + "    " + type + ";\n";
        }
        return out + pad + "};\n";
    }

    // inline gives static inline linkage, so no external definition is needed;
    // noreturn is C11 _Noreturn.
    void function(bool inlined = false, bool never_returns = false) {
        const std::string at = line_directive((look(), at_));
        take();
        const std::string specifiers = (inlined ? "static inline " : "") + std::string(never_returns ? "_Noreturn " : "");
        std::string signature = typed("\x01");
        const std::string id = declare();
        std::string params;
        std::string last;
        bool variadic = false;
        while (accept(Op::Param_)) {
            std::string type = typed("\x01");
            last = declare();
            type.replace(type.find('\x01'), 1, last);
            params += (params.empty() ? "" : ", ") + type;
        }
        // vararg ends the named parameters: the function then takes "...".
        if (accept(Op::Vararg_)) {
            if (params.empty()) fail_at(at_ - 1, "a variadic function needs a named parameter before vararg");
            variadic = true;
            params += ", ...";
        }
        signature.replace(signature.find('\x01'), 1,
                          id + "(" + (params.empty() ? "void" : params) + ")");
        signature = specifiers + signature;
        prototypes_ += at + signature + ";\n";
        variadic_last_ = variadic ? last : "";
        const std::string text = body(1);
        variadic_last_.clear();
        functions_ += at + signature + " {\n" + text + "}\n";
    }

    // extern "header" rettype name "symbol" type* end
    void external() {
        take();
        const size_t where = at_;
        const std::string header = string_literal("the header");
        static const std::regex safe_header("[A-Za-z0-9_][A-Za-z0-9_./-]*\\.[ch]");
        if (!std::regex_match(header, safe_header) || header.find("..") != std::string::npos)
            fail_at(where, "header must be a .h name or a relative .c path");
        std::string result = typed("\x01");
        const std::string alias = declare();
        const std::string symbol = string_literal("the C symbol");
        static const std::regex identifier("[A-Za-z_][A-Za-z0-9_]*");
        if (!std::regex_match(symbol, identifier)) fail_at(where, "C symbol must be an identifier");
        std::string params;
        while (!accept(Op::End_)) {
            if (accept(Op::Vararg_)) {
                params += (params.empty() ? "" : ", ") + std::string("...");
                continue;
            }
            params += (params.empty() ? "" : ", ") + typed("");
        }
        if (header.back() == 'c') {
            result.replace(result.find('\x01'), 1,
                           symbol + "(" + (params.empty() ? "void" : params) + ")");
            types_ += result + ";\n";
            if (std::find(links_.begin(), links_.end(), header) == links_.end())
                links_.push_back(header);
        } else {
            includes_ += "#include <" + header + ">\n";
        }
        types_ += "#define " + alias + " " + symbol + "\n";
    }

    // ---- statements ------------------------------------------------------

    // Statements up to and including the closing end.
    std::string body(int indent) {
        std::string out;
        while (!accept(Op::End_)) out += statement(indent);
        return out;
    }

    std::string optional_expression() { return accept(Op::None_) ? "" : expression(); }

    std::string statement(int indent) {
        const Depth guard(*this);
        const std::string at = line_directive((look(), at_));
        return at + bare_statement(indent);
    }

    std::string bare_statement(int indent) {
        const std::string pad(size_t(indent) * 4, ' ');
        const auto line = [&](const std::string& text) { return pad + text + "\n"; };
        switch (peek()) {
            case Op::Var_:
            case Op::Let_:
            case Op::Alignas_:
            case Op::Attribute_:
            case Op::Threadlocal_:
            case Op::Constexpr_:
            case Op::Static_: return line(declaration() + ";");
            case Op::Static_assert_: take(); return line(static_assertion());
            case Op::Directive_: take(); return string_literal("the directive text") + "\n";
            case Op::Vastart_: {
                take();
                if (variadic_last_.empty()) fail_at((look(), at_), "vastart is only valid in a variadic function");
                return line("va_start(" + use() + ", " + variadic_last_ + ");");
            }
            case Op::Vaend_: take(); return line("va_end(" + use() + ");");
            case Op::Struct_:
            case Op::Union_:
            case Op::Enum_:
            case Op::Typedef_: return type_declaration(indent);
            case Op::If_: {
                take();
                std::string out = line("if (" + expression() + ") {");
                while (peek() != Op::End_ && peek() != Op::Else_) out += statement(indent + 1);
                if (accept(Op::Else_)) {
                    out += line("} else {");
                    out += body(indent + 1);
                } else {
                    take();
                }
                return out + line("}");
            }
            case Op::While_: {
                take();
                const std::string head = line("while (" + expression() + ") {");
                const std::string inner = body(indent + 1);
                return head + inner + line("}");
            }
            case Op::Do_: {
                take();
                const std::string inner = body(indent + 1);
                return line("do {") + inner + line("} while (" + expression() + ");");
            }
            case Op::For_: {
                take();
                std::string init;
                if (!accept(Op::None_)) {
                    const Op next = peek();
                    init = next == Op::Var_ || next == Op::Let_ || next == Op::Static_ ? declaration()
                                                                                       : expression();
                }
                const std::string condition = optional_expression();
                const std::string step = optional_expression();
                const std::string head = line("for (" + init + "; " + condition + "; " + step + ") {");
                const std::string inner = body(indent + 1);
                return head + inner + line("}");
            }
            case Op::Switch_: {
                take();
                const std::string head = line("switch (" + expression() + ") {");
                const std::string inner = body(indent + 1);
                return head + inner + line("}");
            }
            case Op::Block_: {
                take();
                const std::string inner = body(indent + 1);
                return line("{") + inner + line("}");
            }
            case Op::Case_: take(); return line("case " + expression() + ":;");
            case Op::Default_: take(); return line("default:;");
            case Op::Break_: take(); return line("break;");
            case Op::Continue_: take(); return line("continue;");
            case Op::Return_: {
                take();
                const std::string value = optional_expression();
                return line(value.empty() ? "return;" : "return " + value + ";");
            }
            case Op::Goto_: take(); return line("goto " + use() + ";");
            case Op::Label_: take(); return line(declare() + ":;");
            case Op::Exit_: take(); return line("exit(" + expression() + ");");
            case Op::Print_: take(); return line("PB_PRINT(" + expression() + ");");
            case Op::Println_: {
                take();
                if (accept(Op::None_)) return line("putchar('\\n');");
                return line("PB_PRINT(" + expression() + "); putchar('\\n');");
            }
            default: return line(expression() + ";");
        }
    }

    // ---- expressions -----------------------------------------------------

    std::string expression() {
        const Depth guard(*this);
        const uint32_t pixel = look();
        if (!find_op(pixel)) return use();
        const size_t where = at_;
        const Op op = take();
        if (const char* symbol = binary_symbol(op)) {
            const std::string left = expression();
            const std::string right = expression();
            return "(" + left + " " + symbol + " " + right + ")";
        }
        const auto prefix = [&](const char* symbol) { return "(" + std::string(symbol) + expression() + ")"; };
        switch (op) {
            case Op::Neg_: return prefix("- ");
            case Op::Pos_: return prefix("+ ");
            case Op::Not_: return prefix("!");
            case Op::Bnot_: return prefix("~");
            case Op::Addr_: return prefix("& ");
            case Op::Deref_: return prefix("*");
            case Op::Preinc_: return prefix("++");
            case Op::Predec_: return prefix("--");
            case Op::Postinc_: return "(" + expression() + "++)";
            case Op::Postdec_: return "(" + expression() + "--)";
            case Op::Set_: {
                const std::string target = expression();
                return "(" + target + " = " + expression() + ")";
            }
            case Op::Opset_: {
                const size_t at = (look(), at_);
                const Op inner = take();
                const char* symbol = binary_symbol(inner);
                static const std::set<Op> compound{Op::Add_,  Op::Sub_, Op::Mul_,  Op::Div_,
                                                   Op::Mod_,  Op::Shl_, Op::Shr_,  Op::Band_,
                                                   Op::Bor_,  Op::Bxor_};
                if (!compound.count(inner)) fail_at(at, "opset needs an arithmetic or bitwise operator");
                const std::string target = expression();
                return "(" + target + " " + symbol + "= " + expression() + ")";
            }
            case Op::Cond_: {
                const std::string c = expression();
                const std::string a = expression();
                return "(" + c + " ? " + a + " : " + expression() + ")";
            }
            case Op::Index_: {
                const std::string base = expression();
                return "(" + base + "[" + expression() + "])";
            }
            case Op::Member_: {
                const std::string field = use();
                return "(" + expression() + "." + field + ")";
            }
            case Op::Arrow_: {
                const std::string field = use();
                return "(" + expression() + "->" + field + ")";
            }
            case Op::Cast_: {
                const std::string type = typed("");
                return "((" + type + ")" + expression() + ")";
            }
            case Op::Sizeof_: return "(sizeof(" + typed("") + "))";
            case Op::Alignof_: return "(_Alignof(" + typed("") + "))";
            case Op::Vaarg_: {
                const std::string list = use();
                return "va_arg(" + list + ", " + typed("") + ")";
            }
            case Op::Generic_: {
                // generic CONTROL (TYPE RESULT)* [default RESULT] end
                const std::string control = expression();
                std::string pairs, fallback;
                while (!accept(Op::End_)) {
                    if (accept(Op::Default_)) {
                        fallback = expression();
                        continue;
                    }
                    const std::string type = typed("");
                    pairs += type + ": " + expression() + ", ";
                }
                if (fallback.empty()) fail_at((look(), at_), "generic needs a default result");
                return "_Generic(" + control + ", " + pairs + "default: " + fallback + ")";
            }
            case Op::Compound_: {
                // A type, then a braced list: (T){ ... }
                const std::string type = typed("");
                const size_t where = (look(), at_);
                if (peek() != Op::List_) fail_at(where, "compound literal needs a list");
                return "((" + type + ")" + initializer() + ")";
            }
            case Op::Sizeofe_: return "(sizeof " + expression() + ")";
            case Op::Call_:
            case Op::Callp_: {
                const std::string callee = op == Op::Call_ ? use() : "(" + expression() + ")";
                std::string args;
                while (!accept(Op::End_)) {
                    const std::string arg = expression();
                    args += (args.empty() ? "" : ", ") + arg;
                }
                return callee + "(" + args + ")";
            }
            case Op::Lit_: return std::to_string(data());
            case Op::Chr_: {
                const uint32_t v = data();
                if (v > 255) fail_at(at_ - 1, "character literal out of range");
                return "((char)" + std::to_string(v) + ")";
            }
            case Op::Str_: return c_string(bytes());
            // wstr "text": a wide string literal, L"text" in C.
            case Op::Wstr_: return "L" + c_string(string_literal("the wide string"));
            case Op::Num_: {
                const std::string text = bytes();
                static const std::regex numeric(
                    "((0[xX][0-9a-fA-F]+|0[bB][01]+|[0-9]+)([uU]?(l|L|ll|LL)?|(l|L|ll|LL)[uU])|"
                    "(([0-9]+\\.[0-9]*|\\.[0-9]+)([eE][+-]?[0-9]+)?|[0-9]+[eE][+-]?[0-9]+|"
                    "0[xX]([0-9a-fA-F]+\\.?[0-9a-fA-F]*|\\.[0-9a-fA-F]+)[pP][+-]?[0-9]+)[fFlL]?)");
                if (text.size() > 128 || !std::regex_match(text, numeric))
                    fail_at(where, "invalid numeric literal");
                return "(" + text + ")";
            }
            case Op::True_: return "((_Bool)1)";
            case Op::False_: return "((_Bool)0)";
            case Op::Null_: return "((void *)0)";
            case Op::Nullptr_: return "nullptr";
            case Op::Comma_: {
                const std::string left = expression();
                return "(" + left + ", " + expression() + ")";
            }
            case Op::Readint_: return "pb_read_int()";
            case Op::Readnum_: return "pb_read_num()";
            case Op::Readchar_: return "getchar()";
            case Op::Ateof_: return "pb_at_eof()";
            default:
                fail_at(where, std::string("'") + find_op(pixel)->mnemonic +
                                   "' cannot appear in an expression");
        }
    }

    static const char* binary_symbol(Op op) {
        static const std::map<Op, const char*> table{
            {Op::Add_, "+"},  {Op::Sub_, "-"},  {Op::Mul_, "*"},   {Op::Div_, "/"},
            {Op::Mod_, "%"},  {Op::Shl_, "<<"}, {Op::Shr_, ">>"},  {Op::Band_, "&"},
            {Op::Bor_, "|"},  {Op::Bxor_, "^"}, {Op::Eq_, "=="},   {Op::Ne_, "!="},
            {Op::Lt_, "<"},   {Op::Gt_, ">"},   {Op::Le_, "<="},   {Op::Ge_, ">="},
            {Op::Land_, "&&"}, {Op::Lor_, "||"}};
        const auto it = table.find(op);
        return it == table.end() ? nullptr : it->second;
    }

    static std::string c_string(const std::string& data) {
        std::string out = "\"";
        for (unsigned char c : data) {
            // Escaping '?' keeps trigraphs inert.
            if (c < 32 || c >= 127 || c == '"' || c == '\\' || c == '?') {
                char buffer[5];
                std::snprintf(buffer, sizeof buffer, "\\%03o", c);
                out += buffer;
            } else {
                out += char(c);
            }
        }
        return out + "\"";
    }

    const Canvas canvas_;
    const std::string path_;
    const SourceMap* map_;
    size_t at_ = 0;
    int depth_ = 0;
    std::string includes_, types_, prototypes_, globals_, functions_;
    std::vector<std::string> links_;
    std::set<uint32_t> declared_;
    const Loader loader_;
    const bool module_;
    size_t start_of_main_ = 0;
    bool file_scope_declaration_ = false;  // a top-level declaration is being written
    std::string variadic_last_;  // the last named parameter of the variadic function being built
    std::map<uint32_t, size_t> uses_;
};

}  // namespace

Program compile(const Image& image, const std::string& path, const SourceMap* map, const Loader& loader) {
    const Fragments parts = Compiler(image, path, map, loader, false).run();
    Program program;
    program.c_source = std::string(kRuntime) + parts.includes + parts.types + parts.prototypes +
                       parts.globals + parts.functions;
    program.link_sources = parts.links;
    return program;
}

Fragments compile_module(const Image& image, const std::string& path, const SourceMap* map,
                         const Loader& loader) {
    return Compiler(image, path, map, loader, true).run();
}

std::string translate_diagnostics(const std::string& output, const std::string& path, size_t cells_wide,
                                  const SourceMap* map) {
    static const std::regex location("^([0-9]+):(?:[0-9]+:)? (?:fatal )?error: (.*)$");
    static const std::regex name("\\bc_([0-9A-F]{6})\\b");
    std::istringstream lines(output);
    std::string line, result;
    std::set<std::string> reported;  // a macro can repeat one mistake
    while (std::getline(lines, line)) {
        std::smatch found;
        if (line.compare(0, path.size() + 1, path + ":") != 0) continue;
        const std::string rest = line.substr(path.size() + 1);
        if (!std::regex_match(rest, found, location)) continue;
        std::string message = found[2], translated;
        // The C compiler's option names mean nothing here.
        if (const size_t option = message.rfind(" [-W"); option != std::string::npos) message.erase(option);
        auto from = message.cbegin();
        for (std::sregex_iterator it(message.begin(), message.end(), name), end; it != end; ++it) {
            const uint32_t pattern = uint32_t(std::stoul((*it)[1], nullptr, 16));
            std::string spelt = "#" + (*it)[1].str();
            if (map && map->names.count(pattern)) spelt = map->names.at(pattern);
            translated.append(from, message.cbegin() + it->position()).append(spelt);
            from = message.cbegin() + it->position() + it->length();
        }
        translated.append(from, message.cend());
        const size_t number = std::stoul(found[1]);
        const std::string where =
            map ? ":" + std::to_string(number)
                : ": cell (" + std::to_string((number - 1) % cells_wide) + "," +
                      std::to_string((number - 1) / cells_wide) + ")";
        const std::string report = path + where + ": " + translated + "\n";
        if (reported.insert(report).second) result += report;
    }
    return result;
}

}  // namespace pb
