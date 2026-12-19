#pragma once

#include "century/tier2_trust_transit_fab.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <memory>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <span>
#include <string>
#include <unordered_set>
#include <vector>

namespace sentinel::century::vault {

struct EvpCipherCtxDeleter {
    void operator()(EVP_CIPHER_CTX* c) const noexcept { EVP_CIPHER_CTX_free(c); }
};
struct EvpMdCtxDeleter {
    void operator()(EVP_MD_CTX* c) const noexcept { EVP_MD_CTX_free(c); }
};
using EvpCipherCtxPtr = std::unique_ptr<EVP_CIPHER_CTX, EvpCipherCtxDeleter>;
using EvpMdCtxPtr     = std::unique_ptr<EVP_MD_CTX, EvpMdCtxDeleter>;

struct VaultShard {
    uint8_t  version{1};
    uint8_t  threshold_k{0};
    uint8_t  total_n{0};
    uint8_t  share_x{0}; // 1..n
    std::array<uint8_t, 12> iv{};
    std::array<uint8_t, 16> gcm_tag{};
    std::array<uint8_t, 32> dek_share{};
    std::array<uint8_t, 32> ct_sha256{};
    std::vector<uint8_t>    ciphertext;
};

class P45ShamirVault {
public:
    static constexpr size_t HEADER_SIZE = 4 + 4 + 12 + 16 + 32 + 32 + 8; // 108 bytes
    static constexpr uint8_t FORMAT_VERSION = 1;
    static constexpr size_t MAX_SHARES = tier2::ShamirGf256::MAX_SHARES;

    static bool sha256_raw(std::span<const uint8_t> data, std::array<uint8_t, 32>& out_hash) noexcept {
        EvpMdCtxPtr md(EVP_MD_CTX_new());
        if (!md) return false;
        unsigned int out_len = 0;
        const bool ok =
            (EVP_DigestInit_ex(md.get(), EVP_sha256(), nullptr) == 1) &&
            (data.empty() || EVP_DigestUpdate(md.get(), data.data(), data.size()) == 1) &&
            (EVP_DigestFinal_ex(md.get(), out_hash.data(), &out_len) == 1) &&
            (out_len == 32U);
        return ok;
    }

    static bool split(
        std::span<const uint8_t> plaintext,
        uint8_t k,
        uint8_t n,
        std::vector<VaultShard>& out_shards)
    {
        out_shards.clear();
        if (k < 2U || k > n || n > MAX_SHARES) {
            return false;
        }

        std::array<uint8_t, 32> dek{};
        std::array<uint8_t, 12> iv{};
        std::array<uint8_t, 16> tag{};
        std::array<uint8_t, 32> ct_hash{};

        if (RAND_bytes(dek.data(), static_cast<int>(dek.size())) != 1 ||
            RAND_bytes(iv.data(), static_cast<int>(iv.size())) != 1) {
            OPENSSL_cleanse(dek.data(), dek.size());
            return false;
        }

        std::vector<uint8_t> ciphertext(plaintext.size());
        bool crypto_ok = false;

        {
            EvpCipherCtxPtr ctx(EVP_CIPHER_CTX_new());
            if (ctx &&
                EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1 &&
                EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_IVLEN, static_cast<int>(iv.size()), nullptr) == 1 &&
                EVP_EncryptInit_ex(ctx.get(), nullptr, nullptr, dek.data(), iv.data()) == 1) {
                int len = 0;
                int total_len = 0;
                crypto_ok = true;
                if (!plaintext.empty()) {
                    crypto_ok = (EVP_EncryptUpdate(ctx.get(), ciphertext.data(), &len,
                                                   plaintext.data(), static_cast<int>(plaintext.size())) == 1);
                    total_len += len;
                }
                if (crypto_ok) {
                    crypto_ok = (EVP_EncryptFinal_ex(ctx.get(), ciphertext.data() + total_len, &len) == 1);
                    total_len += len;
                }
                if (crypto_ok) {
                    ciphertext.resize(static_cast<size_t>(total_len));
                    crypto_ok = (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG,
                                                     static_cast<int>(tag.size()), tag.data()) == 1);
                }
            }
        }

        if (!crypto_ok || !sha256_raw(ciphertext, ct_hash)) {
            OPENSSL_cleanse(dek.data(), dek.size());
            return false;
        }

