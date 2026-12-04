#include "failai.h"
#include <fstream>
#include <sstream>
#include <random>
#include <iostream>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <iterator>
#include <type_traits>
#include <stdexcept>
#include <utility>
#include <cstdint>

using namespace std;
using Laikrodis = chrono::steady_clock;

namespace {
    const int KARTOJIMU_SK = 5;

    // Testuojami trys duomenu kiekiai.
    const vector<int> STUDENTU_KIEKIAI = {
        1000,
        10000,
        100000,
        1000000,
        10000000
    };

    double galutinisVidurkis(const Studentas& s) {
        if (s.nd.empty()) return 0.0;

        double suma = 0.0;

        for (int pazymys : s.nd)
            suma += pazymys;

        return 0.4 * (suma / s.nd.size()) +
               0.6 * s.egzaminas;
    }

    // Studentu identifikatoriaus hash apskaiciavimas.
    uint64_t studentoHash(const Studentas& s) {
        uint64_t hash = 14695981039346656037ULL;

        auto pridetiSimbolius = [&hash](const string& tekstas) {
            for (unsigned char simbolis : tekstas) {
                hash ^= simbolis;
                hash *= 1099511628211ULL;
            }

            hash ^= 31;
            hash *= 1099511628211ULL;
        };

        pridetiSimbolius(s.vardas);
        pridetiSimbolius(s.pavarde);

        return hash;
    }

    struct EtaloniniaiRezultatai {
        size_t silpnu = 0;
        size_t stipriu = 0;
        uint64_t hashuSuma = 0;
        uint64_t hashuXor = 0;
        uint64_t hashuKvadratuSuma = 0;
    };

    void pridetiHash(
        EtaloniniaiRezultatai& rezultatai,
        const Studentas& studentas) {

        uint64_t hash = studentoHash(studentas);
        rezultatai.hashuSuma += hash;
        rezultatai.hashuXor ^= hash;
        rezultatai.hashuKvadratuSuma += hash * hash;
    }

    // Sudaromas pradines duomenu aibes etalonas.
    template <typename Konteineris>
    EtaloniniaiRezultatai sudarytiEtalona(
        const Konteineris& studentai) {

        EtaloniniaiRezultatai etalonas;

        for (const Studentas& s : studentai) {
            if (s.nd.empty())
                continue;

            if (galutinisVidurkis(s) < 5.0)
                ++etalonas.silpnu;
            else
                ++etalonas.stipriu;

            pridetiHash(etalonas, s);
        }

        return etalonas;
    }

    // Patikrinama grupiu klasifikacija, dydziai ir hash kontrolines sumos.
    template <typename Konteineris>
    void patikrintiGrupes(
        const Konteineris& silpni,
        const Konteineris& stiprus,
        const EtaloniniaiRezultatai& etalonas) {

        if (silpni.size() != etalonas.silpnu) {
            throw runtime_error(
                "Neteisingas silpnu studentu skaicius.");
        }

        if (stiprus.size() != etalonas.stipriu) {
            throw runtime_error(
                "Neteisingas stipriu studentu skaicius.");
        }

        EtaloniniaiRezultatai gauti;

        for (const Studentas& s : silpni) {
            if (s.nd.empty() || galutinisVidurkis(s) >= 5.0) {
                throw runtime_error(
                    "Silpnu studentu grupeje aptiktas neteisingas studentas.");
            }

            pridetiHash(gauti, s);
        }

        for (const Studentas& s : stiprus) {
            if (s.nd.empty() || galutinisVidurkis(s) < 5.0) {
                throw runtime_error(
                    "Stipriu studentu grupeje aptiktas neteisingas studentas.");
            }

            pridetiHash(gauti, s);
        }

        if (gauti.hashuSuma != etalonas.hashuSuma ||
            gauti.hashuXor != etalonas.hashuXor ||
            gauti.hashuKvadratuSuma != etalonas.hashuKvadratuSuma) {

            throw runtime_error(
                "Studentu duomenys nesutampa: kazkas prarasta arba dubliuota.");
        }
    }

