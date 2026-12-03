# 1 užduotis – nuosavas maišos generatorius

Individualus bei naudojant AI pagalba 256 bitų maišos algoritmas naudojant C++. Programos paskirtis – iš teksto arba failo baitų apskaičiuoti 256 bitų maišos reikšmę. Darbe paliktos dvi versijos, kad būtų galima pamatyti, kaip galutinis maišymas paveikė avalanšo efektą.

| Failas | Paskirtis |
| --- | --- |
| [hash.cpp](hash.cpp) | Pradinė versija su keturiomis FNV-1a principu veikiančiomis 64 bitų šakomis. |
| [hash2.cpp](hash2.cpp) | Su DI pagalba patobulinta tos pačios programos versija su dviem galutinio maišymo raundais. |
| [file.txt](file.txt) | Faile pateiktos įvesties pavyzdys. |

## Kompiliavimas ir paleidimas

Reikalingas C++17 palaikantis kompiliatorius. Su „MinGW“ kompiliatoriumi ir „PowerShell“ abi versijas galima paleisti taip:

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -pedantic hash.cpp -o hash.exe
g++ -std=c++17 -O2 -Wall -Wextra -pedantic hash2.cpp -o hash2.exe

.\hash.exe file.txt
.\hash2.exe file.txt

'hello world' | .\hash2.exe
```


Kai nurodomas failo kelias, programa atidaro failą dvejetainiu režimu ir maišo jo baitus. Kai argumento nėra, programa skaito iš standartinės įvesties iki srauto pabaigos. Eigoje siunčiamas tekstas gali turėti eilutės pabaigos simbolių, priklausomai nuo naudojamos komandos ir aplinkos. Lyginant abi versijas verta perduoti tą patį failą, kad įvesties baitai sutaptų.

Sėkmingai įvykdyta programa išveda vieną eilutę su 64 mažosiomis šešioliktainėmis raidėmis ir skaitmenimis, įskaitant pradinius nulius. Tuščia įvestis taip pat turi apibrėžtą maišą. Jei failo nepavyksta atidaryti arba įvestis viršija 100 MiB, programa pateikia klaidos pranešimą ir baigia darbą su kodu `1`.

## Pradinė versija

Maišos funkcija deterministinė. Ta pati programos versija iš tų pačių įvesties baitų visada apskaičiuoja tą pačią reikšmę. Skaičiavimo metu nenaudojamas nei laikrodis, nei atsitiktinių skaičių generatorius.

Pradinė versija per kiekvieną įvesties baitą atnaujina keturias nepriklausomas 64 bitų būsenas. Kiekviena šaka turi atskirą pradinę reikšmę ir daugybos konstantą. Baitas įmaišomas operacija XOR, po kurios atliekama daugyba:

```cpp
lanes[i] ^= byte;
lanes[i] *= PRIME[i];
```

Skaičiuojama naudojant `uint64_t`, todėl daugybos rezultatas skaičiuojamas moduliu 2⁶⁴. Apdorojus visus baitus, kiekviena iš keturių būsenų užrašoma 16 šešioliktainių simbolių ir visos keturios sujungiamos į vieną 64 simbolių reikšmę.

Pradinėje versijoje pakeitus bitą įvesties pradžioje, jo poveikis gali sklisti per vėliau apdorojamus baitus. Pasikeitus paskutiniam baitui, kiekvienoje šakoje įvyksta tik viena XOR ir viena daugybos operacija iki rezultato išvedimo. Bandymuose šis skirtumas labiausiai išryškėjo keičiant paskutinio baito bitus.

## Tobulinimas su DI pagalba

Tobulinimas pradėtas nukopijuojant `hash.cpp` į `hash2.cpp`. Išsaugotas baitų apdorojimo ciklas, pradinės konstantos, įvesties būdai ir 256 bitų išvesties formatas. DI pagalba pridėta funkcija `finalizeLanes` ir atliktas abiejų versijų palyginimas. Pradinė versija palikta kaip atskaitos taškas.

Apdorojus visus įvesties baitus, `hash2.cpp` atlieka du galutinio maišymo raundus:

1. Prie kiekvienos šakos būsenos pridedama pasukta gretimos šakos reikšmė, o tada taikoma XOR operacija su kitos šakos pasukta reikšme. Būsenos susiejamos cikliškai. Naudojami 13, 27, 39 ir 51 bito pasukimai į kairę.
2. Gautai reikšmei taikoma XOR operacija su jos pačios kopija, pastumta 29 bitais į dešinę. Tada reikšmė dauginama iš fiksuotos konstantos ir dar kartą atliekama XOR operacija su jos kopija, pastumta 32 bitais į dešinę.
3. Visos keturios naujos reikšmės skaičiuojamos iš ankstesnio raundo būsenų ir įrašomos kartu. Ta pati eiga pakartojama antrame raunde.

Papildomas etapas vykdomas vieną kartą visai įvesčiai. Todėl ir paskutinio baito pokytis pereina abu maišymo raundus prieš formuojant išvestį.

## 4. Teisingumas ir sparta

### Atkūrimas ir aplinka

Bandymams abi C++ versijos buvo kompiliuotos vienodomis parinktimis ir gavo tuos pačius įvesties baitus. Skaičiavimo bandymai tiesiogiai kvietė abiejų versijų hashBytes, o komandinės eilutės elgsena tikrinta atskirais procesais.

- Aplinka – AMD Ryzen 7 5800X, 16 loginių procesorių, „Windows NT 10.0.26300.0“, MSYS2 `g++ 15.2.0`.
- Parinktys – `-std=c++17 -O2 -Wall -Wextra -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8`.
- Atsitiktiniams ASCII rinkiniams naudojamas `std::mt19937_64` ir 62 simbolių abėcėlė `ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789`. Indeksai atrenkami atmetant žemiausias generatoriaus reikšmes, dėl kurių skirstinys po liekanos operacijos būtų netolygus. Atskiros pradžios reikšmės nurodytos prie bandymų.
- Greičio korpusas – ankstesnis projekto `readme.md` iš commit'o `eb3dabc2da24f15dee8bfecbed8fddf4fbdcbc79`. Pasirinkta fiksuota UTF-8 kopija, nes pateiktoje kurso užduoties nuotraukoje nėra kopijuojamo `konstitucija.txt` URL. Skriptas ištraukia tikslius Git objekto baitus per `git archive`. Failas turi 101 eilutę, 7 828 baitus ir SHA-256 `4881b08520781588f9584c110c4cb2c66ae69124aac5edf0e88ff1981e463072`. [Korpuso šaltinis](https://github.com/TubeRi/Blockchain/blob/eb3dabc2da24f15dee8bfecbed8fddf4fbdcbc79/readme.md)

### 1–3 eksperimentai. Įvestys, formatas ir determinizmas

| Įvestys | Dydis | Abiejų versijų patikros rezultatas |
| --- | --- | --- |
| Tuščias failas, `a` ir `b` be eilutės pabaigos | 0, 1, 1 baitas | Gauti trys skirtingi 64 simbolių rezultatai. |
| Trys atsitiktiniai ASCII failai ir po tris variantus | 1 201, 1 501 ir 2 001 baitas | Pakeitus vieną baitą pradžioje, viduryje arba pabaigoje, visos devynios kopijos davė kitą maišą nei jų originalas. Seed `1701`, failai generuoti dydžio didėjimo tvarka. |
| `aaaaaa`, `abcdef`, `fedcba` | Po 6 baitus | Pasikartojantis raštas ir dvi simbolių tvarkos davė skirtingus rezultatus. |
| `hello world`, su tarpu pradžioje, tarpu pabaigoje arba LF pabaigoje | 11 arba 12 baitų | Kiekvieno varianto maiša skiriasi nuo paprasto teksto maišos. |
| `Žąsis 🦆` | 7 Unicode kodo taškai, 12 UTF-8 baitų | Failo maiša atitinka tiesiogiai perduotų UTF-8 baitų maišą. |
| Specialios įvestys `leading-zero-N` | 16 baitų v0.1 atvejui ir 14 baitų v0.2 atvejui | Užfiksuotos abiejų versijų maišos, prasidedančios `0`. Pradinis nulis išsaugotas ir ilgis liko 64. |

Visoms 25 įvestims abiejose versijose patikrinta, kad rezultatas atitinka `^[0-9a-f]{64}$`. Kiekvienai įvesčiai atlikta seka A → B → A tame pačiame procese ir paleidžiant programą atskirai kiekvienam failui. Abiem atvejais A maišos sutapo. Tai tikrina, ar ankstesnis kvietimas nepaveikė naujo skaičiavimo. Iš viso atliktos 52 komandinės eilutės patikros.

Standartinė įvestis taip pat sutapo su failu, kai programą pasiekė tie patys baitai. Automatinėje patikroje tekstinis „PowerShell“ eiga buvo lyginamas su failu, kuriame yra galinis LF, o nukreipimas iš failo lygintas su tuo pačiu failu be LF. Įvedant tekstą ranka, paleisti `.\hash2.exe` arba `.\hash.exe`, įrašyti `hello world`, paspausti **Enter**, tada naujoje eilutėje **Ctrl+Z** ir **Enter**. Šį variantą lyginti su failu, turinčiu vieną galinį LF. Failo režimas maišo žalius baitus, o „Windows“ tekstinis standartinės įvesties režimas gali CRLF perduoti kaip LF.

### 4 eksperimentas. Vienos maišos skaičiavimo laikas

Ištraukos imtos nuo failo pradžios iki 1, 2, 4, 8, 16, 32, 64 eilučių ir iki failo pabaigos. Išsaugoti originalūs eilučių skirtukai. Kiekviena ištrauka prieš matavimą įkelta į atmintį. Matuota tik `hashBytes`: failų įvestis, išvestis, teksto generavimas ir hex formatavimas už matavimo ribų.

Kiekvienam dydžiui ir versijai atlikta po 500 apšilimo kvietimų ir 7 matavimus. Vienam matavimui naudota `max(2000, floor(4000000 / baitai))` kvietimų. Versijų eiliškumas kaitaliotas. Matuota su `std::chrono::steady_clock`, bendra nanosekundžių trukmė dalinta iš kvietimų skaičiaus, o rezultato kontrolinė suma panaudota per `volatile` kintamąjį.

| Eilutės | Baitai | v0.1 vidurkis [min–max], ns | v0.2 vidurkis [min–max], ns |
| ---: | ---: | ---: | ---: |
| 1 | 49 | 134,15 [131,82–139,49] | 192,99 [185,53–231,44] |
| 2 | 51 | 142,96 [140,18–145,83] | 197,33 [194,36–199,88] |
| 4 | 287 | 803,04 [780,64–845,16] | 1 032,94 [1 024,41–1 043,46] |
| 8 | 559 | 1 545,60 [1 525,74–1 571,00] | 2 009,33 [1 977,95–2 094,17] |
| 16 | 874 | 2 503,99 [2 426,07–2 644,54] | 3 124,20 [3 083,30–3 173,08] |
| 32 | 1 220 | 3 457,17 [3 397,28–3 498,38] | 4 334,59 [4 282,15–4 382,86] |
| 64 | 4 168 | 11 584,37 [11 215,25–12 476,60] | 14 555,81 [14 344,10–14 765,50] |
| 101 | 7 828 | 21 210,61 [20 994,90–21 457,50] | 27 095,03 [26 983,35–27 236,45] |

![Vienos maišos laikas nanosekundėmis pagal įvesties dydį baitais](experiments/results/timing.svg)

Laikas abiem versijoms šiame intervale didėjo beveik tiesiškai. Pirmos dvi ištraukos skiriasi tik dviem baitais, nes antroji eilutė tuščia. Netoli 4 168 baitų v0.1 matavimų sklaida buvo didesnė nei gretimų dydžių. Šio nukrypimo priežastis nematuota. v0.2 šiame rinkinyje buvo lėtesnė visuose dydžiuose, apie 28 % su visu failu. Fiksuotas galutinis maišymas prisideda prie sąnaudų, tačiau šis testas atskirai nematuoja jo laiko ar kompiliatoriaus sugeneruoto baitų ciklo skirtumų.

<details>
<summary>112 pirminių spartos matavimų</summary>

Kiekviename langelyje pateiktos septynių matavimų bendros trukmės nanosekundėmis, pakartojimo tvarka. Vienos maišos laikui gauti trukmę padalyti iš kvietimų skaičiaus.

| Baitai | Kvietimų vienam matavimui | v0.1, bendras laikas (ns) | v0.2, bendras laikas (ns) |
| ---: | ---: | --- | --- |
| 1220 | 3278 | 11467700, 11292100, 11377900, 11136300, 11458800, 11434600, 11160800 | 14203300, 14230900, 14127800, 14326000, 14036900, 14367000, 14169500 |
| 287 | 13937 | 10879800, 10961000, 11381000, 11779000, 11284000, 11001400, 11057100 | 14277200, 14542700, 14488600, 14418600, 14301900, 14357500, 14386200 |
| 4168 | 2000 | 22865100, 22579300, 23600300, 24953200, 23317800, 22435000, 22430500 | 29176500, 29523900, 28885600, 29224300, 29531000, 28751800, 28688200 |
| 49 | 81632 | 10831900, 10904300, 10760900, 10830200, 10929500, 11010700, 11386600 | 15414100, 15188500, 15195900, 15182500, 18892600, 15262000, 15144900 |
| 51 | 78431 | 11115800, 10994400, 11437400, 11332300, 11200700, 11304000, 11101300 | 15244000, 15361300, 15576000, 15507900, 15676900, 15472700, 15496400 |
| 559 | 7155 | 11060800, 11086100, 11014400, 11155200, 10916700, 11240500, 10937900 | 14423300, 14983800, 14405200, 14184800, 14152200, 14290300, 14197700 |
| 7828 | 2000 | 42915000, 42149100, 41989800, 42173100, 42465400, 42516200, 42740000 | 54472900, 53966700, 54303100, 53968000, 54050400, 54102900, 54466400 |
| 874 | 4576 | 11456800, 11138800, 11848900, 11388300, 11171800, 11101700, 12101400 | 14520000, 14159900, 14323600, 14272100, 14109200, 14250300, 14439200 |

</details>

## 5. Kolizijos ir lavinos efektas

### 5 eksperimentas. Kolizijos

Kiekvienam ilgiui sugeneruota 100 000 skirtingų įvesčių porų. Jei abiejų poros narių baitai sutaptų, antroji įvestis būtų generuojama iš naujo. Seed yra `250000 + ilgis`. Skaičiuotos kolizijos porose ir atskirai visame kiekvieno ilgio rinkinyje. Visame rinkinyje grupė skaičiuojama, kai bent dvi skirtingos įvestys turi tą pačią 256 bitų išvestį.

| Ilgis baitais | Poros | Skirtingų įvesčių | Porų kolizijos v0.1 / v0.2 | Kolizijų grupės v0.1 / v0.2 |
| ---: | ---: | ---: | ---: | ---: |
| 10 | 100 000 | 200 000 | 0 / 0 | 0 / 0 |
| 100 | 100 000 | 200 000 | 0 / 0 | 0 / 0 |
| 500 | 100 000 | 200 000 | 0 / 0 | 0 / 0 |
| 1 000 | 100 000 | 200 000 | 0 / 0 | 0 / 0 |
| Struktūruotas rinkinys | – | 57 | – | 0 / 0 |

Struktūruotame rinkinyje buvo 24 `abcd` perstatymai, tuščia įvestis ir kartojami `a`, `b`, `ab` bei `ba` raštai. Kartojimų skaičiai buvo 1, 2, 4, 8, 16, 32, 64 ir 128.

Idealios 256 bitų išvesties atveju vienos nepriklausomos poros sutapimo tikimybė būtų apie `2^-256`. Tarp 200 000 skirtingų įvesčių galima sudaryti 19 999 900 000 porų, bet idealiu atveju tikėtinas sutapimų skaičius vis tiek tik apie `1,73 × 10^-67`. Nulinis rezultatas tokioje imtyje mažai pasako apie kriptografinį atsparumą, ypač kai įvestys atrinktos atsitiktinai.

### 6 eksperimentas. Lavinos efektas

Sugeneruota **100 000 pradinės įvesties ir pakeistos įvesties porų**, po 25 000 ilgiams 10, 100, 500 ir 1 000. Seed yra `350000 + ilgis`. Pirmame variante atsitiktinėje pozicijoje vienas simbolis pakeistas kitu iš tos pačios abėcėlės. Antrame, papildomame variante, toje pačioje pozicijoje apverstas vienas iš aštuonių bitų. Antrasis variantas maišomas kaip baitai, todėl nereikia, kad rezultatas būtų galiojantis UTF-8. Abu variantai išlaiko įvesties ilgį.

Bitų skirtumas skaičiuojamas iš keturių 64 bitų išvesties dalių, tiesiogiai naudojant XOR ir skaičiuojant pakitusius bitus. Tai atitinka hex dekodavimą. Hex skirtumas yra pakitusių keturių bitų grupių skaičius iš 64. Abu skaičiai išreikšti procentais.

| Baitai | Vienas simbolis, v0.1 bitai / hex | Vienas simbolis, v0.2 bitai / hex | Vienas bitas, v0.1 bitai / hex | Vienas bitas, v0.2 bitai / hex |
| ---: | ---: | ---: | ---: | ---: |
| 10 | 44,47 / 83,77 % | 49,96 / 93,70 % | 40,82 / 79,05 % | 49,99 / 93,72 % |
| 100 | 49,44 / 92,80 % | 49,98 / 93,75 % | 47,05 / 89,89 % | 50,02 / 93,77 % |
| 500 | 49,92 / 93,56 % | 50,01 / 93,74 % | 47,65 / 90,83 % | 49,99 / 93,74 % |
| 1 000 | 50,00 / 93,73 % | 49,99 / 93,75 % | 47,75 / 91,00 % | 50,03 / 93,76 % |
| Visi | 48,46 / 90,96 % | 49,99 / 93,73 % | 45,82 / 87,69 % | 50,01 / 93,75 % |

| Pakeitimas ir matas | v0.1 min–max | v0.2 min–max |
| --- | ---: | ---: |
| Simbolis, bitai | 9,38–65,23 % | 35,55–63,67 % |
| Simbolis, hex | 23,44–100 % | 78,13–100 % |
| Bitas, bitai | 8,59–61,33 % | 37,11–63,28 % |
| Bitas, hex | 23,44–100 % | 76,56–100 % |

![Pakitusios išvesties bitų dalies histograma pakeitus vieną simbolį](experiments/results/avalanche_character.svg)

[Vieno įvesties bito pakeitimo histograma](experiments/results/avalanche_bit.svg)

Orientaciniai nepriklausomos ir tolygios išvesties vidurkiai yra 50 % bitams ir 93,75 % hex skaitmenims. v0.2 priartėjo prie jų visuose tirtuose ilgiuose. v0.1 bendras simbolio pakeitimo vidurkis yra arti 50 %, bet trumpi įrašai ir minimumai atskleidžia gerokai silpnesnę sklaidą. Net gerai atrodanti lavina negali pašalinti ankstesniame etape susidariusios kolizijos: jei dvi įvestys prieš galutinį maišymą turi tas pačias keturias būsenas, v0.2 maišymas abiem duos tą pačią išvestį. Porinis ir viso rinkinio kolizijų testas ieško sutapimų tiesiogiai, o struktūruoti bandymai taiko pasikartojimus ir tvarkos pakeitimus, kurių atsitiktinė imtis gali neapimti.

## 6. Spėjimas ir išvados

### 7 eksperimentas. Spėjimas, vieša druska ir slaptas atsitiktinumas

Kandidatų aibė – 10 000 keturių ASCII skaitmenų eilučių nuo `0000` iki `9999`. Tikslinis pavyzdys yra `4273`. Spėjimo ciklas gauna tik etaloninę maišą, kandidatų rinkinį ir priesagą, kai ji žinoma. Jis išbando visus kandidatus, todėl išvardija visus sutapimus. Aštuonių baitų priesagos sugeneruotos su `std::mt19937_64` ir seed `4701`. Žemiau jos užrašytos hex formatu, o į maišos funkciją perduoti aštuoni neapdoroti baitai iš karto po keturių įvesties skaitmenų.

| Scenarijus | Priesaga hex | Bandymų vienai versijai | v0.1 laikas, ms | v0.2 laikas, ms | Sutapimai abiejose |
| --- | --- | ---: | ---: | ---: | --- |
| Be druskos | – | 10 000 | 0,858 | 0,879 | `4273` |
| Vieša druska | `a137a937b6effdbd` | 10 000 | 1,041 | 1,375 | `4273` |
| Kita vieša druska | `a0424b476c6b98e9` | 10 000 | 1,152 | 1,715 | `4273` |
| Slaptas `r`, atskleidus | `89b02974fd899029` | 10 000 | 1,593 | 1,253 | `4273` |

Laikas apima kandidatų formatavimą ir maišų lyginimą. Atskirai sudarytos nedruskuotų maišų lentelės kūrimas neįtrauktas. Skaičiai yra pavienio mokomojo bandymo laikai.

1. **Be druskos.** Iš anksto apskaičiuotoje 10 000 maišų lentelėje abiem versijoms rastas etalonas. Lentelę galima naudoti ir kitoms nedruskuotoms to paties rinkinio maišoms. Vienintelis sutapimas šiame bandyme identifikuoja įvestį pasirinktame rinkinyje. Kitose įvesčių aibėse gali būti papildomų sutapimų.
2. **Vieša druska.** Abi žinomos druskos vis dar leidžia pereiti per visus 10 000 kandidatų. Abiejų druskų etaloninių maišų nedruskuotoje lentelėje nebuvo. Kiekvienai druskai galima sudaryti atskirą lentelę, bet skirtingoms druskoms reikia naujų skaičiavimų.
3. **Slaptas `r`.** Prieš atskleidimą duodama `H(input || r)`. Nežinant aštuonių atsitiktinių baitų, akla bendra paieška apimtų iki `10 000 × 2^64` įvesties ir priesagos kombinacijų, jei `r` būtų nepriklausomas ir tolygus. Bandymo programa tokios paieškos nevykdo. Atskleidus `r`, vykdomas tas pats 10 000 kandidatų ciklas ir galima patikrinti atskleistos poros maišą. Fiksuotas viešas seed čia skirtas bandymui atkurti. Tai įsipareigojimo idėjos demonstracija.

Šiame bandyme ieškoma įvesties, kuri sutampa su konkrečia etalonine maiša. Darbo įrodymo (PoW) atveju ieškoma bet kokio `nonce`, kurio maiša tenkina iš anksto apibrėžtą sąlygą. Vieša druska pati savaime neprideda kandidatų konkrečiam taikiniui. Realiems slaptažodžiams naudojamos tam skirtos slaptažodžių maišos schemos, pavyzdžiui, Argon2id.

### 8 eksperimentas. Išvados ir algoritmo pseudokodas

```text
būsena ← keturios 64 bitų pradinės konstantos
kiekvienam įvesties baitui
    kiekvienai šakai i
        būsena[i] ← (būsena[i] XOR baitas) × PRIME[i] mod 2^64
