# 2 užduotis – supaprastinta blokų grandinė v0.3

Individuali vieno proceso C++17 simuliacija. Programa sugeneruoja vartotojus bei transakcijas, sudaro kandidatus, ieško darbo įrodymo (PoW), tikrina blokus ir atnaujina balansus juos priėmusi.

## Paleidimas VS Code terminale

Atidaryk `Blockchain` repozitoriją ir jos `uzduotis-2` aplanke paleisk šias komandas. Reikia C++17 palaikančio `g++`. Papildomų bibliotekų nereikia.

```powershell
cd uzduotis-2
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp chain.cpp hash.cpp -o blockchain.exe

.\blockchain.exe --small --seed 1701 --snapshot small-balances.csv
.\blockchain.exe --seed 1701 --snapshot initial-balances.csv

g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic tests.cpp chain.cpp hash.cpp -o tests.exe
.\tests.exe
```

Be parametrų programa vykdo pilną scenarijų su seed `1701` ir įrašo `initial-balances.csv`. Parametru `--snapshot` galima nurodyti kitą failą. CSV turi antraštę `name,public_key,balance` ir išsaugomas prieš taikant transakcijas. Mažasis scenarijus naudoja fiksuotus vartotojus ir mokėjimus, o seed lemia jų atrankos tvarką. Pilnoje simuliacijoje seed taip pat lemia pradinius balansus ir mokėjimus. Abiem atvejais naudojamas `std::mt19937_64` ir apibrėžta atsitiktinio sveikojo skaičiaus atrankos procedūra. Laiko matavimas priklauso nuo kompiuterio, o blokų laiko žymos ir kasimo tvarka atkuriamos iš tų pačių duomenų.

## Duomenų modelis

| Objektas | Laukai ir taisyklės |
| --- | --- |
| Vartotojas | Vardas, unikalus 64 šešioliktainių simbolių `public_key` ir pradinis sveikasis balansas. Pilname rinkinyje sugeneruojama 1 000 vartotojų su balansais nuo 100 iki 1 000 000. `public_key` naudojamas kaip identifikatorius. |
| Transakcija | `sender`, `receiver`, teigiamas `amount`, unikalus generatoriaus `sequence` ir `transaction_id`. Dalyviai turi egzistuoti ir skirtis. Pilname rinkinyje generuojama 10 000 mokėjimų, kurių dydis nuo 1 iki 1 000. |
| Bloko antraštė | `prev_hash`, `timestamp`, `version`, `tx_root`, `nonce`, `difficulty`. Turinys – priimtų transakcijų sąrašas vykdymo tvarka. |
| Grandinės būsena | Vartotojų balansai, jau įtrauktų transakcijų ID aibė ir priimti blokai. Komisiniai ir kasimo atlygis nenaudojami, todėl bendra suma išlieka tokia pati. |

## Serializacija ir maiša