    template <typename Konteineris>
    double skaitytiIsFailoBendrai(
        Konteineris& studentai,
        const string& failoPavadinimas,
        bool rodytiLaika) {

        ifstream failas(failoPavadinimas);

        if (!failas.is_open()) {
            cerr << "Nepavyko atidaryti failo: "
                 << failoPavadinimas << endl;
            return -1.0;
        }

        auto pradzia = Laikrodis::now();

        string eilute;
        getline(failas, eilute);

        while (getline(failas, eilute)) {
            stringstream ss(eilute);
            Studentas studentas{};

            ss >> studentas.vardas >> studentas.pavarde;

            int pazymys;
            vector<int> pazymiai;

            while (ss >> pazymys)
                pazymiai.push_back(pazymys);

            if (!pazymiai.empty()) {
                studentas.egzaminas = pazymiai.back();
                pazymiai.pop_back();
                studentas.nd = move(pazymiai);
                studentai.push_back(move(studentas));
            }
        }

        failas.close();

        auto pabaiga = Laikrodis::now();

        double sekundes =
            chrono::duration<double>(pabaiga - pradzia).count();

        if (rodytiLaika) {
            cout << "Studentai nuskaityti is failo. "
                 << "Nuskaitymas truko "
                 << fixed << setprecision(6)
                 << sekundes << " s." << endl;
        }

        return sekundes;
    }

    template <typename Konteineris>
    void padalintiStudentusBendrai(
        const Konteineris& studentai,
        Konteineris& maziaukieti,
        Konteineris& kieti) {

        maziaukieti.clear();
        kieti.clear();

        for (const Studentas& studentas : studentai) {
            if (studentas.nd.empty())
                continue;

            if (galutinisVidurkis(studentas) < 5.0)
                maziaukieti.push_back(studentas);
            else
                kieti.push_back(studentas);
        }
    }

    template <typename Konteineris>
    void rikiuoti(Konteineris& studentai, int pasirinkimas) {

        auto palyginti = [pasirinkimas](
            const Studentas& a,
            const Studentas& b) {

            if (pasirinkimas == 1)
                return a.pavarde < b.pavarde;

            if (pasirinkimas == 2)
                return a.vardas < b.vardas;

            return galutinisVidurkis(a) <
                   galutinisVidurkis(b);
        };

        if constexpr (is_same_v<Konteineris, vector<Studentas>>) {
            sort(studentai.begin(), studentai.end(), palyginti);
        }
        else {
            studentai.sort(palyginti);
        }
    }

    template <typename Konteineris>
    double irasytiSurikiuotus(
        const Konteineris& studentai,
        const string& failoPavadinimas) {

        auto pradzia = Laikrodis::now();

        ofstream failas(failoPavadinimas);

        if (!failas.is_open()) {
            cerr << "Nepavyko sukurti rezultatu failo: "
                 << failoPavadinimas << endl;
            return -1.0;
        }

        failas << left << setw(20) << "Vardas"
               << setw(20) << "Pavarde"
               << setw(15) << "Galutinis" << '\n';

        failas << string(55, '-') << '\n';
        failas << fixed << setprecision(2);

        for (const Studentas& s : studentai) {
            failas << left << setw(20) << s.vardas
                   << setw(20) << s.pavarde
                   << setw(15) << galutinisVidurkis(s)
                   << '\n';
        }

        failas.close();

        if (!failas) {
            cerr << "Klaida uzdarant rezultatu faila: "
                 << failoPavadinimas << endl;
            return -1.0;
        }

        auto pabaiga = Laikrodis::now();

        return chrono::duration<double>(
            pabaiga - pradzia).count();
    }