        out_shards.resize(n);
        for (uint8_t i = 0; i < n; ++i) {
            out_shards[i].version = FORMAT_VERSION;
            out_shards[i].threshold_k = k;
            out_shards[i].total_n = n;
            out_shards[i].share_x = static_cast<uint8_t>(i + 1U);
            out_shards[i].iv = iv;
            out_shards[i].gcm_tag = tag;
            out_shards[i].ct_sha256 = ct_hash;
            out_shards[i].ciphertext = ciphertext;
        }

        // Split every DEK byte independently with a fresh CSPRNG polynomial seed
        bool split_ok = true;
        for (size_t byte_idx = 0; byte_idx < dek.size(); ++byte_idx) {
            uint64_t seed = 0;
            if (RAND_bytes(reinterpret_cast<unsigned char*>(&seed), sizeof(seed)) != 1) {
                split_ok = false;
                break;
            }
            std::array<uint8_t, MAX_SHARES> xs{};
            std::array<uint8_t, MAX_SHARES> ys{};
            if (!tier2::ShamirGf256::split_byte(dek[byte_idx], k, n, seed, xs, ys)) {
                split_ok = false;
                break;
            }
            for (uint8_t i = 0; i < n; ++i) {
                out_shards[i].dek_share[byte_idx] = ys[i];
            }
        }

