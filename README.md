# Studentų rezultatų apdorojimo programa – v1.0

## Projekto aprašymas

Programa skirta studentų namų darbų ir egzamino rezultatams įvesti, saugoti, apskaičiuoti galutinį įvertinimą bei suskirstyti studentus į dvi grupes.

Šioje versijoje įgyvendintos ir palygintos trys studentų skirstymo strategijos, naudojant `std::vector` ir `std::list` konteinerius. Atlikti našumo testai su penkiais skirtingais studentų duomenų kiekiais.

## Pagrindinės funkcijos

- Studentų duomenų įvedimas rankiniu būdu.
- Studentų duomenų nuskaitymas iš failo.
- Atsitiktinių studentų duomenų failų generavimas.
- Galutinio studento įvertinimo apskaičiavimas.
- Studentų suskirstymas į dvi grupes pagal galutinį įvertinimą.
- Rezultatų rūšiavimas ir įrašymas į failus.
- Galimybė pasirinkti `std::vector` arba `std::list`.
- Trijų skirtingų studentų skirstymo strategijų realizacijos.
- Automatinis abiejų konteinerių ir visų trijų strategijų našumo palyginimas.

## Naudojamos technologijos

- C++
- C++17
- `std::vector`
- `std::list`
- `std::chrono` vykdymo laikui matuoti
- CMake projekto kompiliavimui

## Kompiuterio techninės charakteristikos

Našumo testai atlikti naudojant šią techninę įrangą:

| Komponentas | Specifikacija |
|---|---|
| Procesorius | Intel Core i5-6440HQ |
| Bazinis procesoriaus dažnis | 2,60 GHz |
| Procesoriaus branduoliai | 4 |
| Loginiai procesoriai | 4 |
| Operatyvioji atmintis | 8 GB DDR4 |
| RAM dažnis | 2133 MHz |
| Diskas | SK hynix SC300 M.2 2280 |
| Disko talpa | 256 GB |
| Disko tipas | SSD |

## Studentų skirstymo strategijos

Programoje realizuotos trys studentų skirstymo į dvi grupes strategijos.

### 1 strategija – kopijavimas į du naujus konteinerius

Studentai pereinami ir pagal galutinį įvertinimą nukopijuojami į du naujus konteinerius: silpnesnių ir stipresnių studentų grupes.

Pradinis konteineris išsaugomas, todėl studentų duomenys lieka ir pradiniame, ir naujuose konteineriuose.

### 2 strategija – silpnesnių studentų perkėlimas

Silpnesni studentai perkeliami į atskirą konteinerį, o stipresni studentai lieka pradiniame konteineryje.

Ši strategija leidžia išvengti stipresnių studentų kopijavimo į papildomą konteinerį.

### 3 strategija – optimizuotas skirstymas

Šioje strategijoje naudojami efektyvesni konteinerių metodai:

- `std::vector` atveju naudojamas `std::partition` ir elementų perkėlimas.
- `std::list` atveju naudojamas `splice()` metodas, leidžiantis perkelti elementus nekurti jų kopijų.

Po skirstymo pradinis konteineris išvalomas, o studentai išsaugomi atskiruose grupių konteineriuose.

## Našumo testavimo metodika

Buvo palyginti du konteineriai:

- `std::vector<Studentas>`
- `std::list<Studentas>`

Kiekvienam konteineriui išbandytos visos trys studentų skirstymo strategijos.

Testavimui naudoti penki skirtingi duomenų kiekiai:

| Studentų skaičius |
|---:|
| 1 000 |
| 10 000 |
| 100 000 |
| 1 000 000 |
| 10 000 000 |

Kiekvienas testas pakartotas 5 kartus. Galutiniams rezultatams apskaičiuoti naudotas penkių pakartojimų aritmetinis vidurkis.

Abiem konteineriams naudoti tie patys sugeneruoti duomenų failai, todėl palyginimas atliktas naudojant vienodus studentų duomenis.

Buvo matuojamas šių operacijų vykdymo laikas:

1. Duomenų nuskaitymas iš failo.
2. Studentų suskirstymas į dvi grupes.
3. Studentų rūšiavimas.
4. Rezultatų įrašymas į failus.

Duomenų failų generavimo laikas matuotas atskirai ir neįtrauktas į konteinerių operacijų palyginimą.

Rūšiavimui naudojami skirtingi metodai:

- `std::vector` atveju – `std::sort()`.
- `std::list` atveju – konteinerio metodas `.sort()`.

Visi laiko rezultatai pateikiami sekundėmis. Lentelėse naudojami penkių pakartojimų vidurkiai.

## Duomenų failų generavimo laikas

| Studentų skaičius | Generavimo laikas (s) |
|---:|---:|
| 1 000 | 0,004 |
| 10 000 | 0,021 |
| 100 000 | 0,199 |
| 1 000 000 | 2,347 |
| 10 000 000 | 24,469 |

Didėjant studentų skaičiui, didėja ir duomenų failo generavimo trukmė.

## Našumo testavimo rezultatai

Toliau pateiktose lentelėse nurodyti penkių pakartojimų vidurkiai. Kiekvienoje lentelėje pateikiami abiejų konteinerių ir visų trijų strategijų rezultatai.

### Duomenų nuskaitymas

| Studentų skaičius | vector S1 | vector S2 | vector S3 | list S1 | list S2 | list S3 |
|---:|---:|---:|---:|---:|---:|---:|
| 1 000 | 0,003894 | 0,003267 | 0,004065 | 0,003983 | 0,003540 | 0,003831 |
| 10 000 | 0,032478 | 0,033080 | 0,036071 | 0,030998 | 0,032531 | 0,030201 |
| 100 000 | 0,331010 | 0,363364 | 0,309123 | 0,341658 | 0,364734 | 0,332148 |
| 1 000 000 | 3,184919 | 3,162438 | 3,072726 | 3,248940 | 3,164322 | 3,165545 |
| 10 000 000 | 32,443308 | 38,670307 | 36,805732 | 33,677227 | 36,345650 | 36,634729 |

### Studentų grupavimas

| Studentų skaičius | vector S1 | vector S2 | vector S3 | list S1 | list S2 | list S3 |
|---:|---:|---:|---:|---:|---:|---:|
| 1 000 | 0,000262 | 0,000073 | 0,000202 | 0,000237 | 0,000060 | 0,000027 |
| 10 000 | 0,002319 | 0,001427 | 0,001317 | 0,002681 | 0,000631 | 0,000266 |
| 100 000 | 0,024310 | 0,013113 | 0,013293 | 0,036388 | 0,011324 | 0,006533 |
| 1 000 000 | 0,272548 | 0,122478 | 0,160821 | 0,326880 | 0,099512 | 0,065914 |
| 10 000 000 | 3,956357 | 1,342856 | 2,101717 | 4,919109 | 1,175207 | 0,662061 |

### Studentų rūšiavimas

| Studentų skaičius | vector S1 | vector S2 | vector S3 | list S1 | list S2 | list S3 |
|---:|---:|---:|---:|---:|---:|---:|
| 1 000 | 0,000493 | 0,000453 | 0,000542 | 0,000344 | 0,000313 | 0,000339 |
| 10 000 | 0,005585 | 0,005652 | 0,007383 | 0,004653 |

## Programos įdiegimas ir kompiliavimas

### Reikalavimai

- C++17 palaikantis kompiliatorius (GCC, Clang arba MSVC).
- CMake 3.16 arba naujesnė versija.

### Kompiliavimas naudojant CMake

1. Atsisiųskite arba klonuokite projekto repozitoriją.
2. Atidarykite terminalą pagrindiniame projekto aplanke.
3. Sukonfigūruokite projektą:

```bash
cmake -S . -B build
```

4. Sukompiliuokite programą:

```bash
cmake --build build --config Release
```

### Programos paleidimas

**Windows (Visual Studio):**

```powershell
.\build\Release\programa.exe
```

**Windows (MinGW arba GCC):**

```powershell
.\build\programa.exe
```

**Linux / macOS:**

```bash
./build/programa
```