    void generuotiFailaSuSekla(
        const string& failoPavadinimas,
        int studentuKiekis,
        unsigned int seklosReiksme) {

        ofstream failas(failoPavadinimas);

        if (!failas.is_open()) {
            throw runtime_error(
                "Nepavyko sukurti failo: " + failoPavadinimas);
        }

        mt19937 gen(seklosReiksme);
        uniform_int_distribution<> dist(1, 10);

        failas << "Vardas Pavarde ";

        for (int i = 1; i <= 15; ++i)
            failas << "ND" << i << " ";

        failas << "Egz.\n";

        for (int i = 1; i <= studentuKiekis; ++i) {
            failas << "Vardas" << i
                   << " Pavarde" << i << " ";

            for (int j = 0; j < 15; ++j)
                failas << dist(gen) << " ";

            failas << dist(gen) << '\n';
        }

        if (!failas) {
            throw runtime_error(
                "Klaida rasant faila: " + failoPavadinimas);
        }
    }

    struct MatavimoRezultatai {
        double nuskaitymas = 0.0;
        double grupavimas = 0.0;
        double rusiavimas = 0.0;
        double irasymas = 0.0;
    };

    template <typename Konteineris>
    MatavimoRezultatai atliktiVienaBandyma(
        const string& duomenuFailas,
        const string& prefiksas,
        int strategija) {

        MatavimoRezultatai rez;

        Konteineris visiStudentai;

        rez.nuskaitymas = skaitytiIsFailoBendrai(
            visiStudentai, duomenuFailas, false);

        if (rez.nuskaitymas < 0.0) {
            throw runtime_error(
                "Nepavyko nuskaityti " + duomenuFailas);
        }

        // Etalonas sudaromas pries matuojant grupavimo laika.
        EtaloniniaiRezultatai etalonas =
            sudarytiEtalona(visiStudentai);

        Konteineris maziaukieti;
        Konteineris kieti;

        auto grupavimoPradzia = Laikrodis::now();

        if (strategija == 1) {
            padalintiStudentusStrategija1(
                visiStudentai, maziaukieti, kieti);
        }
        else if (strategija == 2) {
            padalintiStudentusStrategija2(
                visiStudentai, maziaukieti);
        }
        else if (strategija == 3) {
            padalintiStudentusStrategija3(
                visiStudentai, maziaukieti, kieti);
        }
        else {
            throw runtime_error("Nezinoma grupavimo strategija.");
        }

        auto grupavimoPabaiga = Laikrodis::now();

        rez.grupavimas =
            chrono::duration<double>(
                grupavimoPabaiga - grupavimoPradzia).count();

        // 2 strategijoje stiprieji lieka pradiniame konteineryje.
        Konteineris& stiprieji =
            (strategija == 2) ? visiStudentai : kieti;

        // Teisingumo patikrinimas neitraukiamas i grupavimo laika.
        patikrintiGrupes(
            maziaukieti, stiprieji, etalonas);

        auto rusiavimoPradzia = Laikrodis::now();

        rikiuoti(maziaukieti, 3);
        rikiuoti(stiprieji, 3);

        auto rusiavimoPabaiga = Laikrodis::now();

        rez.rusiavimas =
            chrono::duration<double>(
                rusiavimoPabaiga - rusiavimoPradzia).count();

        string strategijosPavadinimas =
            "strategija" + to_string(strategija);

        double irasymas1 = irasytiSurikiuotus(
            maziaukieti,
            prefiksas + "_" + strategijosPavadinimas +
            "_maziaukieti.txt");

        double irasymas2 = irasytiSurikiuotus(
            stiprieji,
            prefiksas + "_" + strategijosPavadinimas +
            "_kieti.txt");

        if (irasymas1 < 0.0 || irasymas2 < 0.0) {
            throw runtime_error(
                "Nepavyko irasyti rezultatu failu.");
        }

        rez.irasymas = irasymas1 + irasymas2;

        return rez;
    }

