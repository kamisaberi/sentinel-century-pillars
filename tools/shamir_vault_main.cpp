#include "century/p45_shamir_vault.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    using sentinel::century::vault::P45ShamirVault;
    using sentinel::century::vault::VaultShard;

    if (argc < 2) {
        std::cerr << "Usage:\n"
                  << "  sentinel-shamir-vault split <k> <n> <input_file> <out_prefix>\n"
                  << "  sentinel-shamir-vault reconstruct <output_file> <shard1> <shard2> [...]\n"
                  << "  sentinel-shamir-vault zeroize <file>\n";
        return 1;
    }

    const std::string cmd = argv[1];
    if (cmd == "split" && argc == 6) {
        const long k = std::strtol(argv[2], nullptr, 10);
        const long n = std::strtol(argv[3], nullptr, 10);
        if (k < 2 || k > n || n > static_cast<long>(P45ShamirVault::MAX_SHARES)) {
            std::cerr << "[ERROR] Invalid (k, n): require 2 <= k <= n <= "
                      << P45ShamirVault::MAX_SHARES << ".\n";
            return 1;
        }
        std::vector<uint8_t> plain;
        if (!P45ShamirVault::read_file_bytes(argv[4], plain)) {
            std::cerr << "[ERROR] Cannot read input file: " << argv[4] << "\n";
            return 1;
        }
        std::vector<VaultShard> shards;
        if (!P45ShamirVault::split(plain, static_cast<uint8_t>(k), static_cast<uint8_t>(n), shards)) {
            std::cerr << "[ERROR] Split operation failed.\n";
            return 1;
        }
        const std::string prefix = argv[5];
        for (const auto& s : shards) {
            const std::string path = prefix + ".s" + std::to_string(s.share_x) + ".pshard";
            if (!P45ShamirVault::write_file_bytes(path, P45ShamirVault::serialize_shard(s))) {
                std::cerr << "[ERROR] Failed writing shard: " << path << "\n";
                return 1;
            }
            std::cout << "[OK] Wrote shard: " << path << "\n";
        }
        return 0;
    }

    if (cmd == "reconstruct" && argc >= 5) {
        std::vector<VaultShard> shards;
        for (int i = 3; i < argc; ++i) {
            std::vector<uint8_t> raw;
            VaultShard s{};
            if (!P45ShamirVault::read_file_bytes(argv[i], raw) ||
                !P45ShamirVault::deserialize_shard(raw, s)) {
                std::cerr << "[ERROR] Invalid shard file: " << argv[i] << "\n";
                return 1;
            }
            shards.push_back(std::move(s));
        }
        std::vector<uint8_t> plain;
        if (!P45ShamirVault::reconstruct(shards, plain)) {
            std::cerr << "[ERROR] Reconstruction failed (insufficient, duplicate, or tampered shards).\n";
            return 1;
        }
        if (!P45ShamirVault::write_file_bytes(argv[2], plain)) {
            std::cerr << "[ERROR] Cannot write output file: " << argv[2] << "\n";
            return 1;
        }
        std::cout << "[OK] Authenticated reconstruction complete: " << argv[2]
                  << " (" << plain.size() << " bytes)\n";
        return 0;
    }

    if (cmd == "zeroize" && argc == 3) {
        if (!P45ShamirVault::zeroize_file(argv[2])) {
            std::cerr << "[ERROR] Failed to zeroize file: " << argv[2] << "\n";
            return 1;
        }
        std::cout << "[OK] Zeroized file contents: " << argv[2] << "\n";
        return 0;
    }

    std::cerr << "[ERROR] Invalid arguments.\n";
    return 1;
}