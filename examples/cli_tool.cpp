#include "core/tool_registry.hpp"
#include "core/tool_executor.hpp"
#include "tools/builtin_tools.hpp"
#include "utils/encoding.hpp"
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

using namespace toolchains;

namespace {

#ifdef _WIN32
std::string wide_to_utf8(const wchar_t* input) {
    if (!input) {
        return {};
    }

    int size = WideCharToMultiByte(CP_UTF8, 0, input, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) {
        return {};
    }

    std::string output(size - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, input, -1, output.data(), size, nullptr, nullptr);
    return output;
}

void configure_utf8_console() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
}

std::string utf16_bytes_to_utf8(const std::string& text, bool little_endian) {
    if (text.empty()) {
        return {};
    }

    size_t offset = 0;
    if (text.size() >= 2) {
        const unsigned char b0 = static_cast<unsigned char>(text[0]);
        const unsigned char b1 = static_cast<unsigned char>(text[1]);
        if ((little_endian && b0 == 0xFF && b1 == 0xFE) ||
            (!little_endian && b0 == 0xFE && b1 == 0xFF)) {
            offset = 2;
        }
    }

    std::wstring wide;
    wide.reserve((text.size() - offset) / 2);
    for (size_t i = offset; i + 1 < text.size(); i += 2) {
        const unsigned char first = static_cast<unsigned char>(text[i]);
        const unsigned char second = static_cast<unsigned char>(text[i + 1]);
        const wchar_t code_unit = little_endian
            ? static_cast<wchar_t>(first | (second << 8))
            : static_cast<wchar_t>((first << 8) | second);
        wide.push_back(code_unit);
    }

    return encoding::wide_to_utf8(wide);
}

bool looks_like_utf16le(const std::string& text) {
    if (text.size() < 4 || (text.size() % 2) != 0) {
        return false;
    }

    size_t zero_high_bytes = 0;
    size_t samples = 0;
    for (size_t i = 1; i < text.size(); i += 2) {
        if (text[i] == '\0') {
            ++zero_high_bytes;
        }
        ++samples;
    }

    return samples > 0 && zero_high_bytes * 2 >= samples;
}

std::string normalize_stdin_text(std::string text) {
    if (text.size() >= 3 &&
        static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3);
    }

    if (text.size() >= 2) {
        const unsigned char b0 = static_cast<unsigned char>(text[0]);
        const unsigned char b1 = static_cast<unsigned char>(text[1]);
        if (b0 == 0xFF && b1 == 0xFE) {
            return utf16_bytes_to_utf8(text, true);
        }
        if (b0 == 0xFE && b1 == 0xFF) {
            return utf16_bytes_to_utf8(text, false);
        }
    }

    if (looks_like_utf16le(text)) {
        return utf16_bytes_to_utf8(text, true);
    }

    if (encoding::is_valid_utf8(text)) {
        return text;
    }

    const std::string ansi_as_utf8 = encoding::ansi_to_utf8(text);
    if (!ansi_as_utf8.empty() && encoding::is_valid_utf8(ansi_as_utf8)) {
        return ansi_as_utf8;
    }

    return text;
}
#endif

bool starts_with(const std::string& value, const std::string& prefix) {
    return value.rfind(prefix, 0) == 0;
}

