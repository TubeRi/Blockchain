# 1 užduotis – nuosavas maišos generatorius

Individualus C++17 darbas. Programos paskirtis – iš teksto arba failo baitų apskaičiuoti 256 bitų maišos reikšmę. Darbe paliktos dvi versijos, kad būtų galima pamatyti, kaip galutinis maišymas paveikė avalanšo efektą.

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

„Linux“ aplinkoje:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pedantic hash.cpp -o hash
g++ -std=c++17 -O2 -Wall -Wextra -pedantic hash2.cpp -o hash2

./hash file.txt
./hash2 file.txt

printf '%s' 'hello world' | ./hash2
```

Kai nurodomas failo kelias, programa atidaro failą dvejetainiu režimu ir maišo jo baitus. Kai argumento nėra, programa skaito iš standartinės įvesties iki srauto pabaigos. Vamzdynu siunčiamas tekstas gali turėti eilutės pabaigos simbolių, priklausomai nuo naudojamos komandos ir aplinkos. Lyginant abi versijas verta perduoti tą patį failą, kad įvesties baitai sutaptų.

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

## Bandymų metodika

### Avalanšo efektas

Avalanšo efektas apibūdina, kiek pasikeičia išvestis po mažo įvesties pakeitimo. Šiame bandyme pakeičiamas lygiai vienas įvesties bitas. Kiekvieną kartą skaičiuojamas Hemingo atstumas – pozicijų, kuriose skiriasi dviejų 256 bitų rezultatų bitai, skaičius. Jei kiekvienas išvesties bitas keistųsi su 50 % tikimybe, vidutiniškai pasikeistų apie 128 bitus.

1. Abiem versijoms naudojamas tas pats C++ pseudatsitiktinių skaičių generatorius `std::mt19937` su pradine reikšme `1701`. Iš eilės generuojama po 10 įvesčių, kurių ilgiai yra 1, 4, 16 ir 64 baitai. Kiekvienam baitui imami aštuoni žemiausi kitos generatoriaus reikšmės bitai.
2. Kiekvienai įvesčiai apskaičiuojama pradinė maiša. Einant per baitus ir per kiekvieno baito bitus, vienas bitas apverčiamas, apskaičiuojama nauja maiša ir atkuriama pradinė bito reikšmė.
3. Kiekviena iš keturių 64 bitų rezultato dalių lyginama naudojant XOR. Susumavus vienetų skaičių keturiuose XOR rezultatuose gaunamas Hemingo atstumas.
4. Kiekvienai versijai atlikta 6 800 palyginimų: `10 × (1 + 4 + 16 + 64) × 8`. Atskirai apskaičiuotas 320 palyginimų vidurkis, kai bitas keistas paskutiniame baite.

### Kolizijos ir programos veikimas

Kolizija įvyksta, kai dvi skirtingos įvestys turi tą pačią maišos reikšmę. Kiekvienai versijai patikrinta 10 000 skirtingų dviejų baitų įvesčių. Jos sudarytos iš skaičių nuo 0 iki 9 999, pirmiausia imant žemesnį baitą, paskui aukštesnį. Skaičiuojant kolizijas buvo lyginamos visos keturios 64 bitų rezultato dalys.

Skaičiavimo bandymai atlikti laikina C++ programa, tiesiogiai kvietusia abiejų versijų `hashBytes` funkcijas. Ji į repozitoriją neįtraukta. Nauja versija taip pat atskirai kompiliuota ir paleista su `file.txt`, tuščiu failu bei tekstu per standartinę įvestį. Tą patį failą apdorojus du kartus gautas identiškas 64 simbolių rezultatas.

## Rezultatai

| Rodiklis | `hash.cpp` | `hash2.cpp` |
| --- | ---: | ---: |
| Vieno bito pakeitimo bandymų skaičius | 6 800 | 6 800 |
| Vidutiniškai pasikeitę išvesties bitai | 114,76 (44,8 %) | **128,18 (50,1 %)** |
| Mažiausias ir didžiausias pasikeitusių bitų skaičius | 24–151 | **96–164** |
| Vidutiniškai pasikeitę bitai pakeitus paskutinio baito bitą | 33,82 (13,2 %) | **128,03 (50,0 %)** |
| Aptiktos kolizijos iš 10 000 skirtingų įvesčių | 0 | 0 |

Didžiausias pagerėjimas matomas paskutinio baito bandymuose. Vidutinis pokytis padidėjo nuo maždaug 34 iki 128 bitų. Bendras vidurkis priartėjo prie pusės išvesties bitų, o mažiausias stebėtas pokytis padidėjo nuo 24 iki 96 bitų. Tai rodo, kad šioje imtyje galutinis maišymas sumažino įvesties pozicijos poveikį rezultatui.

## Apribojimai

- Pateikti avalanšo ir kolizijų rezultatai galioja pasirinktoms imtims. Kolizijų nebuvimas tarp 10 000 dviejų baitų įvesčių neleidžia spręsti apie atsparumą kolizijoms su kitokiomis įvestimis. Generatorius skirtas mokomajam darbui, o jo kriptografinis saugumas nevertintas.
- Abi versijos visą įvestį kaupia atmintyje. 100 MiB riba tikrinama po nuskaitymo, todėl didelė įvestis gali sunaudoti daugiau atminties iki klaidos pranešimo.
- Greitis atskirai nematuotas. Pagal kodo struktūrą maišymo operacijų skaičius auga tiesiškai su įvesties ilgiu, o dviejų galutinio maišymo raundų operacijų skaičius nuo ilgio nepriklauso.
