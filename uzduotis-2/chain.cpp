#include "chain.hpp"

#include <algorithm>
#include <fstream>
#include <ostream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace chain {
namespace {
bool isHex(std::string_view value) {
    return !value.empty() && value.find_first_not_of("0123456789abcdef") == std::string_view::npos;
}

std::string blockHash(const Block& block) {
    return hash(serialize(block.header));
}

unsigned hexDigit(char digit) {
    return static_cast<unsigned>(digit <= '9' ? digit - '0' : digit - 'a' + 10);
}

std::string merkleParent(std::string_view left, std::string_view right) {
    std::array<unsigned char, 64> bytes{};
    for (std::size_t i = 0; i < 32; ++i) {
        bytes[i] = static_cast<unsigned char>(16 * hexDigit(left[2 * i]) + hexDigit(left[2 * i + 1]));
        bytes[32 + i] = static_cast<unsigned char>(16 * hexDigit(right[2 * i]) + hexDigit(right[2 * i + 1]));
    }
    return hash({reinterpret_cast<const char*>(bytes.data()), bytes.size()});
}

std::string checkFunds(Money available, Money receiverBalance, Money amount) {
    if (available < amount) {
        return "nepakanka lesu (turima=" + std::to_string(available)
               + ", reikia=" + std::to_string(amount) + ")";
    }
    if (receiverBalance > std::numeric_limits<Money>::max() - amount) {
        return "gavejo balanso perpildymas";
    }
    return {};
}

void saveInitialState(const std::vector<User>& users, const std::string& path) {
    std::ofstream file(path, std::ios::binary);
    file << "name,public_key,balance\n";
    for (const auto& user : users) {
        file << user.name << ',' << user.publicKey << ',' << user.balance << '\n';
    }
    file.close();
    if (!file) throw std::runtime_error("Nepavyko issaugoti pradines busenos: " + path);
}
}

std::string serialize(const Transaction& tx) {
    return tx.sender + '|' + tx.receiver + '|' + std::to_string(tx.amount)
           + '|' + std::to_string(tx.sequence);
}

std::string serialize(const Header& header) {
    return header.previousHash + '|' + std::to_string(header.timestamp) + '|'
           + std::to_string(header.version) + '|' + header.root + '|'
           + std::to_string(header.nonce) + '|' + std::to_string(header.difficulty);
}

Transaction payment(std::string sender, std::string receiver, Money amount, std::uint64_t sequence) {
    Transaction tx{std::move(sender), std::move(receiver), amount, sequence, {}};
    tx.id = hash(serialize(tx));
    return tx;
}

Money total(const Balances& balances) {
    Money sum = 0;
    for (const auto& entry : balances) {
        if (entry.second < 0 || entry.second > std::numeric_limits<Money>::max() - sum) {
            throw std::overflow_error("Neteisinga bendra lesu suma");
        }
        sum += entry.second;
    }
    return sum;
}

std::uint64_t randomBelow(std::mt19937_64& rng, std::uint64_t bound) {
    const std::uint64_t threshold = -bound % bound;
    auto value = rng();
    while (value < threshold) value = rng();
    return value % bound;
}

std::vector<User> makeUsers(std::size_t count, std::mt19937_64& rng) {
    std::vector<User> users;
    for (std::size_t i = 0; i < count; ++i) {
        auto key = hash("user|" + std::to_string(i));
        auto balance = static_cast<Money>(100 + randomBelow(rng, 999901));
        users.push_back({"User-" + std::to_string(i + 1), std::move(key), balance});
    }
    return users;
}

std::vector<Transaction> makePayments(const std::vector<User>& users, std::size_t count,
                                      std::mt19937_64& rng) {
    if (users.size() < 2) throw std::invalid_argument("Reikia bent dvieju vartotoju");
    std::vector<Transaction> payments;
    for (std::size_t i = 0; i < count; ++i) {
        const auto sender = randomBelow(rng, users.size());
        auto receiver = randomBelow(rng, users.size() - 1);
        if (receiver >= sender) ++receiver;
        const auto amount = static_cast<Money>(1 + randomBelow(rng, 1000));
        payments.push_back(payment(users[sender].publicKey, users[receiver].publicKey, amount, i + 1));
    }
    return payments;
}

Ledger start(const std::vector<User>& users) {
    Ledger ledger;
    for (const auto& user : users) {
        if (user.publicKey.size() != 64 || !isHex(user.publicKey) || user.balance < 0
            || !ledger.state.balances.emplace(user.publicKey, user.balance).second) {
            throw std::invalid_argument("Neteisinga pradine vartotoju busena");
        }
    }
    total(ledger.state.balances);
    ledger.blocks.push_back({{std::string(64, '0'), GenesisTime, BlockVersion, txRoot({}), 0, 0}, {}});
    return ledger;
}