std::string read_text_file_utf8(const std::string& utf8_path) {
    std::ifstream file(encoding::utf8_to_path(utf8_path), std::ios::binary);
    if (!file) {
        throw std::runtime_error("无法打开文件: " + utf8_path);
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

std::vector<uint8_t> read_binary_file(const std::string& utf8_path) {
    std::ifstream file(encoding::utf8_to_path(utf8_path), std::ios::binary);
    if (!file) {
        throw std::runtime_error("无法打开文件: " + utf8_path);
    }

    file.seekg(0, std::ios::end);
    std::streamoff size = file.tellg();
    file.seekg(0, std::ios::beg);

    if (size < 0) {
        throw std::runtime_error("无法获取文件大小: " + utf8_path);
    }

    std::vector<uint8_t> data(static_cast<size_t>(size));
    if (!data.empty()) {
        file.read(reinterpret_cast<char*>(data.data()), size);
    }
    return data;
}

std::string to_hex(const std::vector<uint8_t>& data) {
    static const char* digits = "0123456789abcdef";
    std::string output;
    output.reserve(data.size() * 2);
    for (uint8_t byte : data) {
        output.push_back(digits[(byte >> 4) & 0x0F]);
        output.push_back(digits[byte & 0x0F]);
    }
    return output;
}

std::string encode_base64(const std::vector<uint8_t>& data) {
    static const char* table =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string output;
    output.reserve(((data.size() + 2) / 3) * 4);

    for (size_t i = 0; i < data.size(); i += 3) {
        uint32_t chunk = static_cast<uint32_t>(data[i]) << 16;
        if (i + 1 < data.size()) {
            chunk |= static_cast<uint32_t>(data[i + 1]) << 8;
        }
        if (i + 2 < data.size()) {
            chunk |= static_cast<uint32_t>(data[i + 2]);
        }

        output.push_back(table[(chunk >> 18) & 0x3F]);
        output.push_back(table[(chunk >> 12) & 0x3F]);
        output.push_back(i + 1 < data.size() ? table[(chunk >> 6) & 0x3F] : '=');
        output.push_back(i + 2 < data.size() ? table[chunk & 0x3F] : '=');
    }

    return output;
}

std::vector<uint8_t> decode_base64(const std::string& text) {
    auto decode_char = [](unsigned char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };

    std::vector<uint8_t> output;
    int value = 0;
    int bits = -8;
    for (unsigned char c : text) {
        if (std::isspace(c)) {
            continue;
        }
        if (c == '=') {
            break;
        }

        int decoded = decode_char(c);
        if (decoded < 0) {
            throw std::runtime_error("invalid base64 data in stdin payload");
        }

        value = (value << 6) | decoded;
        bits += 6;
        if (bits >= 0) {
            output.push_back(static_cast<uint8_t>((value >> bits) & 0xFF));
            bits -= 8;
        }
    }

    return output;
}

std::string read_stream_all_raw(std::istream& stream) {
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

std::string read_stdin_all() {
    std::string text = read_stream_all_raw(std::cin);
#ifdef _WIN32
    return normalize_stdin_text(text);
#else
    return text;
#endif
}

void merge_json_object(json& target, const json& source) {
    if (!source.is_object()) {
        throw std::runtime_error("输入 JSON 必须是 object");
    }

    for (auto it = source.begin(); it != source.end(); ++it) {
        target[it.key()] = it.value();
    }
}

json load_parameter_source(const std::string& source) {
    if (starts_with(source, "text:") || starts_with(source, "utf8:")) {
        return read_text_file_utf8(source.substr(source.find(':') + 1));
    }

    if (starts_with(source, "json:")) {
        return json::parse(read_text_file_utf8(source.substr(source.find(':') + 1)));
    }

    if (starts_with(source, "hex:")) {
        return to_hex(read_binary_file(source.substr(source.find(':') + 1)));
    }

    if (starts_with(source, "base64:")) {
        return encode_base64(read_binary_file(source.substr(source.find(':') + 1)));
    }

    return read_text_file_utf8(source);
}

json parse_parameter_value(const std::string& value) {
    if (starts_with(value, "@@")) {
        return value.substr(1);
    }

    if (!value.empty() && value[0] == '@') {
        return load_parameter_source(value.substr(1));
    }

    try {
        return json::parse(value);
    } catch (...) {
        return value;
    }
}

int print_usage(int exit_code) {
    std::cerr << "用法: tool <工具名> [参数...]\n";
    std::cerr << "      tool --list  (列出所有可用工具)\n";
    std::cerr << "      tool <工具名> --params-file params.json\n";
    std::cerr << "      tool <工具名> --params-stdin\n\n";
    std::cerr << "      tool <工具名> --params-stdin-base64\n\n";
    std::cerr << "示例: tool read_file path=file.txt\n";
    std::cerr << "      tool write_file path=out.txt content=@text:payload.txt\n";
    std::cerr << "      tool write_binary path=out.bin format=hex data=@hex:payload.bin\n";
    return exit_code;
}

int run_cli(const std::vector<std::string>& args) {
    ToolRegistry registry;
    ToolExecutor executor(registry);
    register_builtin_tools(registry, &executor);

    if (args.size() < 2) {
        return print_usage(1);
    }

    const std::string& cmd = args[1];
    if (cmd == "--help" || cmd == "-h") {
        return print_usage(0);
    }
    if (cmd == "--list" || cmd == "-l") {
        auto tools = registry.list_tools();
        std::cout << "可用工具 (" << tools.size() << "):\n";
        for (const auto& name : tools) {
            auto* tool = registry.get_tool(name);
            std::cout << "  " << name << " - " << tool->description() << "\n";
        }
        return 0;
    }

    bool use_stdin_params = false;
    bool use_stdin_params_base64 = false;
    std::optional<std::string> params_file;
    std::vector<std::string> raw_params;

    for (size_t i = 2; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg == "--params-stdin") {
            use_stdin_params = true;
            continue;
        }
        if (arg == "--params-stdin-base64") {
            use_stdin_params_base64 = true;
            continue;
        }
        if (arg == "--params-file") {
            if (i + 1 >= args.size()) {
                std::cerr << "错误: INVALID_PARAMS: --params-file 缺少文件路径" << std::endl;
                return 1;
            }
            params_file = args[++i];
            continue;
        }
        if (starts_with(arg, "--params-file=")) {
            params_file = arg.substr(std::string("--params-file=").size());
            continue;
        }
        raw_params.push_back(arg);
    }

    try {
        json params = json::object();

        if (params_file.has_value()) {
            merge_json_object(params, json::parse(read_text_file_utf8(*params_file)));
        }

        if (use_stdin_params) {
            std::string stdin_payload = read_stdin_all();
            if (stdin_payload.empty()) {
                throw std::runtime_error("--params-stdin was specified, but stdin was empty");
            }
            merge_json_object(params, json::parse(stdin_payload));
        }

        if (use_stdin_params_base64) {
            std::string stdin_payload_base64 = read_stdin_all();
            if (stdin_payload_base64.empty()) {
                throw std::runtime_error("--params-stdin-base64 was specified, but stdin was empty");
            }

            std::vector<uint8_t> decoded = decode_base64(stdin_payload_base64);
            std::string stdin_payload(decoded.begin(), decoded.end());
            merge_json_object(params, json::parse(stdin_payload));
        }

        for (const auto& arg : raw_params) {
            size_t pos = arg.find('=');
            if (pos == std::string::npos) {
                std::cerr << "错误: INVALID_PARAMS: 参数必须是 key=value 形式: " << arg << std::endl;
                return 1;
            }

            std::string key = arg.substr(0, pos);
            std::string value = arg.substr(pos + 1);
            params[key] = parse_parameter_value(value);
        }

        ToolResult result = executor.execute(cmd, params);
        if (result.success) {
            std::cout << result.data.dump(2) << std::endl;
            return 0;
        }

        std::cerr << "错误: " << result.error << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "错误: INVALID_PARAMS: " << e.what() << std::endl;
        return 1;
    }
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    configure_utf8_console();

    std::vector<std::string> args;
    args.reserve(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        args.push_back(wide_to_utf8(argv[i]));
    }

    return run_cli(args);
}
#else
int main(int argc, char* argv[]) {
    std::vector<std::string> args;
    args.reserve(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }

    return run_cli(args);
}
#endif
