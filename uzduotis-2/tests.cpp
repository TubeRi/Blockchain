#include "chain.hpp"

#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
void testMerkle() {
    using namespace chain;
    std::vector<Transaction> leaves(5);
    for (std::size_t i = 0; i < leaves.size(); ++i) {
        leaves[i].id = std::string(64, static_cast<char>('0' + i));
    }
    const auto left = hash(std::string(32, '\0') + std::string(32, '\x11'));
    const auto right = hash(std::string(32, '\x22') + std::string(32, '\x22'));
    const auto middle = hash(std::string(32, '\x22') + std::string(32, '\x33'));
    const auto last = hash(std::string(32, '\x44') + std::string(32, '\x44'));
    require(txRoot({}) == hash(""), "Neteisinga tuscio medzio saknis");
    require(txRoot({leaves[0]}) == leaves[0].id, "Neteisingas vienintelis lapas");
    require(txRoot({leaves[0], leaves[1]}) == left, "Dvieju lapu medis nesudetas is baitu");
    const auto pair = [](const std::string& a, const std::string& b) {
        std::string bytes;
        for (const auto* node : {&a, &b}) {
            for (std::size_t i = 0; i < node->size(); i += 2) {
                bytes.push_back(static_cast<char>(std::stoul(node->substr(i, 2), nullptr, 16)));
            }
        }
        return chain::hash(bytes);
    };
    require(txRoot({leaves[0], leaves[1], leaves[2]}) == pair(left, right),
            "Triju lapu medis nedubliuoja paskutinio lapo");
    require(txRoot(leaves) == pair(pair(left, middle), pair(last, last)),
            "Penkiu lapu medis nedubliuoja mazgo antrame lygyje");
    require(txRoot({leaves[1], leaves[0]}) != left, "Saknis nereaguoja i lapu tvarka");
}

void testDeferredPayment() {
    using namespace chain;
    const auto a = hash("A");
    const auto b = hash("B");
    const auto c = hash("C");
    auto ledger = start({{"A", a, 0}, {"B", b, 0}, {"C", c, 200}});
    const auto deferred = payment(a, b, 50, 1);
    require(admit(deferred, ledger.state, {}).empty(), "Laukiantis mokejimas nepriimtas i fonda");

    std::mt19937_64 rng(1701);
    require(candidate(ledger, {deferred}, rng).transactions.empty(),
            "Kandidatas itrauke mokejima be lesu");
    const auto funding = payment(c, a, 100, 2);
    auto block = candidate(ledger, {funding}, rng);
    Search fundingSearch;
    mine(block, fundingSearch, SearchLimit);
    require(fundingSearch.found && accept(ledger, block).empty(), "Finansavimo blokas nepriimtas");

    auto next = candidate(ledger, {deferred}, rng);
    require(next.transactions.size() == 1 && next.transactions.front().id == deferred.id,
            "Atidetas mokejimas netapo vykdomas gavus lesu");
    Search nextSearch;
    mine(next, nextSearch, SearchLimit);
    require(nextSearch.found && accept(ledger, next).empty(), "Atideto mokejimo blokas nepriimtas");
    require(ledger.blocks.size() == 3 && ledger.state.confirmed.size() == 2
            && ledger.state.balances.at(a) == 50 && ledger.state.balances.at(b) == 50
            && ledger.state.balances.at(c) == 100 && total(ledger.state.balances) == 200,
            "Neteisinga busena po atideto mokejimo");
}

void testCompetition() {
    using namespace chain;
    const auto a = hash("A");
    const auto b = hash("B");
    const auto c = hash("C");
    auto ledger = start({{"A", a, 100}, {"B", b, 50}, {"C", c, 200}});
    const auto initial = ledger.state;
    const auto first = payment(a, b, 70, 1);
    const auto second = payment(a, c, 60, 2);
    const auto changed = payment(a, b, 71, 1);
    require(txRoot({first, second}) != txRoot({changed, second}), "Saknis nereaguoja i pakeista mokejima");

    std::mt19937_64 rng(1701);
    auto race = makeCandidates(ledger, {first, second}, rng);
    std::set<std::string> alternatives;
    for (const auto& entry : race) {
        require(entry.block.transactions.size() == 1, "Kandidatas virsija balansa");
        require(entry.block.header.previousHash == hash(serialize(ledger.blocks.back().header)),
                "Kandidatai remiasi skirtingais blokais");
        alternatives.insert(entry.block.transactions.front().id);
    }
    require(alternatives.size() == 2, "Testui reikia skirtingu kandidatu");
    const auto winner = mineCandidates(race);
    require(winner.has_value(), "Nerastas laimetojas");
    for (std::size_t i = 0; i < race.size(); ++i) {
        const auto& search = race[i].search;
        require(search.attempts > 0, "Kandidatas liko be bandymu");
        if (search.found && i != *winner) {
            require(search.attempts > race[*winner].search.attempts
                    || (search.attempts == race[*winner].search.attempts && i > *winner),
                    "Neteisingai pasirinktas laimetojas");
        }
    }
    require(ledger.blocks.size() == 1 && ledger.state.balances == initial.balances
            && ledger.state.confirmed.empty(), "Kasimas pakeite patvirtinta busena");
    const auto& winnerBlock = race[*winner].block;
    require(accept(ledger, winnerBlock).empty(), "Laimetojas atmestas");
    const auto& tx = winnerBlock.transactions.front();
    require(ledger.state.confirmed == std::set<std::string>{tx.id}
            && ledger.state.balances.at(a) == 100 - tx.amount,
            "Pritaikytos nelaimejusio kandidato transakcijos");
    const auto& loser = tx.id == first.id ? second : first;
    require(ledger.state.balances.at(loser.receiver) == initial.balances.at(loser.receiver),
            "Pakeistas nelaimejusio kandidato gavejo balansas");

    auto empty = makeCandidates(ledger, {loser}, rng);
    require(!mineCandidates(empty), "Tuscias kandidatas neturi laimeti");
}
}

int main() {
    try {
        using namespace chain;
        testMerkle();
        testCompetition();
        testDeferredPayment();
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
        require(!admit(payment(a, b, -5, 3), initial, {}).empty(), "Fondas priima neigiama suma");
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
        mine(again, repeat, search.attempts - 1);
        require(!repeat.found && repeat.attempts == search.attempts - 1, "Nepaisyta pirmo biudzeto");
        mine(again, repeat, 1);
        require(repeat.found && repeat.attempts == search.attempts, "Paieska netesiama nuo kito nonce");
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
        Search wrongLinkSearch;
        mine(wrong, wrongLinkSearch, SearchLimit);
        require(wrongLinkSearch.found && !accept(ledger, wrong).empty(),
                "Priimta neteisinga nuoroda net su tinkamu PoW");
        wrong = block;
        wrong.transactions.front().id[0] = wrong.transactions.front().id[0] == '0' ? '1' : '0';
        require(!accept(ledger, wrong).empty(), "Priimta neteisinga saknis");
        wrong = block;
        wrong.transactions.front().amount++;
        require(!accept(ledger, wrong).empty(), "Priimta pakeista suma su senu ID");
        wrong = block;
        wrong.transactions.front().id = "xyz";
        require(!accept(ledger, wrong).empty(), "Priimtas netinkamas lapo formatas");
        wrong = block;
        --wrong.header.difficulty;
        require(!accept(ledger, wrong).empty(), "Priimtas sumazintas sudetingumas");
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
        std::cout << "Visi bendri teisingumo testai sekmingi.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