std::string txRoot(const std::vector<Transaction>& transactions) {
    if (transactions.empty()) return hash("");

    std::vector<std::string> level;
    level.reserve(transactions.size());
    for (const auto& tx : transactions) {
        if (tx.id.size() != 64 || !isHex(tx.id)) {
            throw std::invalid_argument("Neteisingas Merkle lapo ID");
        }
        level.push_back(tx.id);
    }
    while (level.size() > 1) {
        std::vector<std::string> parents;
        parents.reserve((level.size() + 1) / 2);
        for (std::size_t i = 0; i < level.size(); i += 2) {
            const auto& right = i + 1 < level.size() ? level[i + 1] : level[i];
            parents.push_back(merkleParent(level[i], right));
        }
        level = std::move(parents);
    }
    return level.front();
}

std::string checkIdentity(const Transaction& tx, const State& state) {
    if (tx.sender.size() != 64 || tx.receiver.size() != 64 ||
        !isHex(tx.sender) || !isHex(tx.receiver)) return "neteisingas dalyvio ID formatas";
    if (!state.balances.count(tx.sender) || !state.balances.count(tx.receiver)) return "nezinomas dalyvis";
    if (tx.sender == tx.receiver) return "siuntejas sutampa su gaveju";
    if (tx.amount <= 0) return "suma turi buti teigiama";
    if (tx.id != hash(serialize(tx))) return "neteisingas transakcijos ID";
    if (state.confirmed.count(tx.id)) return "transakcija jau itraukta";
    return {};
}

std::string apply(const Transaction& tx, State& state) {
    const auto reason = checkIdentity(tx, state);
    if (!reason.empty()) return reason;
    auto& from = state.balances.at(tx.sender);
    auto& to = state.balances.at(tx.receiver);
    const auto fundsReason = checkFunds(from, to, tx.amount);
    if (!fundsReason.empty()) return fundsReason;
    state.confirmed.insert(tx.id);
    from -= tx.amount;
    to += tx.amount;
    return {};
}

std::string admit(const Transaction& tx, const State& state, const std::set<std::string>& pending) {
    const auto reason = checkIdentity(tx, state);
    if (!reason.empty()) return reason;
    if (pending.count(tx.id)) return "transakcija jau fonde";
    return {};
}

Block candidate(const Ledger& ledger, const std::vector<Transaction>& pool, std::mt19937_64& rng) {
    auto state = ledger.state;
    std::vector<std::size_t> order(pool.size());
    std::iota(order.begin(), order.end(), 0);
    Block result{{blockHash(ledger.blocks.back()),
                  ledger.blocks.back().header.timestamp + 1, BlockVersion, {}, 0, Difficulty}, {}};
    for (std::size_t i = 0; i < order.size() && result.transactions.size() < BlockLimit; ++i) {
        const auto j = i + randomBelow(rng, order.size() - i);
        std::swap(order[i], order[j]);
        const auto& tx = pool[order[i]];
        if (apply(tx, state).empty()) result.transactions.push_back(tx);
    }
    result.header.root = txRoot(result.transactions);
    return result;
}

bool matchesDifficulty(std::string_view digest, unsigned difficulty) {
    return difficulty <= digest.size() && digest.substr(0, difficulty).find_first_not_of('0')
           == std::string_view::npos;
}

void mine(Block& block, Search& search, std::uint64_t budget) {
    const auto began = std::chrono::steady_clock::now();
    for (std::uint64_t i = 0; i < budget && !search.found; ++i) {
        block.header.nonce = search.attempts++;
        search.found = matchesDifficulty(blockHash(block), block.header.difficulty);
    }
    search.elapsed += std::chrono::steady_clock::now() - began;
}

Candidates makeCandidates(const Ledger& ledger, const std::vector<Transaction>& pool, std::mt19937_64& rng) {
    Candidates candidates{};
    for (auto& entry : candidates) entry = {candidate(ledger, pool, rng), {}};
    return candidates;
}

std::optional<std::size_t> mineCandidates(Candidates& candidates) {
    for (std::uint64_t spent = 0; spent < SearchLimit; spent += RoundBudget) {
        const auto budget = std::min(RoundBudget, SearchLimit - spent);
        bool hasCandidate = false;
        std::optional<std::size_t> winner;
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            auto& entry = candidates[i];
            if (entry.block.transactions.empty()) continue;
            hasCandidate = true;
            mine(entry.block, entry.search, budget);
            if (entry.search.found && (!winner || entry.search.attempts < candidates[*winner].search.attempts)) {
                winner = i;
            }
        }
        if (winner || !hasCandidate) return winner;
    }
    return std::nullopt;
}

