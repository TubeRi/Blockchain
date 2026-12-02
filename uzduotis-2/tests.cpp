#include "chain.hpp"

#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    try {
        using namespace chain;
        const auto a = hash("A");
        const auto b = hash("B");
        const auto c = hash("C");
        const std::vector<User> users{{"A", a, 100}, {"B", b, 50}, {"C", c, 200}};
        const auto first = payment(a, b, 70, 1);
        const auto second = payment(a, c, 60, 2);
        require(first.id == payment(a, b, 70, 1).id, "Transakcijos ID nedeterministinis");
        require(first.id != payment(a, b, 70, 3).id, "Sequence turi pakeisti ID");
        require(hash("") == "3765e1a5f98abca1e512d9a1223117bf775be08d487f37450d331a1fb9bc1415",
                "Maisa nesutampa su pirmos uzduoties maisa");

        auto ledger = start(users);
        const auto initial = ledger.state;
        require(!admit(first, initial, {first.id}).empty(), "Fondas priima dublikata");
        require(!admit(payment(a, b, 0, 3), initial, {}).empty(), "Fondas priima nuline suma");
        require(!admit(payment(a, hash("D"), 10, 4), initial, {}).empty(), "Fondas priima nezinoma gaveja");
        auto brokenId = first;
        brokenId.amount++;
        require(!admit(brokenId, initial, {}).empty(), "Fondas priima pakeista ID");

        std::mt19937_64 rng(1701);
        auto block = candidate(ledger, {first, second}, rng);
        require(block.transactions.size() == 1, "Kandidatas virsija balansa");
        require(ledger.state.balances == initial.balances && ledger.state.confirmed.empty(),
                "Kandidatas pakeite patvirtinta busena");
        Search search;
        mine(block, search, 1000000);
        require(search.found && search.attempts == block.header.nonce + 1, "PoW nerastas arba bloga apskaita");
        auto again = block;
        Search repeat;
        mine(again, repeat, 1000000);
        require(serialize(again.header) == serialize(block.header), "Fiksuotos antrastes PoW nedeterministinis");

        auto overspend = block;
        overspend.transactions = {first, second};
        overspend.header.root = txRoot(overspend.transactions);
        Search other;
        mine(overspend, other, 1000000);
        require(other.found && !accept(ledger, overspend).empty(), "Priimta lesu nepakankanti seka");

        auto duplicate = block;
        duplicate.transactions.push_back(duplicate.transactions.front());
        duplicate.header.root = txRoot(duplicate.transactions);
        Search duplicateSearch;
        mine(duplicate, duplicateSearch, 1000000);
        require(duplicateSearch.found && !accept(ledger, duplicate).empty(), "Priimtas dublikatas bloke");

        auto wrong = block;
        wrong.header.previousHash[0] = wrong.header.previousHash[0] == '0' ? '1' : '0';
        require(!accept(ledger, wrong).empty(), "Priimta neteisinga grandines nuoroda");
        wrong = block;
        wrong.transactions.front().id[0] = wrong.transactions.front().id[0] == '0' ? '1' : '0';
        require(!accept(ledger, wrong).empty(), "Priimta neteisinga saknis");
        wrong = block;
        do {
            ++wrong.header.nonce;
        } while (matchesDifficulty(hash(serialize(wrong.header)), Difficulty));
        require(!accept(ledger, wrong).empty(), "Priimtas netinkamas PoW");
        require(ledger.blocks.size() == 1 && ledger.state.balances == initial.balances
                && ledger.state.confirmed.empty(), "Atmestas blokas pakeite busena");

        require(accept(ledger, block).empty(), "Atmestas galiojantis nepilnas blokas");
        const auto& accepted = block.transactions.front();
        require(ledger.state.balances.at(a) == 100 - accepted.amount, "Blogas siuntejo balansas");
        require(ledger.state.balances.at(accepted.receiver) == initial.balances.at(accepted.receiver) + accepted.amount,
                "Blogas gavejo balansas");
        require(total(ledger.state.balances) == 350 && ledger.state.confirmed.size() == 1,
                "Pazeista lesu arba transakciju apskaita");
        require(!admit(accepted, ledger.state, {}).empty(), "Pakartotinai priimta patvirtinta transakcija");
        std::cout << "Visi v0.1 testai sekmingi.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