    void irasytiCsvEilute(
        ofstream& csv,
        const string& konteineris,
        int strategija,
        int kiekis,
        int kartojimas,
        const MatavimoRezultatai& r) {

        csv << konteineris << ','
            << strategija << ','
            << kiekis << ','
            << kartojimas << ','
            << fixed << setprecision(6)
            << r.nuskaitymas << ','
            << r.grupavimas << ','
            << r.rusiavimas << ','
            << r.irasymas << '\n';
    }

    void pridetiRezultatus(
        MatavimoRezultatai& suma,
        const MatavimoRezultatai& r) {

        suma.nuskaitymas += r.nuskaitymas;
        suma.grupavimas += r.grupavimas;
        suma.rusiavimas += r.rusiavimas;
        suma.irasymas += r.irasymas;
    }

    MatavimoRezultatai apskaiciuotiVidurki(
        const MatavimoRezultatai& suma) {

        MatavimoRezultatai vidurkis;

        vidurkis.nuskaitymas =
            suma.nuskaitymas / KARTOJIMU_SK;

        vidurkis.grupavimas =
            suma.grupavimas / KARTOJIMU_SK;

        vidurkis.rusiavimas =
            suma.rusiavimas / KARTOJIMU_SK;

        vidurkis.irasymas =
            suma.irasymas / KARTOJIMU_SK;

        return vidurkis;
    }
}

// Failo nuskaitymas
double skaitytiIsFailo(
    vector<Studentas>& studentai,
    string failoPavadinimas) {

    return skaitytiIsFailoBendrai(
        studentai, failoPavadinimas, true);
}

double skaitytiIsFailo(
    list<Studentas>& studentai,
    string failoPavadinimas) {

    return skaitytiIsFailoBendrai(
        studentai, failoPavadinimas, true);
}

// Failo generavimas
void generuotiFaila(
    string failoPavadinimas,
    int studentuKiekis) {

    auto pradzia = Laikrodis::now();

    generuotiFailaSuSekla(
        failoPavadinimas,
        studentuKiekis,
        random_device{}());

    auto pabaiga = Laikrodis::now();

    cout << fixed << setprecision(3)
         << "Failas " << failoPavadinimas
         << " sugeneruotas per "
         << chrono::duration<double>(
                pabaiga - pradzia).count()
         << " s." << endl;
}

// Bendras studentu skaidymas
void padalintiStudentus(
    const vector<Studentas>& studentai,
    vector<Studentas>& maziaukieti,
    vector<Studentas>& kieti) {

    padalintiStudentusBendrai(
        studentai, maziaukieti, kieti);
}

void padalintiStudentus(
    const list<Studentas>& studentai,
    list<Studentas>& maziaukieti,
    list<Studentas>& kieti) {

    padalintiStudentusBendrai(
        studentai, maziaukieti, kieti);
}

// 1 strategija: kopijavimas
void padalintiStudentusStrategija1(
    const vector<Studentas>& studentai,
    vector<Studentas>& maziaukieti,
    vector<Studentas>& kieti) {

    padalintiStudentusBendrai(
        studentai, maziaukieti, kieti);
}

void padalintiStudentusStrategija1(
    const list<Studentas>& studentai,
    list<Studentas>& maziaukieti,
    list<Studentas>& kieti) {

    padalintiStudentusBendrai(
        studentai, maziaukieti, kieti);
}

// 2 strategija: silpnu studentu perkėlimas
void padalintiStudentusStrategija2(
    vector<Studentas>& studentai,
    vector<Studentas>& maziaukieti) {

    maziaukieti.clear();

    auto naujaPabaiga = studentai.begin();

    for (auto it = studentai.begin();
         it != studentai.end(); ++it) {

        if (it->nd.empty())
            continue;

        if (galutinisVidurkis(*it) < 5.0) {
            maziaukieti.push_back(move(*it));
        }
        else {
            if (naujaPabaiga != it)
                *naujaPabaiga = move(*it);

            ++naujaPabaiga;
        }
    }

    studentai.erase(naujaPabaiga, studentai.end());
}

