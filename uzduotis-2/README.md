# 2 užduotis – supaprastinta blokų grandinė v0.2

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

## Patikra ir rezultatai

| Testas | Patikrinta savybė |
| --- | --- |
| Galiojantis mokėjimas ir nepilnas blokas | Teisingi balansai, ta pati bendra lėšų suma, vienas įskaitymas. |
| Nežinomas gavėjas, nulinė ar neigiama suma, pakeistas ID | Fondas atmeta netinkamas transakcijas. |
| Du mokėjimai iš vieno balanso | Kandidatas nevykdo abiejų mokėjimų, jei jų suma viršija balansą. Blokas su tokia seka atmetamas. |
| Dublikatas fonde, bloke arba grandinėje | Pakartotinis įskaitymas negalimas. |
| Pakeistas turinys, `prev_hash`, netinkamas PoW ar sumažintas sudėtingumas | Blokas atmetamas ir patvirtinta būsena išlieka tokia pati. |
| Merkle medis su 0, 1, 2, 3 ir 5 lapais | Patikrintas dvejetainis vaikų kodavimas, nelyginio mazgų skaičiaus tvarkymas, tvarkos ir transakcijos pakeitimo poveikis. |
| Penki kandidatai ir bandymų biudžetas | Patikrinta bendra ankstesnio bloko nuoroda, paieškos tęsimas nuo kito `nonce`, laimėtojo taisyklė ir nelaimėjusių kandidatų būsenų atskyrimas. |

Mažajame pavyzdyje su seed `1701` kandidatas Nr. 2 laimėjo po 44 bandymų. Po bloko priėmimo A turėjo 40, B – 75, C – 235 vienetus. Fonde liko vienas mokėjimas dėl lėšų stokos.

```text
Kandidatas #2 blokui #1 tx=2 bandymai=44 kasimo_s=4.49e-05 pow=taip laimetojas=taip
Blokas #1 tx=2 timestamp=1792022401 version=2 difficulty=3 nonce=43 bandymai=44 kasimo_s=4.49e-05
  prev_hash=e0a73fda0463ea11473ad745533f8e23506d886e4f054aaaa3f10f891415070e
  tx_root=f07c0c7558dd9d79e8cfd039f815f7638c3e4a70659d71e70a881152a9a730a5
  hash=000fd4d2d7e9386559f78bbcc99a77e6f0291d151abc7e40d5071c9ec5a57d97
```

| Scenarijus | Vartotojai | Sugeneruota | Blokai be genesis | Įtraukta | Atmesta | Liko | Pradinė ir galutinė suma |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Mažasis | 3 | 5 | 1 | 2 | 2 | 1 | 350 |
| Pilnas, seed 1701 | 1 000 | 10 000 | 100 | 9 999 | 0 | 1 | 508 030 258 |

Pilname bandyme 500 kandidatų iš viso atliko 551 754 PoW bandymus. Viename matavime kandidatų kasimo laikų suma buvo apie 0,56 s, o visas vykdymas truko apie 1,42 s. Du pilni paleidimai su tuo pačiu seed turėjo identiškus pradinius balansus, kandidatų rezultatus ir blokų maišas. Laiko rodmenys priklauso nuo aplinkos. Greičio palyginimas šiame etape neatliktas.

## Versijos ir DI naudojimas

v0.1 atskaitos commitas yra `e04ed1e`. Jame įgyvendinta bazinė grandinė su transakcijų ID junginio maiša ir vienu kandidatu. Kuriant v0.1 naudotas „ChatGPT Codex“.

v0.2 užklausa „gerai, dabar atlik v0.2“ pateikta „ChatGPT Codex“ 2026-12-02. Įgyvendintas Merkle medis, išplėstos bloko patikros, pridėta penkių kandidatų nuosekli paieška ir teisingumo testai. Pakeitimai tikrinti automatiniu testų rinkiniu, mažuoju pavyzdžiu ir dviem pilnais vykdymais. Šį variantą reikia užfiksuoti kaip v0.2 prieš pradedant v0.3 palyginimą.
