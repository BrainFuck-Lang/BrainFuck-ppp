#include "bfppp.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

class Interpreter {
public:
    void execute(std::string_view code, const std::filesystem::path& base_dir = {}) {
        std::size_t pc = 0;

        while (pc < code.size() && code[pc] != '\0') {
            switch (code[pc]) {
                case '>':
                    ++pointer_;
                    if (pointer_ == tape_.size()) {
                        tape_.push_back(0);
                    }
                    break;
                case '<':
                    if (pointer_ == 0) {
                        tape_.push_front(0);
                    } else {
                        --pointer_;
                    }
                    break;
                case '+':
                    ++tape_[pointer_];
                    break;
                case '-':
                    --tape_[pointer_];
                    break;
                case '.':
                    std::cout.put(static_cast<char>(tape_[pointer_])).flush();
                    break;
                case ',':
                    tape_[pointer_] = static_cast<std::uint8_t>(std::cin.get());
                    break;
                case '[':
                    if (tape_[pointer_] == 0) {
                        pc = find_loop_end(code, pc);
                    }
                    break;
                case ']':
                    if (tape_[pointer_] != 0) {
                        pc = find_loop_start(code, pc);
                    }
                    break;
                case '#':
                    while (pc < code.size() && code[pc] != '\n' && code[pc] != '\0') {
                        ++pc;
                    }
                    break;
                case '@':
                    tape_[pointer_] = 0;
                    break;
                case '$':
                    std::cout << static_cast<unsigned int>(tape_[pointer_]) << std::flush;
                    break;
                case '%':
                    define_function(code, pc);
                    continue;
                case '?':
                    call_function(code, pc, base_dir);
                    continue;
                case '=':
                    ++pc;
                    if (pc < code.size() && code[pc] != '\0') {
                        tape_[pointer_] = static_cast<std::uint8_t>(code[pc]);
                    }
                    break;
                case '!':
                    import_file(code, pc, base_dir);
                    continue;
                case '"':
                    ++pc;
                    while (pc < code.size() && code[pc] != '\0' && code[pc] != '"') {
                        std::cout.put(code[pc]);
                        ++pc;
                    }
                    std::cout.flush();
                    break;
                default:
                    break;
            }
            ++pc;
        }
    }

private:
    static constexpr std::size_t initial_tape_size = 30000;

    std::deque<std::uint8_t> tape_ = std::deque<std::uint8_t>(initial_tape_size);
    std::size_t pointer_ = 0;
    std::vector<Function> functions_;

    static std::size_t find_loop_end(std::string_view code, std::size_t pc) {
        std::size_t depth = 1;
        while (++pc < code.size() && code[pc] != '\0') {
            if (code[pc] == '[') {
                ++depth;
            } else if (code[pc] == ']' && --depth == 0) {
                return pc;
            }
        }
        return pc;
    }

    static std::size_t find_loop_start(std::string_view code, std::size_t pc) {
        std::size_t depth = 1;
        while (pc > 0) {
            --pc;
            if (code[pc] == ']') {
                ++depth;
            } else if (code[pc] == '[' && --depth == 0) {
                return pc;
            }
        }
        return 0;
    }

    static std::string read_until(std::string_view code, std::size_t& pc,
                                  char delimiter) {
        const auto start = pc;
        while (pc < code.size() && code[pc] != '\0' && code[pc] != delimiter) {
            ++pc;
        }
        return std::string(code.substr(start, pc - start));
    }

    static std::string read_parenthesized(std::string_view code, std::size_t& pc) {
        if (pc >= code.size() || code[pc] != '(') {
            return {};
        }

        const auto start = ++pc;
        std::size_t depth = 1;
        while (pc < code.size() && code[pc] != '\0' && depth > 0) {
            if (code[pc] == '(') {
                ++depth;
            } else if (code[pc] == ')') {
                --depth;
            }
            if (depth > 0) {
                ++pc;
            }
        }

        const auto body = std::string(code.substr(start, pc - start));
        if (pc < code.size() && code[pc] == ')') {
            ++pc;
        }
        return body;
    }

    static std::vector<std::string> split_parameters(std::string_view text) {
        std::vector<std::string> result;
        std::size_t start = 0;
        while (start < text.size()) {
            while (start < text.size() &&
                   std::isspace(static_cast<unsigned char>(text[start]))) {
                ++start;
            }
            if (start == text.size()) {
                break;
            }

            const auto comma = text.find(',', start);
            const auto end = comma == std::string_view::npos ? text.size() : comma;
            std::string name;
            for (auto i = start; i < end; ++i) {
                if (!std::isspace(static_cast<unsigned char>(text[i]))) {
                    name.push_back(text[i]);
                }
            }
            result.push_back(std::move(name));
            start = end == text.size() ? end : end + 1;
        }
        return result;
    }

