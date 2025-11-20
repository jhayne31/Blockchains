#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <array>
#include <openssl/sha.h>
#include <random>

// Convert two hex characters
unsigned char parseHexByte(char hi, char lo) {
    auto hexVal = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
        if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
        return 0;
    };
    return static_cast<unsigned char>((hexVal(hi) << 4) | hexVal(lo));
}

// Convert full hex string
std::vector<unsigned char> fromHex(const std::string &hex) {
    std::vector<unsigned char> out;
    out.reserve(hex.size() / 2);

    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
        out.push_back(parseHexByte(hex[i], hex[i + 1]));
    }
    return out;
}

// SHA256 into vector<byte>
std::vector<unsigned char> sha256Bytes(const std::vector<unsigned char> &bytes) {
    std::array<unsigned char, SHA256_DIGEST_LENGTH> buf{};
    SHA256(bytes.data(), bytes.size(), buf.data());
    return std::vector<unsigned char>(buf.begin(), buf.end());
}

// 32-bit to big-endian byte vector
std::array<unsigned char,4> u32BE(uint32_t v) {
    return {
        static_cast<unsigned char>((v >> 24) & 0xFF),
        static_cast<unsigned char>((v >> 16) & 0xFF),
        static_cast<unsigned char>((v >> 8)  & 0xFF),
        static_cast<unsigned char>( v        & 0xFF)
    };
}

// Convert bytes
std::string hexString(const std::vector<unsigned char> &data) {
    std::ostringstream oss;
    for (unsigned char b : data) {
        oss << std::hex << std::setw(2) << std::setfill('0') << int(b);
    }
    return oss.str();
}

int main() {

    const std::string hash = "000000c0a24c8e227249ca3292b3689bb813f9a7f50026d7a2d6992fcbd9c04b";
    const std::string quote = "Luck is where preparation meets opportunity. -- Randy Pausch";

    std::vector<unsigned char> hashBytes = fromHex(hash);

    std::random_device rd;
    std::mt19937_64 rng(rd());
    std::uniform_int_distribution<uint32_t> pick(0, 0xFFFFFFFF);

    while (true) {
        uint32_t nonce = pick(rng);
        auto nonceBytes = u32BE(nonce);

        // Allocate enough once
        std::vector<unsigned char> block;
        block.reserve(hashBytes.size() + 4 + quote.size());
        block.insert(block.end(), hashBytes.begin(), hashBytes.end());
        block.insert(block.end(), nonceBytes.begin(), nonceBytes.end());
        block.insert(block.end(), quote.begin(), quote.end());

        auto hash = sha256Bytes(block);

        // Difficulty: 3 leading zero bytes
        if (hash[0] == 0 && hash[1] == 0 && hash[2] == 0) {
            std::cout << "Nonce: " << nonce << "\n";
            std::cout << "Block hash: " << hexString(hash) << "\n";
            break;
        }
    }

    return 0;
}