#include "tools/text/crypto_tool.hpp"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
#pragma comment(lib, "crypt32.lib")
#else
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <openssl/evp.h>
#endif

namespace toolchains {

static std::string to_hex(const unsigned char* data, size_t len) {
    std::ostringstream oss;
    for (size_t i = 0; i < len; i++) {
        oss << std::hex << std::setw(2) << std::setfill('0') << (int)data[i];
    }
    return oss.str();
}

#ifdef _WIN32
static std::string hash_file_win(const std::string& path, ALG_ID alg_id) {
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;

    if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) {
        return "";
    }

    if (!CryptCreateHash(hProv, alg_id, 0, 0, &hHash)) {
        CryptReleaseContext(hProv, 0);
        return "";
    }

    std::ifstream file(path, std::ios::binary);
    if (!file) {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    char buffer[8192];
    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        if (!CryptHashData(hHash, (BYTE*)buffer, file.gcount(), 0)) {
            CryptDestroyHash(hHash);
            CryptReleaseContext(hProv, 0);
            return "";
        }
    }

    DWORD hash_len = 0;
    DWORD hash_len_size = sizeof(DWORD);
    CryptGetHashParam(hHash, HP_HASHSIZE, (BYTE*)&hash_len, &hash_len_size, 0);

    unsigned char* hash = new unsigned char[hash_len];
    CryptGetHashParam(hHash, HP_HASHVAL, hash, &hash_len, 0);

    std::string result = to_hex(hash, hash_len);

    delete[] hash;
    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);

    return result;
}
#endif

std::string HashFileTool::name() const { return "hash_file"; }
std::string HashFileTool::description() const { return "计算文件哈希值"; }
std::string HashFileTool::category() const { return "text"; }

ToolSchema HashFileTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"path", {{"type", "string"}}},
            {"algorithm", {{"type", "string"}, {"enum", json::array({"md5", "sha256", "sha512"})}, {"default", "sha256"}}}
        }},
        {"required", json::array({"path"})}
    };
    return schema;
}

ToolResult HashFileTool::execute(const json& params) {
    std::string path = params["path"];
    std::string algo = params.value("algorithm", "sha256");

#ifdef _WIN32
    ALG_ID alg_id;
    if (algo == "md5") alg_id = CALG_MD5;
    else if (algo == "sha256") alg_id = CALG_SHA_256;
    else if (algo == "sha512") alg_id = CALG_SHA_512;
    else return ToolResult::error_result("INVALID_ALGORITHM", "不支持的算法");

    std::string hash = hash_file_win(path, alg_id);
    if (hash.empty()) {
        return ToolResult::error_result("HASH_ERROR", "哈希计算失败");
    }

    return ToolResult::success_result({
        {"path", path},
        {"algorithm", algo},
        {"hash", hash}
    });
#else
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return ToolResult::error_result("FILE_NOT_FOUND", "文件不存在");
    }

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    const EVP_MD* md = nullptr;

    if (algo == "md5") md = EVP_md5();
    else if (algo == "sha256") md = EVP_sha256();
    else if (algo == "sha512") md = EVP_sha512();
    else {
        EVP_MD_CTX_free(ctx);
        return ToolResult::error_result("INVALID_ALGORITHM", "不支持的算法");
    }

    EVP_DigestInit_ex(ctx, md, nullptr);

    char buffer[8192];
    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        EVP_DigestUpdate(ctx, buffer, file.gcount());
    }

    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len;
    EVP_DigestFinal_ex(ctx, hash, &hash_len);
    EVP_MD_CTX_free(ctx);

    return ToolResult::success_result({
        {"path", path},
        {"algorithm", algo},
        {"hash", to_hex(hash, hash_len)}
    });
#endif
}

std::string Base64EncodeTool::name() const { return "base64_encode"; }
std::string Base64EncodeTool::description() const { return "Base64 编码"; }
std::string Base64EncodeTool::category() const { return "text"; }

ToolSchema Base64EncodeTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"text", {{"type", "string"}}}
        }},
        {"required", json::array({"text"})}
    };
    return schema;
}

ToolResult Base64EncodeTool::execute(const json& params) {
    std::string text = params["text"];

#ifdef _WIN32
    DWORD out_len = 0;
    CryptBinaryToStringA((BYTE*)text.c_str(), text.length(), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, NULL, &out_len);

    char* out = new char[out_len];
    CryptBinaryToStringA((BYTE*)text.c_str(), text.length(), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, out, &out_len);

    std::string result(out, out_len - 1);
    delete[] out;

    return ToolResult::success_result({{"encoded", result}});
#else
    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* bio = BIO_new(BIO_s_mem());
    bio = BIO_push(b64, bio);
    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);

    BIO_write(bio, text.c_str(), text.length());
    BIO_flush(bio);

    BUF_MEM* buf;
    BIO_get_mem_ptr(bio, &buf);
    std::string result(buf->data, buf->length);

    BIO_free_all(bio);

    return ToolResult::success_result({{"encoded", result}});
#endif
}

std::string Base64DecodeTool::name() const { return "base64_decode"; }
std::string Base64DecodeTool::description() const { return "Base64 解码"; }
std::string Base64DecodeTool::category() const { return "text"; }

ToolSchema Base64DecodeTool::schema() const {
    ToolSchema schema;
    schema.parameters = {
        {"type", "object"},
        {"properties", {
            {"text", {{"type", "string"}}}
        }},
        {"required", json::array({"text"})}
    };
    return schema;
}

ToolResult Base64DecodeTool::execute(const json& params) {
    std::string text = params["text"];

#ifdef _WIN32
    DWORD out_len = 0;
    CryptStringToBinaryA(text.c_str(), text.length(), CRYPT_STRING_BASE64, NULL, &out_len, NULL, NULL);

    BYTE* out = new BYTE[out_len];
    CryptStringToBinaryA(text.c_str(), text.length(), CRYPT_STRING_BASE64, out, &out_len, NULL, NULL);

    std::string result((char*)out, out_len);
    delete[] out;

    return ToolResult::success_result({{"decoded", result}});
#else
    if (text.empty()) {
        return ToolResult::success_result({{"decoded", ""}});
    }

    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* bio = BIO_new_mem_buf(text.c_str(), static_cast<int>(text.length()));
    if (b64 == nullptr || bio == nullptr) {
        if (b64 != nullptr) {
            BIO_free(b64);
        }
        if (bio != nullptr) {
            BIO_free(bio);
        }
        return ToolResult::error_result("DECODE_ERROR", "failed to initialize OpenSSL BIO");
    }
    bio = BIO_push(b64, bio);
    BIO_set_flags(bio, BIO_FLAGS_BASE64_NO_NL);

    std::vector<char> buffer(text.length());
    int len = BIO_read(bio, buffer.data(), static_cast<int>(buffer.size()));
    BIO_free_all(bio);

    if (len < 0) {
        return ToolResult::error_result("DECODE_ERROR", "failed to decode base64");
    }

    return ToolResult::success_result({{"decoded", std::string(buffer.data(), static_cast<size_t>(len))}});
#endif
}

} // namespace toolchains