    static std::vector<std::string> split_arguments(std::string_view text) {
        std::vector<std::string> result;
        std::size_t start = 0;
        while (start < text.size()) {
            while (start < text.size() &&
                   std::isspace(static_cast<unsigned char>(text[start]))) {
                ++start;
            }
            if (start == text.size()) {
                break;
            }

            const auto comma = text.find(',', start);
            const auto end = comma == std::string_view::npos ? text.size() : comma;
            result.emplace_back(text.substr(start, end - start));
            start = end == text.size() ? end : end + 1;
        }
        return result;
    }

    void define_function(std::string_view code, std::size_t& pc) {
        ++pc;
        Function function;
        const auto name_start = pc;
        while (pc < code.size() && code[pc] != '\0' &&
               code[pc] != '{' && code[pc] != '(') {
            ++pc;
        }
        function.name = std::string(code.substr(name_start, pc - name_start));

        if (pc < code.size() && code[pc] == '{') {
            ++pc;
            function.params = read_until(code, pc, '}');
            if (pc < code.size() && code[pc] == '}') {
                ++pc;
            }
        }

        function.body = read_parenthesized(code, pc);
        functions_.push_back(std::move(function));
    }

    void call_function(std::string_view code, std::size_t& pc,
                       const std::filesystem::path& base_dir) {
        ++pc;
        const auto name = read_until(code, pc, '{');
        std::string args;
        if (pc < code.size() && code[pc] == '{') {
            ++pc;
            args = read_until(code, pc, '}');
            if (pc < code.size() && code[pc] == '}') {
                ++pc;
            }
        }

        const auto function = std::find_if(
            functions_.begin(), functions_.end(),
            [&name](const Function& candidate) { return candidate.name == name; });
        if (function == functions_.end() || function->body.empty()) {
            return;
        }

        const auto parameter_names = split_parameters(function->params);
        const auto argument_values = split_arguments(args);
        const auto body = function->body;
        std::string expanded;

        for (std::size_t i = 0; i < body.size();) {
            bool matched = false;
            for (std::size_t parameter = 0; parameter < parameter_names.size(); ++parameter) {
                const auto& parameter_name = parameter_names[parameter];
                if (!parameter_name.empty() &&
                    std::string_view(body).substr(i).starts_with(parameter_name)) {
                    if (parameter < argument_values.size()) {
                        expanded += argument_values[parameter];
                    }
                    i += parameter_name.size();
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                expanded.push_back(body[i++]);
            }
        }
        execute(expanded, base_dir);
    }

    void import_file(std::string_view code, std::size_t& pc,
                     const std::filesystem::path& base_dir) {
        ++pc;
        const auto start = pc;
        while (pc < code.size() && code[pc] != '\0' &&
               !std::isspace(static_cast<unsigned char>(code[pc]))) {
            ++pc;
        }
        const std::string filename(code.substr(start, pc - start));
        const std::filesystem::path requested_path(filename);
        const auto resolved_path =
            requested_path.is_absolute() || base_dir.empty()
                ? requested_path
                : base_dir / requested_path;

        std::vector<std::filesystem::path> candidates{resolved_path, requested_path};
        if (filename.find('.') == std::string::npos) {
            candidates.emplace_back(resolved_path.string() + ".bfppp");
            candidates.emplace_back(resolved_path.string() + ".bfpp");
        }

        for (const auto& candidate : candidates) {
            std::ifstream file(candidate, std::ios::binary);
            if (!file) {
                continue;
            }

            const std::string imported_code{
                std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
            if (file.bad()) {
                std::cerr << "Error reading imported file: " << candidate << '\n';
                return;
            }
            execute(imported_code, candidate.parent_path());
            return;
        }
        std::cerr << "Error opening imported file: " << filename << '\n';
    }
};

void bfppp_impl(const char* input, char* output) {
    if (output == nullptr) {
        std::cerr << "Output buffer is null\n";
        return;
    }
    output[0] = '\0';
    if (input == nullptr) {
        std::cerr << "Input code is null\n";
        return;
    }

    Interpreter interpreter;
    interpreter.execute(input);
}

} // namespace

void bfppp(const char* input, char* output) {
    bfppp_impl(input, output);
}

int main(int argc, char** argv) {
    const std::filesystem::path input_path =
        argc > 1 && argv[1] != nullptr && argv[1][0] != '\0'
            ? argv[1]
            : "program.bfppp";

    std::ifstream file(input_path, std::ios::binary);
    if (!file) {
        std::cerr << "Error opening file: " << input_path << '\n';
        return 1;
    }

    const std::string code{std::istreambuf_iterator<char>(file),
                           std::istreambuf_iterator<char>()};
    if (file.bad()) {
        std::cerr << "Error reading file: " << input_path << '\n';
        return 1;
    }

    Interpreter interpreter;
    interpreter.execute(code, input_path.parent_path());
    std::cout << '\n';
    return 0;
}
