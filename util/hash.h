#ifndef HASH_H
#define HASH_H
#include <iostream>
#include <iomanip>
#include <sstream>
#include <openssl/sha.h>
#include <openssl/rand.h>

// 函数：将字节数组转换为十六进制字符串
std::string bytesToHex(const unsigned char* bytes, size_t len);
// 函数：生成随机盐值
std::string generateSalt(size_t length = 16);

// 函数：计算 SHA-256 哈希值
std::string sha256(const std::string& input);

// 函数：计算带盐值的 SHA-256 哈希值
std::string hashPasswordWithSalt(const std::string& password, const std::string& salt);
#endif // HASH_H