jei vykdoma v0.2
    du kartus
        iš ankstesnių keturių būsenų reikšmių apskaičiuoti naujas
        derinti šakų pasukimus, sudėtį, XOR, poslinkius ir daugybą
grąžinti keturias 16 hex skaitmenų dalis, išsaugant pradinius nulius
```

- **Kas pagerėjo.** v0.2 vieno bito eksperimente vidutinis išvesties pokytis padidėjo nuo 45,82 % iki 50,01 %, o mažiausias stebėtas pokytis – nuo 8,59 % iki 37,11 %. Poveikis ypač aiškus trumpoms įvestims.
- **Kokia to kaina.** Patobulinta versija su visu 7 828 baitų failu buvo apie 28 % lėtesnė pagal vidutinį vienos maišos skaičiavimo laiką. Abi versijos išlaikė formatą ir determinizmą.
- **Ką parodė kolizijų ir pirminių atvaizdžių bandymai.** Atsitiktiniuose ir struktūruotuose rinkiniuose kolizijų neaptikta. Mažoje kandidatų aibėje abi versijos leido greitai rasti etaloną atitinkančią įvestį. Naudingos lyginimui maišos reikšmės šiame darbe yra atkuriamos iš tų pačių baitų. Šie eksperimentai neįrodo atsparumo kolizijoms ar pirminių atvaizdžių paieškai.
- **Apribojimai.** Abi komandinės eilutės versijos visą įvestį laiko atmintyje. 100 MiB riba tikrinama po nuskaitymo. Spartos bandymas atliktas viename kompiuteryje su vienu fiksuotu tekstu. Rezultatų negalima perkelti kitai aplinkai be pakartotinių matavimų.
- **DI indėlis.** Individualiame darbe v0.1 buvo pradinė autoriaus C++ realizacija. Su „ChatGPT Codex“ pagalba v0.2 pridėti du galutinio maišymo raundai. 2026-12-03 su tuo pačiu įrankiu pagal pateiktą užduoties ištrauką sukurta eksperimentų programa, atkūrimo skriptas ir grafikai. Šiame eksperimente abi maišos realizacijos išsaugotos tokios pačios, kad palyginimas būtų su pradinėmis versijomis.

## Papildoma užduotis (+0,25). Palyginimas su MD5, SHA-1 ir SHA-256

### Metodika

Palygintos abi individualaus darbo C++17 versijos ir „OpenSSL 3.5.9“ MD5, SHA-1 bei SHA-256 realizacijos pagal EVP sąsają. Visų trijų standartinių realizacijų rezultatai pirmiausia patikrinti pagal žinomas `abc` maišas. Matavimai atlikti tame pačiame AMD Ryzen 7 5800X kompiuteryje, „Windows“ aplinkoje, su MSYS2 `g++ 15.2.0`, parinktimis `-std=c++17 -O2 -Wall -Wextra -pedantic` ir `-lcrypto`. Palyginimą ir dokumentavimą padėjo atlikti „ChatGPT Codex“.

Spartai naudotos tos pačios 49, 874 ir 7 828 baitų fiksuoto korpuso ištraukos, aprašytos 4 eksperimente. Visiems algoritmams iš anksto paruošta ta pati įvestis atmintyje. Matuota nuo maišos inicializavimo iki dvejetainės išvesties. Standartiniams algoritmams pakartotinai naudojamas iš anksto sukurtas EVP kontekstas, o abiejų savų versijų keturios 64 bitų reikšmės užrašomos į dvejetainį buferį. Iš matavimo pašalinti failų skaitymas, konsolės išvestis, hex formatavimas ir algoritmų parinkimas. Kiekvienam dydžiui ir algoritmui atlikta 500 apšilimo kvietimų ir septyni matavimai su `std::chrono::steady_clock`. Algoritmų eilė cikliškai pasukta kiekviename pakartojime.

### Sparta

Vienos maišos skaičiavimo vidurkis ir matavimų intervalas nanosekundėmis.

| Baitai | v0.1 | v0.2 | MD5 | SHA-1 | SHA-256 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 49 | 175,23 [173,99–175,93] | 165,54 [158,98–190,78] | 93,52 [91,82–96,08] | 65,84 [61,09–86,18] | 81,43 [73,71–120,60] |
| 874 | 2989,26 [2945,06–3044,21] | 2346,64 [2311,34–2437,06] | 879,77 [873,08–889,58] | 390,04 [382,65–400,28] | 423,83 [421,07–429,26] |
| 7828 | 26560,30 [26318,65–26971,40] | 20655,32 [20444,95–20939,00] | 7538,80 [7389,10–7758,05] | 3136,01 [3106,10–3180,70] | 3357,72 [3341,50–3386,75] |

<details>
<summary>Septyni matavimai kiekvienam algoritmui ir įvesties dydžiui</summary>

Kiekvienas skaičius yra vieno matavimo trukmė nanosekundėmis, padalyta iš kvietimų skaičiaus.

| Baitai | Algoritmas | Kvietimų vienam matavimui | Vienos maišos laikas per 7 matavimus (ns) |
| ---: | --- | ---: | --- |
| 49 | v0.1 | 81632 | 175,926; 173,989; 175,577; 174,933; 175,032; 175,541; 175,626 |
| 49 | v0.2 | 81632 | 158,978; 190,782; 161,816; 160,876; 161,597; 161,612; 163,095 |
| 49 | MD5 | 81632 | 91,823; 92,491; 92,320; 92,948; 95,749; 93,189; 96,085 |
| 49 | SHA-1 | 81632 | 86,179; 61,088; 62,999; 63,403; 63,470; 61,801; 61,913 |
| 49 | SHA-256 | 81632 | 120,600; 74,767; 76,889; 74,019; 73,714; 74,826; 75,222 |
| 874 | v0.1 | 4576 | 2990,253; 2984,047; 2968,772; 2968,051; 3024,410; 2945,061; 3044,209 |
| 874 | v0.2 | 4576 | 2336,429; 2336,451; 2321,219; 2331,556; 2352,448; 2437,063; 2311,342 |
| 874 | MD5 | 4576 | 889,576; 884,703; 876,377; 883,020; 873,077; 874,366; 877,273 |
| 874 | SHA-1 | 4576 | 389,423; 400,284; 388,811; 388,658; 382,649; 392,876; 387,587 |
| 874 | SHA-256 | 4576 | 425,044; 429,261; 422,487; 422,028; 424,497; 422,443; 421,066 |
| 7828 | v0.1 | 2000 | 26971,400; 26549,800; 26318,650; 26731,550; 26359,450; 26577,300; 26413,950 |
| 7828 | v0.2 | 2000 | 20588,750; 20630,750; 20872,000; 20596,350; 20444,950; 20515,450; 20939,000 |
| 7828 | MD5 | 2000 | 7758,050; 7530,150; 7389,100; 7498,750; 7445,800; 7508,750; 7641,000 |
| 7828 | SHA-1 | 2000 | 3144,600; 3129,600; 3155,150; 3180,700; 3121,400; 3114,500; 3106,100 |
| 7828 | SHA-256 | 2000 | 3341,500; 3371,550; 3341,600; 3386,750; 3369,000; 3342,650; 3351,000 |

</details>

Šiame bandyme visi trys „OpenSSL“ algoritmai buvo greitesni už abi savas versijas. Su visu 7 828 baitų tekstu SHA-256 vidutiniškai užtruko **3,36 µs**, o v0.2 – **20,66 µs**, arba apie **6,15 karto ilgiau**. Tai konkrečių realizacijų ir kompiuterio palyginimas. Šiame bandyme v0.2 taip pat buvo greitesnė už v0.1. 4 eksperimente versijų eiliškumas buvo kitoks. Jame matuotos tik keturios 64 bitų būsenos, o čia naudota atskirai kompiliuota matavimo programa su dvejetainiu išvesties buferiu. Skirtumo priežastis atskirai netirta, todėl abiejų matavimų laikai pateikti atskirai.

### Lavinos efektas

Atkurta ta pati 6 eksperimento imtis. Po 25 000 pradinių įvesčių sugeneruota kiekvienam iš keturių ilgių (10, 100, 500 ir 1 000 baitų), naudojant tą pačią abėcėlę ir seed `350000 + ilgis`. Kiekvienam algoritmui perduotos identiškos 100 000 porų su pakeistu simboliu ir papildomos 100 000 porų su pakeistu bitu. Bitų skirtumas dalijamas iš tikrojo išvesties ilgio bitais, o hex skirtumas iš išvesties ilgio hex skaitmenimis. Lyginama dvejetainė išvestis, skaičiuojant pakitusius bitus ir keturių bitų grupes.

Visos imties vidurkiai ir stebėtas intervalas procentais.

| Algoritmas | Išvesties bitai | Pakeistas simbolis, bitai | Pakeistas simbolis, hex | Pakeistas bitas, bitai | Pakeistas bitas, hex |
| --- | ---: | ---: | ---: | ---: | ---: |
| v0.1 | 256 | 48,458 [9,38–65,23] | 90,964 [23,44–100,00] | 45,820 [8,59–61,33] | 87,694 [23,44–100,00] |
| v0.2 | 256 | 49,986 [35,55–63,67] | 93,734 [78,13–100,00] | 50,009 [37,11–63,28] | 93,750 [76,56–100,00] |
| MD5 | 128 | 49,978 [32,03–71,09] | 93,740 [68,75–100,00] | 50,008 [32,03–71,09] | 93,752 [68,75–100,00] |
| SHA-1 | 160 | 50,008 [30,00–68,13] | 93,773 [70,00–100,00] | 50,008 [33,75–66,25] | 93,748 [72,50–100,00] |
| SHA-256 | 256 | 49,993 [37,11–62,50] | 93,752 [75,00–100,00] | 50,004 [37,11–63,28] | 93,746 [78,13–100,00] |

Vidutinė pakitusių išvesties bitų dalis pakeitus vieną įvesties bitą, pagal įvesties ilgį (%).

| Baitai | v0.1 | v0.2 | MD5 | SHA-1 | SHA-256 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 10 | 40,823 | 49,993 | 50,009 | 50,017 | 49,973 |
| 100 | 47,054 | 50,018 | 50,011 | 50,040 | 50,010 |
| 500 | 47,650 | 49,990 | 50,002 | 49,987 | 50,010 |
| 1000 | 47,753 | 50,035 | 50,010 | 49,988 | 50,022 |

v0.2 vidurkiai priartėjo prie **50 % bitams ir 93,75 % hex skaitmenims**, kaip ir šios standartinės realizacijos. Ryškiausias skirtumas matomas su trumpa įvestimi. Pakeitus vieną bitą 10 baitų įvestyje, v0.1 vidutiniškai pasikeitė 40,823 % išvesties bitų, o v0.2 – 49,993 %. Skirtingi išvesties ilgiai veikia stebimų kraštinių reikšmių sklaidą. Panašus vidutinis lavinos efektas nesuteikia pagrindo savą algoritmą laikyti lygiaverčiu SHA-256 saugumo požiūriu.

MD5 ir SHA-1 čia yra istoriniai palyginimo pavyzdžiai. Abiejų atsparumas kolizijoms pažeistas, nors jų lavinos efekto vidurkiai artimi orientacinėms reikšmėms. [RFC 6151 apie MD5](https://www.rfc-editor.org/rfc/rfc6151.html) · [NIST apie SHA-1](https://www.nist.gov/news-events/news/2022/12/nist-transitioning-away-sha-1-all-applications)
