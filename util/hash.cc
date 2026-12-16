#include "hash.h"
// 函数：将字节数组转换为十六进制字符串
std::string bytesToHex(const unsigned char* bytes, size_t len)
{
    std::stringstream ss;
    for (size_t i = 0; i < len; ++i)
    {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int) bytes[i];
    }
    std::cout << "enter :" << ss.str() << std::endl;
    return ss.str();
}

// 函数：生成随机盐值
std::string generateSalt(size_t length)
{
    unsigned char salt[length];
    RAND_bytes(salt, length); // 使用 OpenSSL 生成随机盐值
    return bytesToHex(salt, length);
}

// 函数：计算 SHA-256 哈希值
std::string sha256(const std::string& input)
{
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hashLen;

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx)
    {
        throw std::runtime_error("Failed to create EVP_MD_CTX");
    }

    if (1 != EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr))
    {
        EVP_MD_CTX_free(ctx);
        throw std::runtime_error("Failed to initialize digest");
    }

    if (1 != EVP_DigestUpdate(ctx, input.c_str(), input.size()))
    {
        EVP_MD_CTX_free(ctx);
        throw std::runtime_error("Failed to update digest");
    }

    if (1 != EVP_DigestFinal_ex(ctx, hash, &hashLen))
    {
        EVP_MD_CTX_free(ctx);
        throw std::runtime_error("Failed to finalize digest");
    }

    EVP_MD_CTX_free(ctx);
    return bytesToHex(hash, hashLen);
}

// 函数：计算带盐值的 SHA-256 哈希值
std::string hashPasswordWithSalt(const std::string& password, const std::string& salt)
{
    std::string saltedPassword = password + salt;
    return sha256(saltedPassword);
}