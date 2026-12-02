#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace chain {
using Money = std::int64_t;
using Balances = std::map<std::string, Money>;
constexpr auto GenesisTime = 1792022400;
constexpr unsigned Difficulty = 3;
constexpr std::size_t BlockLimit = 100;
constexpr unsigned BlockVersion = 2;
constexpr std::size_t CandidateCount = 5;
constexpr std::uint64_t RoundBudget = 1024;
constexpr std::uint64_t SearchLimit = 1000000;

struct User {
    std::string name;
    std::string publicKey;
    Money balance;
};

struct Transaction {
    std::string sender, receiver;
    Money amount;
    std::uint64_t sequence;
    std::string id;
};

struct Header {
    std::string previousHash;
    std::int64_t timestamp;
    unsigned version;
    std::string root;
    std::uint64_t nonce;
    unsigned difficulty;
};

struct Block {
    Header header;
    std::vector<Transaction> transactions;
};

struct State {
    Balances balances;
    std::set<std::string> confirmed;
};

struct Ledger {
    State state;
    std::vector<Block> blocks;
};

struct Search {
    std::uint64_t attempts = 0;
    bool found = false;
    std::chrono::steady_clock::duration elapsed{};
};

struct Candidate {
    Block block;
    Search search;
};

using Candidates = std::array<Candidate, CandidateCount>;

std::string hash(std::string_view bytes);
std::string serialize(const Transaction& tx);
std::string serialize(const Header& header);
Transaction payment(std::string sender, std::string receiver, Money amount, std::uint64_t sequence);
Money total(const Balances& balances);
std::uint64_t randomBelow(std::mt19937_64& rng, std::uint64_t bound);
std::vector<User> makeUsers(std::size_t count, std::mt19937_64& rng);
std::vector<Transaction> makePayments(const std::vector<User>& users, std::size_t count, std::mt19937_64& rng);
Ledger start(const std::vector<User>& users);
std::string txRoot(const std::vector<Transaction>& transactions);
std::string checkIdentity(const Transaction& tx, const State& state);
std::string apply(const Transaction& tx, State& state);
std::string admit(const Transaction& tx, const State& state, const std::set<std::string>& pending);
Block candidate(const Ledger& ledger, const std::vector<Transaction>& pool, std::mt19937_64& rng);
bool matchesDifficulty(std::string_view digest, unsigned difficulty);
void mine(Block& block, Search& search, std::uint64_t budget);
Candidates makeCandidates(const Ledger& ledger, const std::vector<Transaction>& pool, std::mt19937_64& rng);
std::optional<std::size_t> mineCandidates(Candidates& candidates);
std::string accept(Ledger& ledger, const Block& block);
void printBlock(std::ostream& out, std::size_t height, const Block& block, const Search& search);
void run(const std::vector<User>& users, const std::vector<Transaction>& payments,
         std::mt19937_64& rng, const std::string& initialPath, std::ostream& out);
}