std::string accept(Ledger& ledger, const Block& block) {
    const auto& header = block.header;
    if (header.previousHash != blockHash(ledger.blocks.back())) return "neteisingas prev_hash";
    if (header.version != BlockVersion) return "neteisinga bloko versija";
    if (header.difficulty != Difficulty) return "neteisingas sudetingumas";
    if (header.timestamp != ledger.blocks.back().header.timestamp + 1) return "neteisinga laiko zyma";
    if (block.transactions.empty() || block.transactions.size() > BlockLimit) return "neteisingas transakciju skaicius";
    for (std::size_t i = 0; i < block.transactions.size(); ++i) {
        const auto& id = block.transactions[i].id;
        if (id.size() != 64 || !isHex(id)) {
            return "transakcija pozicijoje " + std::to_string(i + 1) + ": neteisingas ID formatas";
        }
    }
    if (header.root != txRoot(block.transactions)) return "neteisingas tx_root";
    if (!matchesDifficulty(blockHash(block), Difficulty)) return "neteisingas PoW";

    auto next = ledger.state;
    for (std::size_t i = 0; i < block.transactions.size(); ++i) {
        const auto& tx = block.transactions[i];
        const auto reason = apply(tx, next);
        if (!reason.empty()) {
            return "transakcija pozicijoje " + std::to_string(i + 1) + " (ID " + tx.id + "): " + reason;
        }
    }
    if (total(next.balances) != total(ledger.state.balances)) return "pasikeite lesu suma";
    ledger.blocks.push_back(block);
    ledger.state = std::move(next);
    return {};
}

void printBlock(std::ostream& out, std::size_t height, const Block& block, const Search& search) {
    const auto& header = block.header;
    out << "Blokas #" << height << " tx=" << block.transactions.size()
        << " timestamp=" << header.timestamp << " version=" << header.version
        << " difficulty=" << header.difficulty << " nonce=" << header.nonce
        << " bandymai=" << search.attempts
        << " kasimo_s=" << std::chrono::duration<double>(search.elapsed).count()
        << "\n  prev_hash=" << header.previousHash << "\n  tx_root=" << header.root
        << "\n  hash=" << blockHash(block) << '\n';
}

void run(const std::vector<User>& users, const std::vector<Transaction>& payments,
         std::mt19937_64& rng, const std::string& initialPath, std::ostream& out) {
    const auto began = std::chrono::steady_clock::now();
    auto ledger = start(users);
    const auto startingTotal = total(ledger.state.balances);
    saveInitialState(users, initialPath);
    printBlock(out, 0, ledger.blocks.front(), {});

    std::vector<Transaction> pool;
    std::set<std::string> pending;
    std::size_t rejected = 0;
    for (const auto& tx : payments) {
        const auto reason = admit(tx, ledger.state, pending);
        if (reason.empty()) {
            pending.insert(tx.id);
            pool.push_back(tx);
        } else {
            ++rejected;
            out << "Atmesta #" << tx.sequence << ' ' << tx.id << ": " << reason << '\n';
        }
    }

    bool miningLimit = false;
    while (!pool.empty()) {
        auto candidates = makeCandidates(ledger, pool, rng);
        if (std::all_of(candidates.begin(), candidates.end(), [](const Candidate& entry) {
                return entry.block.transactions.empty();
            })) break;
        const auto winner = mineCandidates(candidates);
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            const auto& entry = candidates[i];
            out << "Kandidatas #" << i + 1 << " blokui #" << ledger.blocks.size()
                << " tx=" << entry.block.transactions.size()
                << " bandymai=" << entry.search.attempts
                << " kasimo_s=" << std::chrono::duration<double>(entry.search.elapsed).count()
                << " pow=" << (entry.search.found ? "taip" : "ne")
                << " laimetojas=" << (winner && *winner == i ? "taip" : "ne") << '\n';
        }
        if (!winner) {
            miningLimit = true;
            out << "PoW nerastas per " << SearchLimit << " bandymu vienam kandidatui.\n";
            break;
        }
        const auto& entry = candidates[*winner];
        const auto reason = accept(ledger, entry.block);
        if (!reason.empty()) throw std::runtime_error("Iskastas blokas atmestas: " + reason);
        printBlock(out, ledger.blocks.size() - 1, entry.block, entry.search);
        pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const Transaction& tx) {
            return ledger.state.confirmed.count(tx.id) != 0;
        }), pool.end());
    }

    for (const auto& tx : pool) {
        auto reason = checkIdentity(tx, ledger.state);
        if (reason.empty()) {
            reason = checkFunds(ledger.state.balances.at(tx.sender),
                                ledger.state.balances.at(tx.receiver), tx.amount);
        }
        if (reason.empty()) reason = miningLimit ? "pasiektas PoW paieskos limitas" : "nepatenka i kandidata";
        out << "Liko fonde #" << tx.sequence << ' ' << tx.id << ": " << reason << '\n';
    }
    if (users.size() <= 10) {
        for (const auto& user : users) {
            out << user.name << ": " << user.balance << " -> " << ledger.state.balances.at(user.publicKey) << '\n';
        }
    }
    out << "Suvestine: vartotojai=" << users.size() << " transakcijos=" << payments.size()
        << " priimti_blokai=" << ledger.blocks.size() - 1
        << " itraukta=" << ledger.state.confirmed.size() << " atmesta=" << rejected
        << " liko=" << pool.size() << " pradine_suma=" << startingTotal
        << " galutine_suma=" << total(ledger.state.balances) << " laikas_s="
        << std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count() << '\n';
}
}
