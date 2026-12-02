# 2 užduotis – supaprastinta blokų grandinė v0.1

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
- `tx_root` yra pagal vykdymo tvarką sujungtų 64 simbolių transakcijų ID teksto maiša. Kiekvienas ID turi vienodą ir fiksuotą ilgį.
- Bloko maiša skaičiuojama iš `prev_hash|timestamp|version|tx_root|nonce|difficulty`. Serializuojami teksto baitai be galinės eilutės pabaigos. ASCII laukai taip pat yra galiojantis UTF-8.
- Genesis blokas turi 64 nulių `prev_hash`, tuščių baitų sekos maišą kaip `tx_root`, fiksuotą Unix laiko žymą `1792022400`, versiją `1`, `nonce=0` ir `difficulty=0`. Genesis yra aiški PoW išimtis. Kiekvieno paskesnio bloko laiko žyma padidinama viena sekunde, kad skaičiavimą būtų galima atkartoti.

## Kandidato sudarymas ir priėmimas

1. Į fondą priimamos struktūriškai tinkamos transakcijos. Patikrinami dalyviai, suma, perskaičiuotas ID ir pasikartojimai. Atmesta transakcija išvedama su priežastimi.
2. Kandidatui transakcijos tikrinamos atsitiktine tvarka be pasikartojimų. Kiekvienas tinkamas mokėjimas iš karto pritaikomas laikinoje būsenoje, kad kiti tos pačios sekos mokėjimai matytų atnaujintus balansus. Blokas turi iki 100 transakcijų, galutinis gali būti mažesnis.
3. PoW paieška pradeda nuo `nonce=0` ir jį didina, kol antraštės maiša prasideda bent trimis nuliais. Kiti antraštės laukai paieškos metu fiksuoti. Jei per 1 000 000 bandymų sprendimas nerandamas, programa sustoja ir išveda likučius.
4. Prieš priimant bloką iš naujo tikrinama grandinės nuoroda, antraštės parametrai, `tx_root`, perskaičiuotas PoW ir visi mokėjimai jų vykdymo tvarka. Tik po sėkmingos patikros blokas pridedamas, tikrieji balansai pakeičiami ir jo transakcijos pašalinamos iš fondo.
5. Nepakankamo balanso mokėjimai atidedami. Jei visas fondas peržiūrėtas ir nė vieno mokėjimo pritaikyti nepavyksta, ciklas baigiamas. Kiekviena fonde likusi transakcija išvedama su priežastimi.

## Patikra ir rezultatai

Automatiniai testai tikrina deterministinį ID ir PoW, maišos atitiktį 1 užduočiai, sekos numerio poveikį ID, nulį ir nežinomą gavėją, pakeistą ID, bendrą lėšų trūkumą vykdant kelis mokėjimus, pakartotinį ID fonde ir bloke, netinkamą grandinės nuorodą, šaknį ir PoW, būsenos išsaugojimą atmetus bloką, nepilno bloko priėmimą ir lėšų sumos išsaugojimą.

Vykdymas su `--small --seed 1701` priėmė bloką su dviem mokėjimais. A balansas pasikeitė iš 100 į 30, B iš 50 į 145, C iš 200 į 175. Mokėjimas iš A už 60 liko fonde. Nulinės sumos mokėjimas ir pakartotinis ID atmesti.

```text
Blokas #1 tx=2 timestamp=1792022401 version=1 difficulty=3 nonce=72 bandymai=73 kasimo_s=6.92e-05
  prev_hash=b67118e939c826b18eb2ada1b8f5328ef7c9ab7d92595e2cf85f138f5337ad0d
  tx_root=74bb0e3f0020ddc1aff14d08f24d459476d9be88521801cc39d2b506b7e43d45
  hash=0001c90724c51af0ee4c9420f00a2f931e8bbb88ca5447a8d0194958c70adce3
Suvestine: vartotojai=3 transakcijos=5 priimti_blokai=1 itraukta=2 atmesta=2 liko=1 pradine_suma=350 galutine_suma=350 laikas_s=0.0007328
```

| Scenarijus | Vartotojai | Sugeneruota | Priimti blokai be genesis | Įtraukta | Atmesta | Liko | Pradinė ir galutinė lėšų suma |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Mažasis | 3 | 5 | 1 | 2 | 2 | 1 | 350 |
| Pilnas, seed 1701 | 1 000 | 10 000 | 100 | 9 999 | 0 | 1 | 508 030 258 |

Pilname rinkinyje pradinės būsenos CSV turėjo 1 000 vartotojų įrašų ir antraštę. Konsolės laikai yra vieno vykdymo informacija. Greičio palyginimas šiame etape neatliktas.

## DI naudojimas

Šiai v0.1 naudotas „ChatGPT Codex“. Užklausta įgyvendinti 2 užduotį esamoje C++ repozitorijos šakoje `2uzd`, naudojant pirmos užduoties maišą, ir kol kas apsiriboti v0.1. DI padėjo sukurti grandinės modelį, patikras, testus ir dokumentaciją. Atlikti mažasis ir pilnas vykdymo bandymai bei automatiniai testai. Ši versija fiksuoja bazinę grandinę, o būsimos v0.3 palyginimo atskaita bus atskirai užfiksuota v0.2.
