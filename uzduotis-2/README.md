# 2 užduotis – supaprastinta blokų grandinė

## Įvadas

Šio darbo tikslas – C++17 kalba sumodeliuoti, kaip mokėjimai patenka į blokų grandinę. Programa sugeneruoja vartotojus ir transakcijas, atrenka tinkamus mokėjimus, ieško darbo įrodymo (PoW) ir atnaujina balansus priėmusi bloką. Simuliacija vyksta viename procese ir turi vieną patvirtintą grandinę.

## Versijos

| Versija | Kas įgyvendinta |
| --- | --- |
| **v0.1** | Sukurta bazinė grandinė su pradiniu (genesis) bloku, vartotojais ir transakcijų fondu. Kiekvienam naujam blokui sudaromas vienas kandidatas. Transakcijų šaknis apskaičiuojama maišant sujungtus transakcijų ID. Kandidatas kasamas ir prieš priėmimą patikrinamas. Antraštės versija – 1. |
| **v0.2** | Transakcijų šakniai skaičiuoti įdiegtas Merkle medis. Kiekvienam naujam blokui sudaromi penki kandidatai, kurių PoW paieška vyksta raundais. Kandidatai vertina mokėjimus atskirose būsenos kopijose. Išplėsti Merkle medžio, kasimo ir blokų atmetimo testai. Antraštės versija – 2. |
| **v0.3** | Patikslinti validavimo pranešimai ir išplėsti testai. Fonde likus mokėjimui dėl lėšų trūkumo, rodoma turima ir reikalinga suma. Atmetant transakciją bloke nurodoma jos pozicija, o netinkamai antraštės versijai ir sudėtingumui pateikiami atskiri pranešimai. Antraštės versija – 2. |

