#include "chain.hpp"

#include <charconv>
#include <iostream>
#include <stdexcept>

int main(int argc, char* argv[]) {
    try {
        bool small = false;
        std::uint64_t seed = 1701;
        std::string snapshot = "initial-balances.csv";
        for (int i = 1; i < argc; ++i) {
            const std::string_view arg = argv[i];
            if (arg == "--small") {
                small = true;
            } else if (arg == "--seed" && i + 1 < argc) {
                const std::string_view value = argv[++i];
                const auto end = value.data() + value.size();
                const auto result = std::from_chars(value.data(), end, seed);
                if (result.ec != std::errc{} || result.ptr != end) throw std::invalid_argument("Neteisingas seed");
            } else if (arg == "--snapshot" && i + 1 < argc) {
                snapshot = argv[++i];
            } else {
                throw std::invalid_argument("Naudojimas: blockchain [--small] [--seed SKAICIUS] [--snapshot FAILAS]");
            }
        }
        std::mt19937_64 rng(seed);
        std::vector<chain::User> users;
        std::vector<chain::Transaction> payments;
        if (small) {
            users = {{"A", chain::hash("A"), 100}, {"B", chain::hash("B"), 50}, {"C", chain::hash("C"), 200}};
            const auto& a = users[0].publicKey;
            const auto& b = users[1].publicKey;
            const auto& c = users[2].publicKey;
            payments = {chain::payment(a, b, 70, 1), chain::payment(a, c, 60, 2),
                        chain::payment(c, b, 25, 3), chain::payment(b, c, 0, 4)};
            payments.push_back(payments.front());
        } else {
            users = chain::makeUsers(1000, rng);
            payments = chain::makePayments(users, 10000, rng);
        }
        std::cout << "seed=" << seed << " difficulty=" << chain::Difficulty << " pradine_busena=" << snapshot << '\n';
        chain::run(users, payments, rng, snapshot, std::cout);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