void padalintiStudentusStrategija2(
    list<Studentas>& studentai,
    list<Studentas>& maziaukieti) {

    maziaukieti.clear();

    for (auto it = studentai.begin();
         it != studentai.end();) {

        if (it->nd.empty()) {
            it = studentai.erase(it);
        }
        else if (galutinisVidurkis(*it) < 5.0) {
            maziaukieti.push_back(move(*it));
            it = studentai.erase(it);
        }
        else {
            ++it;
        }
    }
}

// 3 strategija: vector partition ir perkėlimas
void padalintiStudentusStrategija3(
    vector<Studentas>& studentai,
    vector<Studentas>& maziaukieti,
    vector<Studentas>& kieti) {

    maziaukieti.clear();
    kieti.clear();

    auto riba = partition(
        studentai.begin(),
        studentai.end(),
        [](const Studentas& studentas) {
            return !studentas.nd.empty() &&
                   galutinisVidurkis(studentas) < 5.0;
        });

    maziaukieti.insert(
        maziaukieti.end(),
        make_move_iterator(studentai.begin()),
        make_move_iterator(riba));

    for (auto it = riba; it != studentai.end(); ++it) {
        if (!it->nd.empty())
            kieti.push_back(move(*it));
    }

    studentai.clear();
}

// 3 strategija: list splice
void padalintiStudentusStrategija3(
    list<Studentas>& studentai,
    list<Studentas>& maziaukieti,
    list<Studentas>& kieti) {

    maziaukieti.clear();
    kieti.clear();

    for (auto it = studentai.begin();
         it != studentai.end();) {

        auto dabartinis = it++;

        if (dabartinis->nd.empty()) {
            studentai.erase(dabartinis);
        }
        else if (galutinisVidurkis(*dabartinis) < 5.0) {
            maziaukieti.splice(
                maziaukieti.end(),
                studentai,
                dabartinis);
        }
        else {
            kieti.splice(
                kieti.end(),
                studentai,
                dabartinis);
        }
    }
}

// Rezultatu irasymas
void rasytiRezultatus(
    const vector<Studentas>& studentai,
    string failoPavadinimas,
    int pasirinkimas,
    double& rusiavimoLaikas,
    double& irasymoLaikas) {

    vector<Studentas> surikiuoti = studentai;

    auto pradzia = Laikrodis::now();
    rikiuoti(surikiuoti, pasirinkimas);
    auto pabaiga = Laikrodis::now();

    rusiavimoLaikas =
        chrono::duration<double>(pabaiga - pradzia).count();

    irasymoLaikas =
        irasytiSurikiuotus(surikiuoti, failoPavadinimas);
}

void rasytiRezultatus(
    const list<Studentas>& studentai,
    string failoPavadinimas,
    int pasirinkimas,
    double& rusiavimoLaikas,
    double& irasymoLaikas) {

    list<Studentas> surikiuoti = studentai;

    auto pradzia = Laikrodis::now();
    rikiuoti(surikiuoti, pasirinkimas);
    auto pabaiga = Laikrodis::now();

    rusiavimoLaikas =
        chrono::duration<double>(pabaiga - pradzia).count();

    irasymoLaikas =
        irasytiSurikiuotus(surikiuoti, failoPavadinimas);
}