        OPENSSL_cleanse(dek.data(), dek.size());
        if (!split_ok) {
            out_shards.clear();
            return false;
        }
        return true;
    }

    static bool reconstruct(
        std::span<const VaultShard> shards,
        std::vector<uint8_t>& out_plaintext)
    {
        out_plaintext.clear();
        if (shards.empty()) return false;

        const auto& ref = shards[0];
        if (ref.version != FORMAT_VERSION || ref.threshold_k < 2U ||
            ref.threshold_k > ref.total_n || ref.total_n > MAX_SHARES) {
            return false;
        }
        if (shards.size() < ref.threshold_k) {
            return false;
        }

        std::unordered_set<uint8_t> seen_x;
        std::vector<const VaultShard*> chosen;
        chosen.reserve(ref.threshold_k);

        for (const auto& s : shards) {
            if (s.version != ref.version ||
                s.threshold_k != ref.threshold_k ||
                s.total_n != ref.total_n ||
                s.share_x == 0U || s.share_x > ref.total_n ||
                s.iv != ref.iv ||
                s.gcm_tag != ref.gcm_tag ||
                s.ct_sha256 != ref.ct_sha256 ||
                s.ciphertext.size() != ref.ciphertext.size()) {
                return false;
            }
            if (!seen_x.insert(s.share_x).second) {
                return false; // Duplicate x-coordinate rejected
            }
            if (chosen.size() < ref.threshold_k) {
                chosen.push_back(&s);
            }
        }

        std::array<uint8_t, 32> actual_hash{};
        if (!sha256_raw(ref.ciphertext, actual_hash) || actual_hash != ref.ct_sha256) {
            return false;
        }

        // Reconstruct 32-byte DEK via exact Lagrange interpolation over GF(2^8)
        std::array<uint8_t, 32> dek{};
        std::vector<uint8_t> xs(ref.threshold_k);
        std::vector<uint8_t> ys(ref.threshold_k);
        for (size_t i = 0; i < ref.threshold_k; ++i) {
            xs[i] = chosen[i]->share_x;
        }
        for (size_t byte_idx = 0; byte_idx < dek.size(); ++byte_idx) {
            for (size_t i = 0; i < ref.threshold_k; ++i) {
                ys[i] = chosen[i]->dek_share[byte_idx];
            }
            if (!tier2::ShamirGf256::reconstruct_byte(xs, ys, dek[byte_idx])) {
                OPENSSL_cleanse(dek.data(), dek.size());
                return false;
            }
        }

        out_plaintext.resize(ref.ciphertext.size());
        bool ok = false;
        {
            EvpCipherCtxPtr ctx(EVP_CIPHER_CTX_new());
            if (ctx &&
                EVP_DecryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1 &&
                EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_IVLEN, static_cast<int>(ref.iv.size()), nullptr) == 1 &&
                EVP_DecryptInit_ex(ctx.get(), nullptr, nullptr, dek.data(), ref.iv.data()) == 1) {
                int len = 0;
                int total_len = 0;
                ok = true;
                if (!ref.ciphertext.empty()) {
                    ok = (EVP_DecryptUpdate(ctx.get(), out_plaintext.data(), &len,
                                            ref.ciphertext.data(), static_cast<int>(ref.ciphertext.size())) == 1);
                    total_len += len;
                }
                if (ok) {
                    auto tag_copy = ref.gcm_tag;
                    ok = (EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG,
                                              static_cast<int>(tag_copy.size()), tag_copy.data()) == 1);
                }
                if (ok) {
                    ok = (EVP_DecryptFinal_ex(ctx.get(), out_plaintext.data() + total_len, &len) == 1);
                    total_len += len;
                }
                if (ok) {
                    out_plaintext.resize(static_cast<size_t>(total_len));
                }
            }
        }

        OPENSSL_cleanse(dek.data(), dek.size());
        if (!ok) {
            out_plaintext.clear();
            return false;
        }
        return true;
    }

    static std::vector<uint8_t> serialize_shard(const VaultShard& s) {
        std::vector<uint8_t> buf;
        buf.reserve(HEADER_SIZE + s.ciphertext.size());
        buf.push_back('P'); buf.push_back('S'); buf.push_back('H'); buf.push_back('D');
        buf.push_back(s.version);
        buf.push_back(s.threshold_k);
        buf.push_back(s.total_n);
        buf.push_back(s.share_x);
        buf.insert(buf.end(), s.iv.begin(), s.iv.end());
        buf.insert(buf.end(), s.gcm_tag.begin(), s.gcm_tag.end());
        buf.insert(buf.end(), s.dek_share.begin(), s.dek_share.end());
        buf.insert(buf.end(), s.ct_sha256.begin(), s.ct_sha256.end());

        const uint64_t ct_len = static_cast<uint64_t>(s.ciphertext.size());
        for (int i = 0; i < 8; ++i) {
            buf.push_back(static_cast<uint8_t>((ct_len >> (8 * i)) & 0xFFU));
        }
        buf.insert(buf.end(), s.ciphertext.begin(), s.ciphertext.end());
        return buf;
    }

    static bool deserialize_shard(std::span<const uint8_t> buf, VaultShard& out) {
        out = VaultShard{};
        if (buf.size() < HEADER_SIZE) return false;
        if (buf[0] != 'P' || buf[1] != 'S' || buf[2] != 'H' || buf[3] != 'D') return false;

        out.version = buf[4];
        out.threshold_k = buf[5];
        out.total_n = buf[6];
        out.share_x = buf[7];

        size_t off = 8;
        std::memcpy(out.iv.data(), buf.data() + off, out.iv.size()); off += out.iv.size();
        std::memcpy(out.gcm_tag.data(), buf.data() + off, out.gcm_tag.size()); off += out.gcm_tag.size();
        std::memcpy(out.dek_share.data(), buf.data() + off, out.dek_share.size()); off += out.dek_share.size();
        std::memcpy(out.ct_sha256.data(), buf.data() + off, out.ct_sha256.size()); off += out.ct_sha256.size();

        uint64_t ct_len = 0;
        for (int i = 0; i < 8; ++i) {
            ct_len |= (static_cast<uint64_t>(buf[off + static_cast<size_t>(i)]) << (8 * i));
        }
        off += 8;

        if (buf.size() - off != ct_len) return false;
        out.ciphertext.assign(buf.begin() + static_cast<std::ptrdiff_t>(off), buf.end());
        return true;
    }

    static bool read_file_bytes(const std::string& path, std::vector<uint8_t>& out) {
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        if (!f.is_open()) return false;
        const auto pos = f.tellg();
        if (pos < 0) return false;
        out.resize(static_cast<size_t>(pos));
        f.seekg(0, std::ios::beg);
        if (!out.empty()) {
            return static_cast<bool>(f.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size())));
        }
        return true;
    }

    static bool write_file_bytes(const std::string& path, std::span<const uint8_t> data) {
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        if (!f.is_open()) return false;
        if (!data.empty()) {
            f.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        }
        return static_cast<bool>(f);
    }

    static bool zeroize_file(const std::string& path) {
        std::fstream f(path, std::ios::in | std::ios::out | std::ios::binary | std::ios::ate);
        if (!f.is_open()) return false;
        const auto size = f.tellp();
        if (size < 0) return false;
        f.seekp(0, std::ios::beg);
        std::array<char, 4096> zeros{};
        std::streamoff remaining = static_cast<std::streamoff>(size);
        while (remaining > 0) {
            const std::streamsize chunk = static_cast<std::streamsize>(
                std::min<std::streamoff>(remaining, static_cast<std::streamoff>(zeros.size())));
            f.write(zeros.data(), chunk);
            remaining -= chunk;
        }
        f.flush();
        return static_cast<bool>(f);
    }
};

} // namespace sentinel::century::vault