Maišos šaltinis – [1 užduoties `hash2.cpp` iš repozitorijos `TubeRi/Blockchain`, commit `eb3dabc`](https://github.com/TubeRi/Blockchain/blob/eb3dabc/hash2.cpp). Jos keturių 64 bitų šakų algoritmas su galutiniu maišymu perkeltas į šio aplanko `hash.cpp`. Išvestį sudaro 64 mažieji hex simboliai, išlaikant pradinius nulius.

- Transakcijos ID yra teksto `sender|receiver|amount|sequence` maiša. Į įvestį pats ID neįtraukiamas. Dalyvių ID reikšmėse leidžiama `0–9` ir `a–f`, todėl skirtukas `|` laukuose nepasirodo. Skaičiai užrašomi dešimtainiu formatu be tarpų, pliuso ar perteklinių pradinių nulių.
- `tx_root` yra Merkle medzio saknis. Lapai yra transakciju ID vykdymo tvarka. Vidinio mazgo ivestis yra kairiojo vaiko 32 baitai ir po ju desiniojo vaiko 32 baitai, abu iskoduoti is hex. Jei lygio gale lieka vienas mazgas, porai imama jo kopija. Vieno lapo saknis lygi to lapo ID. Tuscio medzio saknis yra tuscios baitu sekos maisa.
- Bloko maiša skaičiuojama iš `prev_hash|timestamp|version|tx_root|nonce|difficulty`. Serializuojami teksto baitai be galinės eilutės pabaigos. ASCII laukai taip pat yra galiojantis UTF-8.
- Genesis blokas turi 64 nulių `prev_hash`, tuščių baitų sekos maišą kaip `tx_root`, fiksuotą Unix laiko žymą `1792022400`, versiją `2`, `nonce=0` ir `difficulty=0`. Genesis yra aiški PoW išimtis. Kiekvieno paskesnio bloko laiko žyma padidinama viena sekunde, kad skaičiavimą būtų galima atkartoti.

## Validavimas ir penki kandidatai

1. **Fondas.** Tikrinami dalyvių identifikatoriai, jų egzistavimas, teigiama sveikoji suma, perskaičiuotas transakcijos ID ir pasikartojimai fonde bei grandinėje. Struktūriškai netinkamos transakcijos atmetamos su priežastimi. Priėmimas į fondą lėšų nerezervuoja.
2. **Kandidato sudarymas.** Tam pačiam ankstesniam blokui sudaromi penki kandidatai. Kiekvienas pradeda nuo atskiros patvirtintos būsenos kopijos ir peržiūri fondą atsitiktine tvarka be pasikartojimų. Tinkami mokėjimai pritaikomi kopijai iš eilės. Todėl iš turimų 100 vienetų vienas kandidatas negali išleisti ir 70, ir 60. Vienam kandidatui leidžiama iki 100 mokėjimų. Skirtingi kandidatai gali turėti tas pačias transakcijas.
3. **PoW paieška.** Kandidatai tikrinami nuosekliai nuo pirmojo iki penktojo. Kiekvienam netuščiam kandidatui per raundą skiriama iki 1 024 bandymų. Jei visas raundas nesėkmingas, kitame raunde tęsiama nuo tolesnio kiekvieno kandidato `nonce`. Sudėtingumas fiksuotas ties `3`. Bendra vieno kandidato riba yra 1 000 000 bandymų. Konsolėje pateikiamas kiekvieno kandidato bandymų skaičius, kasimo laikas ir rezultatas.
4. **Laimėtojas.** Po pirmo raundo, kuriame rastas bent vienas PoW, laimi kandidatų mažiausią bendrą bandymų skaičių turintis sprendimas. Esant lygiosioms, laimi mažesnio numerio kandidatas. Iš naujo tikrinama grandinės nuoroda, laiko žyma, versija, transakcijų skaičius, Merkle šaknis, PoW ir visi mokėjimai. Tik po sėkmingos patikros blokas pridedamas, tikrieji balansai atnaujinami, o laimėjusio bloko transakcijos pašalinamos iš fondo.
5. **Atidėjimas ir sustabdymas.** Lėšų stokojantys mokėjimai lieka fonde ir gali būti įtraukti vėliau. Nelaimėjusių kandidatų būsena nepanaudojama. Kito aukščio kandidatai kuriami iš naujos patvirtintos būsenos. Pasiekus bandymų ribą arba kai fondas neturi tinkamų mokėjimų, programa sustoja ir išveda likučius su priežastimis.

Visi kandidatai kuriami ir kasami viename procese. Viena programa turi vienintelę patvirtintą būseną ir pagal nustatytą taisyklę pasirenka vieną bloką. P2P tinklas, mazgų tarpusavio susitarimas ir grandinės persitvarkymas nemodeliuojami.

## Bendras teisingumo testų rinkinys

| Scenarijus | Laukiama savybė | v0.2 | v0.3 |
| --- | --- | --- | --- |
| Galiojantis mokėjimas ir nepilnas blokas | Balansai teisingi, lėšų suma nekinta, mokėjimas įtraukiamas vieną kartą. | Praėjo | Praėjo |
| Nežinomas gavėjas, nulinė ar neigiama suma, pakeistas ID | Fondas atmeta netinkamas transakcijas. | Praėjo | Praėjo |
| Du mokėjimai iš vieno balanso | Kandidatas vykdo mokėjimus eilės tvarka, blokas su bendrai neįvykdoma seka atmetamas. | Praėjo | Praėjo |
| Pasikartojantis ID fonde, bloke arba grandinėje | Pakartotinis įskaitymas negalimas. | Praėjo | Praėjo |
| Pakeistas turinys, neteisingas `prev_hash`, netinkamas PoW arba sumažintas sudėtingumas | Blokas atmetamas nepakeitus būsenos. Papildomai patikrinta, kad galiojantis PoW nepadaro netinkamo `prev_hash` priimtino. | Praėjo | Praėjo |
| Merkle medis su 0, 1, 2, 3 ir 5 lapais | Tikrinamas dvejetainis vaikų kodavimas, nelyginio mazgo dubliavimas ir transakcijų turinio bei tvarkos poveikis šakniai. | Praėjo | Praėjo |
| Penki kandidatai ir bandymų biudžetas | Kandidatai remiasi tuo pačiu ankstesniu bloku, PoW paieška tęsiasi nuo kito `nonce`, tik laimėtojas paveikia būseną. | Praėjo | Praėjo |
| Atidėtas mokėjimas tarp dviejų blokų | A su nuliniu balansu negali sumokėti B 50. Priėmus atskirą bloką su C → A mokėjimu už 100, atidėtas mokėjimas priimamas kitame bloke. Galutiniai A, B ir C balansai yra 50, 50 ir 100. | Praėjo | Praėjo |

## Trijų versijų palyginimas

| Sritis | v0.1 | v0.2 | v0.3 |
| --- | --- | --- | --- |
| Git atskaita | `e04ed1e2444f4228a1e2294dfb0b4b604fababbc` | `c74751c9254b9b77b66e2f2b99410366e47e5043` | Ši projekto versija |
| Transakcijų šaknis | Sujungtų transakcijų ID teksto maiša. | Merkle medis, vidiniuose mazguose maišomi iš hex atkurti baitai. | Tas pats Merkle formatas. |
| Bloko formato numeris | `1`. | `2`. | `2`, nes v0.3 nekeičia bloko formato. |
| PoW ir atranka | Kasamas vienas kandidatas, pradžia nuo `nonce=0`, reikia bent trijų pradinių hex nulių. | Penki kandidatai, po 1 024 bandymus per raundą ir iki 1 000 000 vienam kandidatui. Laimi mažiausiai bandymų turintis sprendimas, lygiąsias lemia kandidato numeris. | Tas pats kasimas ir laimėtojo taisyklė. |
| Validavimas | Tikrinamas fondas, kandidato balansai ir visas blokas prieš jį priimant. | Papildomai tikrinama Merkle šaknis, kandidatų būsenos viena nuo kitos izoliuotos. | Finansinė patikra naudojama ir vykdant mokėjimą, ir aiškinant, kodėl jis liko fonde. Atskirti formato versijos ir sudėtingumo pranešimai, klaidose rodoma transakcijos vieta bloke. |
| Testai | Tos versijos baziniai testai. | Merkle, penkių kandidatų ir papildomi neigiami testai. | Didesnė testų aprėptis su atidėtu mokėjimu ir netinkama bloko nuoroda iškasus tinkamą PoW. |

### Atkūrimas ir palyginimo ataskaita

Iš repozitorijos šaknies VS Code PowerShell terminale paleisk:

```powershell
powershell -NoProfile -File .\uzduotis-2\compare.ps1
```

[compare.ps1](compare.ps1) išskleidžia fiksuotas v0.1 ir v0.2 versijas iš Git istorijos į laikiną aplanką, o v0.3 ima iš dabartinio katalogo. Visoms naudoja `g++`, C++17 ir tas pačias kompiliavimo parinktis. v0.1 vykdomi jos originalūs testai. v0.2 ir v0.3 kompiliuojamas **tas pats** dabartinis `tests.cpp` su atitinkamos versijos grandinės kodu. Abiem scenarijams naudojamas seed `1701`, tos pačios pradinių balansų bei transakcijų generavimo taisyklės ir `difficulty = 3`. Skriptas išsaugo testų žurnalus, konsolės išvestis ir pradinių balansų CSV.

v0.2 ir v0.3 išvestys lyginamos eilutė po eilutės pašalinus kasimo bei bendro laiko rodmenis, CSV kelią ir naują balanso detalę. Pradinių balansų CSV palyginami pagal failų maišas. Naujas balanso pranešimas tikrinamas atskirai mažajame scenarijuje. Palyginimas atliktas „Windows“ aplinkoje su MSYS2 `g++ 15.2.0`.

| Rodiklis | v0.1 | v0.2 | v0.3 |
| --- | ---: | ---: | ---: |
| Mažasis scenarijus, įtraukta / atmesta / liko iš 5 įrašų | 2 / 2 / 1 | 2 / 2 / 1 | 2 / 2 / 1 |
| Mažasis scenarijus, galutiniai A / B / C balansai | 30 / 145 / 175 | 40 / 75 / 235 | 40 / 75 / 235 |
| Mažasis scenarijus, lėšų suma prieš ir po | 350 | 350 | 350 |
| Pilnas scenarijus, priimti blokai be genesis | 100 | 100 | 100 |
| Pilnas scenarijus, įtraukta / atmesta / liko iš 10 000 įrašų | 9 999 / 0 / 1 | 9 999 / 0 / 1 | 9 999 / 0 / 1 |
| Pilnas scenarijus, iškasti arba tikrinti kandidatai | 100 | 500 | 500 |
| Pilnas scenarijus, lėšų suma prieš ir po | 508 030 258 | 508 030 258 | 508 030 258 |

v0.1 mažajame scenarijuje įtraukia A mokėjimą B už 70. v0.2 ir v0.3 laimėjęs kandidatas įtraukia A mokėjimą C už 60. Abiem atvejais C mokėjimas B už 25 įtraukiamas, o kitas A mokėjimas lieka fonde. Skirtumą lemia kandidato atranka, o bendra lėšų suma išlieka 350.

v0.2 ir v0.3 mažajame scenarijuje penki kandidatai iš viso atliko 4 140 PoW bandymų. Pilname scenarijuje 500 kandidatų atliko 551 754 bandymus. Tarp v0.2 ir v0.3 sutapo kandidatų laimėtojai, bandymų skaičiai, visi blokų hash ir Merkle šaknys, pradinių balansų CSV bei transakcijų suvestinės. v0.3 pagerina diagnostiką ir testų aprėptį. Spartos pagerėjimas nevertintas.

### v0.3 konsolės pavyzdys

```text
Kandidatas #2 blokui #1 tx=2 bandymai=44 kasimo_s=4.49e-05 pow=taip laimetojas=taip
Blokas #1 tx=2 timestamp=1792022401 version=2 difficulty=3 nonce=43 bandymai=44 kasimo_s=4.49e-05
  prev_hash=e0a73fda0463ea11473ad745533f8e23506d886e4f054aaaa3f10f891415070e
  tx_root=f07c0c7558dd9d79e8cfd039f815f7638c3e4a70659d71e70a881152a9a730a5
  hash=000fd4d2d7e9386559f78bbcc99a77e6f0291d151abc7e40d5071c9ec5a57d97
Liko fonde #1 56abf4ae5d00457bf146c24ae475f64b2b6730c8ad26661a83bf8fdf21488ba2: nepakanka lesu (turima=40, reikia=70)
```

Kasimo laikai pavyzdyje iliustraciniai. Tikrinami duomenys atkartojami naudojant nurodytą seed.

## DI naudojimas ir sprendimai

Darbas individualus. Naudotas įrankis – „ChatGPT Codex“, 2026-12-02. DI naudotas kuriant v0.1 ir v0.2, taip pat atskirame v0.3 tobulinimo etape. v0.2 atskaita užfiksuota prieš v0.3 pakeitimus.

| Etapas | Užklausa ir atliktas darbas |
| --- | --- |
| v0.1 | „sukuriau nauja brancha 2uzd, atlik 2uzd mano naujame branche“, patikslinta „Kol kas atlik tik v0.1“. Sukurta C++ vieno proceso grandinė, integruota 1 užduoties maiša, pridėtas mažasis scenarijus ir baziniai testai. |
| v0.2 | „gerai, dabar atlik v0.2“. Pridėtas Merkle medis, išplėstas validavimas, įgyvendinta penkių kandidatų paieška ir patikrintas determinizmas. |
| v0.3 | „2zud v0.2 jau yra pushinta mano git repo, taliau pilnai atlik v0.3 versija, detaliai aprasyk ir palygink visu versiju veikimus readme faile“. Užfiksuota atskaita ir pasirinktos dvi kryptys: validavimo diagnostika bei teisingumo testų aprėptis. |

- **Priimta diagnostikos kryptis.** `chain.cpp` bendra finansinė patikra naudojama vykdant mokėjimą ir aiškinant likutį fonde. Klaidoje pateikiamos turima ir reikalinga suma, o atmetant transakciją bloke pateikiama jos pozicija. Bloko versijai ir sudėtingumui pateikiami atskiri pranešimai. Mažasis bandymas patvirtino pranešimą `turima=40, reikia=70`, o bendras palyginimas patvirtino tą pačią grandinės eigą.
- **Priimta testų kryptis.** `tests.cpp` papildytas atidėto mokėjimo scenarijumi ir neteisingos grandinės nuorodos bandymu, kai kandidatas turi galiojantį PoW. `compare.ps1` tą patį testų rinkinį paleidžia su v0.2 ir v0.3 bei palygina išvestis. Abi versijos praėjo papildytus testus, todėl tai dokumentuoja esamų taisyklių aprėpties pagerėjimą.
- **Atidėta kasimo optimizavimo kryptis.** Šiame etape nepakeistas antraštės maišos skaičiavimas. Spartos teiginiui reikėtų atskiro fiksuotų kandidatų matavimo bent penkis kartus, pateikiant vidurkį ir sklaidą.

Naudoti šaltiniai – 2 užduoties aprašas ir anksčiau sukurta 1 užduoties maišos funkcija, susieta skiltyje apie serializaciją. Papildomų bibliotekų į projektą neįtraukta. Simuliacija naudoja sąskaitų modelį ir nuoseklų kasimą. Merkle bei PoW testai tikrina mokomojo modelio taisykles ir nesuteikia saugumo garantijų naudojant realias lėšas.