// Visu strategiju nasumo testavimas
void vykdytiNasumoTesta() {

    cout << "\nTriju grupavimo strategiju palyginimas.\n"
         << "Konteineriai: vector ir list.\n"
         << "Kartojimu skaicius: " << KARTOJIMU_SK << "\n"
         << "Studentu kiekiai: 100000, 1000000 ir 10000000.\n"
         << "Kiekvieno bandymo metu tikrinamas rezultatu teisingumas.\n\n";

    ofstream csv("benchmark_strategijos_mazieji.csv");

    if (!csv.is_open()) {
        cerr << "Nepavyko sukurti benchmark_strategijos.csv\n";
        return;
    }

    csv << "konteineris,strategija,studentu_kiekis,kartojimas,"
           "nuskaitymas_s,grupavimas_s,rusiavimas_s,irasymas_s\n";

    try {
        for (int kiekis : STUDENTU_KIEKIAI) {

            string duomenuFailas =
                "studentai" + to_string(kiekis) + ".txt";

            cout << "\nGeneruojamas "
                 << duomenuFailas << "...\n";

            auto generavimoPradzia = Laikrodis::now();

            generuotiFailaSuSekla(
                duomenuFailas,
                kiekis,
                20261106u + kiekis);

            auto generavimoPabaiga = Laikrodis::now();

            cout << "Generavimas: "
                 << fixed << setprecision(3)
                 << chrono::duration<double>(
                        generavimoPabaiga -
                        generavimoPradzia).count()
                 << " s\n";

            for (int strategija = 1;
                 strategija <= 3;
                 ++strategija) {

                MatavimoRezultatai vectorSuma;
                MatavimoRezultatai listSuma;

                cout << "\nStrategija "
                     << strategija << "\n";

                for (int kartojimas = 1;
                     kartojimas <= KARTOJIMU_SK;
                     ++kartojimas) {

                    cout << "Dydis " << kiekis
                         << ", kartojimas "
                         << kartojimas << "/"
                         << KARTOJIMU_SK << "\n";

                    if (kartojimas % 2 == 1) {

                        MatavimoRezultatai v =
                            atliktiVienaBandyma<vector<Studentas>>(
                                duomenuFailas,
                                "vector_" + to_string(kiekis),
                                strategija);

                        irasytiCsvEilute(
                            csv, "vector", strategija,
                            kiekis, kartojimas, v);

                        pridetiRezultatus(vectorSuma, v);
                        csv.flush();

                        MatavimoRezultatai l =
                            atliktiVienaBandyma<list<Studentas>>(
                                duomenuFailas,
                                "list_" + to_string(kiekis),
                                strategija);

                        irasytiCsvEilute(
                            csv, "list", strategija,
                            kiekis, kartojimas, l);

                        pridetiRezultatus(listSuma, l);
                        csv.flush();
                    }
                    else {

                        MatavimoRezultatai l =
                            atliktiVienaBandyma<list<Studentas>>(
                                duomenuFailas,
                                "list_" + to_string(kiekis),
                                strategija);

                        irasytiCsvEilute(
                            csv, "list", strategija,
                            kiekis, kartojimas, l);

                        pridetiRezultatus(listSuma, l);
                        csv.flush();

                        MatavimoRezultatai v =
                            atliktiVienaBandyma<vector<Studentas>>(
                                duomenuFailas,
                                "vector_" + to_string(kiekis),
                                strategija);

                        irasytiCsvEilute(
                            csv, "vector", strategija,
                            kiekis, kartojimas, v);

                        pridetiRezultatus(vectorSuma, v);
                        csv.flush();
                    }
                }

                MatavimoRezultatai vectorVidurkis =
                    apskaiciuotiVidurki(vectorSuma);

                MatavimoRezultatai listVidurkis =
                    apskaiciuotiVidurki(listSuma);

                irasytiCsvEilute(
                    csv, "vector_vidurkis", strategija,
                    kiekis, 0, vectorVidurkis);

                irasytiCsvEilute(
                    csv, "list_vidurkis", strategija,
                    kiekis, 0, listVidurkis);

                csv.flush();

                cout << "Strategija " << strategija
                     << ": visi teisingumo patikrinimai sekmingi.\n";
            }
        }
    }
    catch (const exception& e) {

        cerr << "\nTestavimas sustabdytas: "
             << e.what() << endl;

        cout << "Dalinius rezultatus galima rasti "
             << "benchmark_strategijos.csv faile.\n";

        return;
    }

    csv.close();

    cout << "\nVisu strategiju testavimas baigtas.\n"
         << "Visi teisingumo patikrinimai sekmingi.\n"
         << "Rezultatai: benchmark_strategijos.csv\n";
}