[v0.1 kodas](https://github.com/TubeRi/Blockchain/tree/e04ed1e2444f4228a1e2294dfb0b4b604fababbc/uzduotis-2) · [v0.2 kodas](https://github.com/TubeRi/Blockchain/tree/c74751c9254b9b77b66e2f2b99410366e47e5043/uzduotis-2)

## Paleidimas

Reikia C++17 palaikančio `g++`. Toliau pateiktos komandos skirtos VS Code „PowerShell“ terminalui, atidarytam repozitorijos šaknyje.

```powershell
git switch 2uzd
cd uzduotis-2
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp chain.cpp hash.cpp -o blockchain.exe

.\blockchain.exe --small --seed 1701 --snapshot small-balances.csv
.\blockchain.exe --seed 1701 --snapshot initial-balances.csv
```

- **Mažasis scenarijus** naudoja tris vartotojus ir penkis mokėjimų įrašus. Tarp jų yra nulinės sumos mokėjimas, pasikartojantis įrašas ir du mokėjimai, kuriems kartu neužtenka siuntėjo lėšų.
- **Pilnas scenarijus** generuoja 1 000 vartotojų ir 10 000 mokėjimų. Jis vykdomas ir paleidus programą be argumentų.
- **`--seed`** nustato generatoriaus pradinę reikšmę. Numatytasis seed yra `1701`. Kartojant tą patį scenarijų su tuo pačiu seed atkuriami tie patys duomenys ir blokų atrankos eiga.
- **`--snapshot`** nurodo pradinių balansų CSV kelią. Failas su laukais `name,public_key,balance` išsaugomas prieš vykdant mokėjimus.

Testų paleidimas iš `uzduotis-2` aplanko:

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic tests.cpp chain.cpp hash.cpp -o tests.exe
.\tests.exe
```

## Projekto failai

| Failas | Turinys ir paskirtis |
| --- | --- |
| [main.cpp](main.cpp) | Perskaito komandinės eilutės argumentus, paruošia mažojo arba pilno scenarijaus įvestį ir perduoda ją funkcijai `chain::run`. |
| [chain.hpp](chain.hpp) | Apibrėžia vartotojo, transakcijos, bloko, grandinės būsenos ir kandidato struktūras, bendras konstantas bei funkcijų deklaracijas. |
| [chain.cpp](chain.cpp) | Generuoja duomenis, kuria genesis bloką, tvarko fondą, skaičiuoja Merkle šaknį, kasdamas ieško PoW, tikrina ir priima blokus bei išveda suvestinę. |
| [hash.cpp](hash.cpp) | Įgyvendina pirmoje užduotyje sukurtą 256 bitų maišos funkciją, kurią grandinės kodas kviečia skaičiuodamas ID, Merkle medžio mazgus ir blokų maišas. |
| [tests.cpp](tests.cpp) | Kuria kontroliuojamas būsenas ir tikrina, ar priimant bei atmetant transakcijas ir blokus laikomasi taisyklių. |
| [compare.ps1](compare.ps1) | Iš Git istorijos atkuria v0.1 ir v0.2, sukompiliuoja visas tris versijas, paleidžia testus ir palygina scenarijų rezultatus. |
| [.gitignore](.gitignore) | Nurodo Git ignoruoti vykdomuosius failus ir du paleidimo pavyzdžiuose naudojamus balansų CSV failus. |

## Duomenų modelis

| Objektas | Duomenys |
| --- | --- |
| Vartotojas | Vardas, unikalus 64 šešioliktainių simbolių identifikatorius `public_key` ir sveikasis balansas. Pilname scenarijuje pradinis balansas yra nuo 100 iki 1 000 000. |
| Transakcija | Siuntėjas, gavėjas, suma, sekos numeris ir transakcijos ID. Sugeneruotų mokėjimų sumos pilname scenarijuje yra nuo 1 iki 1 000. |
| Blokas | Antraštė su laukais `prev_hash`, `timestamp`, `version`, `tx_root`, `nonce` ir `difficulty`, taip pat transakcijų sąrašas jų vykdymo tvarka. |
| Grandinė | Priimtų blokų sąrašas, patvirtinti balansai ir jau įtrauktų transakcijų ID aibė. |
| Transakcijų fondas | Priimti mokėjimai, kurie dar neįtraukti į grandinę. |

Genesis blokas pradedamas nuo 64 nulių `prev_hash`, tuščios įvesties maišos vietoje transakcijų šaknies, fiksuotos laiko žymos ir nulinio sudėtingumo. Jis nekasamas. Kiekvieno paskesnio bloko laiko žyma padidinama viena sekunde. Mokėjimai perkelia lėšas iš vieno balanso į kitą, todėl bendra suma išlieka pastovi.

## Maišos funkcija

Į grandinę perkelta patobulinta pirmos užduoties funkcija iš [`hash2.cpp`](https://github.com/TubeRi/Blockchain/blob/eb3dabc/hash2.cpp). Ji apdoroja kiekvieną baitą keturiose 64 bitų būsenose, naudodama XOR ir daugybą. Apdorojus įvestį, du galutinio maišymo raundai susieja būsenas. Rezultatas – 256 bitų maiša, išvedama kaip 64 mažieji šešioliktainiai simboliai.

- Transakcijos ID skaičiuojamas iš `sender|receiver|amount|sequence`.
- Bloko maiša skaičiuojama iš `prev_hash|timestamp|version|tx_root|nonce|difficulty`. Keičiant `nonce` gaunamos naujos maišos PoW paieškai.
- Merkle medžio vidiniai mazgai skaičiuojami maišant dviejų vaikų dvejetainius duomenis.

## Merkle medis

Nuo v0.2 transakcijų ID tampa Merkle medžio lapais. Lapai išdėstomi ta pačia tvarka, kuria mokėjimai vykdomi bloke. Kiekvienas 64 simbolių ID dekoduojamas į 32 baitus. Tėvinis mazgas gaunamas sujungus kairiojo ir dešiniojo vaiko baitus ta tvarka ir apskaičiavus jų maišą. Jei lygyje lieka neporinis mazgas, porai imama jo kopija.

Skaičiavimas kartojamas, kol lieka viena reikšmė, kuri įrašoma antraštėje kaip `tx_root`. Vieno lapo šaknis yra pats transakcijos ID, o tuščio sąrašo šaknis – tuščios įvesties maiša. Priimant bloką šaknis perskaičiuojama iš pateikto transakcijų sąrašo. Atskirai perskaičiuojami transakcijų ID, kad būtų patikrintas kiekvieno mokėjimo turinys.

## Trys tikrinimo etapai

1. **Priėmimas į fondą.** Tikrinamas dalyvių ID formatas, jų egzistavimas, ar siuntėjas skiriasi nuo gavėjo, ar suma teigiama ir ar perskaičiuotas transakcijos ID sutampa. Pasikartojantys fondo arba grandinės įrašai atmetami. Šiame etape lėšos nerezervuojamos.
2. **Kandidato sudarymas.** Mokėjimai vykdomi kandidato būsenos kopijoje. Kiekvienas priimtas mokėjimas iš karto pakeičia kopijos balansus, todėl kitas mokėjimas tikrinamas pagal likusias lėšas. Pavyzdžiui, iš 100 vienetų viename kandidate negalima sumokėti ir 70, ir 60. Dėl lėšų trūkumo praleistas mokėjimas gali likti fonde ir patekti į vėlesnį bloką.
3. **Iškasto bloko priėmimas.** Tikrinama ankstesnio bloko maiša, antraštės versija, laiko žyma, sudėtingumas, transakcijų skaičius, ID formatas, Merkle šaknis ir PoW. Visi mokėjimai pakartotinai vykdomi grandinės būsenos kopijoje ir patikrinama bendra lėšų suma. Tik sėkmingai patikrinus bloką, jis pridedamas prie grandinės, patvirtinami nauji balansai ir iš fondo pašalinamos įtrauktos transakcijos.

## Penki kandidatai kitam blokui

Nuo v0.2 kiekvienam naujam blokui sudaromi penki kandidatai, kurie nurodo tą patį paskutinį patvirtintą bloką. Kiekvienas kandidatas peržiūri fondą pseudatsitiktine tvarka ir gali įtraukti iki 100 tinkamų mokėjimų. Skirtingi kandidatai gali pasirinkti tas pačias transakcijas.

1. Netušti kandidatai kasami nuosekliai. Kiekvienas gauna iki 1 024 bandymų per raundą ir pradeda nuo `nonce=0`.
2. Galiojanti bloko maiša prasideda trimis šešioliktainiais nuliais. Jei nė vienas kandidatas raunde neranda tokios maišos, kitame raunde kiekvienas tęsia nuo kito savo `nonce`. Riba – 1 000 000 bandymų vienam kandidatui.
3. Pirmame sėkmingame raunde laimi PoW radęs kandidatas, kuriam iš viso prireikė mažiausiai bandymų. Jei bandymų skaičius vienodas, laimi mažesnio numerio kandidatas. Jo blokas perduodamas galutinei patikrai.

## v0.2 ir v0.3 palyginimas

Iš repozitorijos šaknies galima paleisti abiejų scenarijų ir visų trijų versijų palyginimą:

```powershell
powershell -NoProfile -File .\uzduotis-2\compare.ps1
```

Skriptas v0.1 tikrina jos originaliais testais, o v0.2 ir v0.3 paleidžia tą patį dabartinį testų rinkinį. Jis patikrina mokėjimų vykdymą, pasikartojimų atmetimą, Merkle šaknį su 0, 1, 2, 3 ir 5 lapais, kandidatų kasimo biudžetą, atidėto mokėjimo vykdymą vėlesniame bloke ir klaidingos grandinės nuorodos atmetimą net esant galiojančiam PoW.

| Rodiklis naudojant seed `1701` | v0.2 | v0.3 |
| --- | ---: | ---: |
| Mažasis scenarijus: įtraukta / atmesta / liko fonde | 2 / 2 / 1 | 2 / 2 / 1 |
| Mažasis scenarijus: galutiniai A / B / C balansai | 40 / 75 / 235 | 40 / 75 / 235 |
| Pilnas scenarijus: priimti blokai be genesis | 100 | 100 |
| Pilnas scenarijus: įtraukta / atmesta / liko fonde | 9 999 / 0 / 1 | 9 999 / 0 / 1 |
| Pilnas scenarijus: bendra lėšų suma prieš ir po | 508 030 258 | 508 030 258 |

Palyginime sutapo abiejų versijų pradiniai balansai, blokų maišos, Merkle šaknys, laimėtojai ir bandymų skaičiai. v0.3 atskirai patikrintas pranešimas apie fonde likusį mokėjimą, kai siuntėjas turi 40 vienetų, o mokėjimui reikia 70.

## Sparta

Programa išveda kandidato kasimo laiką sekundėmis (`kasimo_s`) ir bendrą simuliacijos laiką (`laikas_s`). Į bendrą laiką įeina ir pradinių balansų įrašymas, kandidatų sudarymas, tikrinimas bei rezultatų išvedimas. Vertinant bendrą PoW laiką reikia sudėti kandidatų eilučių laikus. Priimto bloko eilutėje laimėtojo kasimo laikas pateikiamas dar kartą.

| Scenarijus | Kandidatų eilutės v0.2 ir v0.3, kiekvienai versijai | PoW bandymai kiekvienai versijai |
| --- | ---: | ---: |
| Mažasis | 5 | 4 140 |
| Pilnas | 500 | 551 754 |

Vieno paleidimo su seed `1701` metu užfiksuotas bendras simuliacijos laikas:

| Scenarijus | v0.1 | v0.2 | v0.3 |
| --- | ---: | ---: | ---: |
| Mažasis | 0,80 ms | 4,66 ms | 4,90 ms |
| Pilnas | 0,655 s | 1,483 s | 1,310 s |

Bandymų skaičiai parodo PoW darbo apimtį. Vienas matavimas parodo konkretaus paleidimo trukmę. Vykdymo laikai priklauso nuo kompiuterio, todėl palyginimo skriptas juos išsaugo žurnaluose, o tikrindamas rezultatų sutapimą pašalina. Spartos pagerėjimas atskiru kartotinių matavimų bandymu nevertintas.

## Išvados

v0.1 įgyvendino pagrindinį ciklą nuo transakcijos pateikimo iki bloko priėmimo. v0.2 pridėjo Merkle medį ir penkių kandidatų atranką. v0.3 tiksliau paaiškina, kodėl mokėjimas lieka fonde arba blokas atmetamas, o papildyti testai patikrina daugiau ribinių atvejų. Pilname scenarijuje v0.2 ir v0.3 priėmė po 100 blokų ir įtraukė po 9 999 mokėjimus. Pradinė ir galutinė lėšų suma sutapo.

## DI naudojimas

„ChatGPT Codex“ buvo naudojamas kuriant visas tris versijas – v0.1, v0.2 ir v0.3. DI padėjo įgyvendinti grandinės logiką, parengti ir atlikti testus, parašė bandymų rezultatų bei versijų skirtumų analizę.
