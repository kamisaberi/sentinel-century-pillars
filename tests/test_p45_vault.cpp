#include "century/p45_shamir_vault.hpp"

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#define REQUIRE(cond)                                                              \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::cerr << "[FAIL] Line " << __LINE__ << ": " #cond << std::endl;   \
            return 1;                                                              \
        }                                                                          \
    } while (0)

int main() {
    using sentinel::century::vault::P45ShamirVault;
    using sentinel::century::vault::VaultShard;

    const std::string msg = "SOVEREIGN-P45-SECRET::AES256GCM+SHAMIR-GF256::THRESHOLD-3-OF-5";
    const std::vector<uint8_t> plain(msg.begin(), msg.end());

    // 1. Split (3, 5) with CSPRNG DEK, IV & polynomial seeds
    std::vector<VaultShard> shards;
    REQUIRE(P45ShamirVault::split(plain, 3, 5, shards) == true);
    REQUIRE(shards.size() == 5U);

    // Serialize + deserialize round-trip across every shard
    std::vector<VaultShard> parsed(5);
    for (size_t i = 0; i < 5; ++i) {
        const auto wire = P45ShamirVault::serialize_shard(shards[i]);
        REQUIRE(wire.size() == P45ShamirVault::HEADER_SIZE + plain.size());
        REQUIRE(P45ShamirVault::deserialize_shard(wire, parsed[i]) == true);
    }

    // 2. Reconstruct from two different 3-share subsets
    std::vector<uint8_t> rec1, rec2;
    REQUIRE(P45ShamirVault::reconstruct(std::vector<VaultShard>{parsed[0], parsed[2], parsed[4]}, rec1) == true);
    REQUIRE(rec1 == plain);
    REQUIRE(P45ShamirVault::reconstruct(std::vector<VaultShard>{parsed[1], parsed[3], parsed[4]}, rec2) == true);
    REQUIRE(rec2 == plain);

    // 3. Reject < k shares
    std::vector<uint8_t> bad;
    REQUIRE(P45ShamirVault::reconstruct(std::vector<VaultShard>{parsed[0], parsed[1]}, bad) == false);

    // 4. Reject duplicate share coordinates
    REQUIRE(P45ShamirVault::reconstruct(std::vector<VaultShard>{parsed[0], parsed[0], parsed[1]}, bad) == false);

    // 5. Reject 1-bit ciphertext tamper
    auto bad_ct = std::vector<VaultShard>{parsed[0], parsed[2], parsed[4]};
    bad_ct[0].ciphertext[0] ^= 0x01U;
    REQUIRE(P45ShamirVault::reconstruct(bad_ct, bad) == false);

    // 6. Reject 1-bit GCM tag tamper
    auto bad_tag = std::vector<VaultShard>{parsed[0], parsed[2], parsed[4]};
    bad_tag[0].gcm_tag[0] ^= 0x01U;
    REQUIRE(P45ShamirVault::reconstruct(bad_tag, bad) == false);

    // 7. Reject 1-bit DEK share tamper (caught via AES-256-GCM auth tag)
    auto bad_dek = std::vector<VaultShard>{parsed[0], parsed[2], parsed[4]};
    bad_dek[1].dek_share[5] ^= 0x01U;
    REQUIRE(P45ShamirVault::reconstruct(bad_dek, bad) == false);

    // 8. Empty payload edge case
    const std::vector<uint8_t> empty_in;
    std::vector<VaultShard> empty_sh;
    std::vector<uint8_t> empty_out;
    REQUIRE(P45ShamirVault::split(empty_in, 2, 3, empty_sh) == true);
    REQUIRE(P45ShamirVault::reconstruct(std::vector<VaultShard>{empty_sh[0], empty_sh[2]}, empty_out) == true);
    REQUIRE(empty_out.empty());

    // 9. File zeroization test
    const std::string tmp = "/tmp/p45_zeroize_test.bin";
    REQUIRE(P45ShamirVault::write_file_bytes(tmp, plain) == true);
    REQUIRE(P45ShamirVault::zeroize_file(tmp) == true);
    std::vector<uint8_t> wiped;
    REQUIRE(P45ShamirVault::read_file_bytes(tmp, wiped) == true);
    for (uint8_t b : wiped) REQUIRE(b == 0U);
    std::filesystem::remove(tmp);

    std::cout << "[PASS] Pillar P45 (L2/L3): AES-256-GCM + CSPRNG Shamir GF(2^8) vault & tamper rejection verified.\n";
    return 0;
}