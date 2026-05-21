
#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <ncurses.h>
#include <chrono>
#include <atomic>

using namespace std;

// Zmienne globalne
vector<mutex*> widelce;
vector<bool> jedzenie;
atomic<bool> zatrzymaj_symulacje(false);
int liczba_filozofow;

// Akcje filozofów
void filozof(int id) {
    int lewy = id;
    int prawy = (id + 1) % liczba_filozofow;

    while (!zatrzymaj_symulacje) {
        // Myślenie
        {
            lock_guard<mutex> blokada_lewego(*widelce[lewy]);
            lock_guard<mutex> blokada_prawego(*widelce[prawy]);
            jedzenie[id] = false;
        }
        this_thread::sleep_for(chrono::milliseconds(300));

        // Głód
        {
            lock_guard<mutex> blokada_lewego(*widelce[lewy]);
            lock_guard<mutex> blokada_prawego(*widelce[prawy]);
            jedzenie[id] = false;
        }
        this_thread::sleep_for(chrono::milliseconds(300));

        // Jedzenie
        unique_lock<mutex> blokada_lewego(*widelce[lewy], defer_lock);
        unique_lock<mutex> blokada_prawego(*widelce[prawy], defer_lock);
        lock(blokada_lewego, blokada_prawego);
        jedzenie[id] = true;
        this_thread::sleep_for(chrono::milliseconds(500));
        jedzenie[id] = false;
    }
}

// Wątek wizualizacji
void wyswietlanie() {
    initscr();
    //komendy pozwalajace na uzycie wygodne '0' do wyjscia z programu
    noecho();
    cbreak();
    nodelay(stdscr, TRUE);

    while (!zatrzymaj_symulacje) {
        clear();
        mvprintw(0, 0, "Symulacja ucztujacych filozofow");

        // Wyświetlanie stanu filozofów i widelców
        for (int i = 0; i < liczba_filozofow; ++i) {
            // Stan widelca
            string stan_widelca = "WOLNY";
            if (!widelce[i]->try_lock()) {
                stan_widelca = "ZAJETY";
            } else {
                widelce[i]->unlock();
            }

            mvprintw(i * 2 + 1, 40, "Widelec %d: %s", i, stan_widelca.c_str());

            // Stan filozofa
            string stan_filozofa = jedzenie[i] ? "JE" : "GLODNY";
            mvprintw(i * 2 + 2, 0, "Filozof %d: %s", i, stan_filozofa.c_str());
        }

        mvprintw(liczba_filozofow * 2 + 2, 0, "Wcisnij '0', aby zakonczyc.");
        refresh();

        if (getch() == '0') {
            zatrzymaj_symulacje = true;
        }

        this_thread::sleep_for(chrono::milliseconds(200));
    }

    endwin();
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Uzycie: " << argv[0] << " <liczba_filozofow>" << endl;
        return 1;
    }

    liczba_filozofow = stoi(argv[1]);
    if (liczba_filozofow < 5) {
        cerr << "Liczba filozofow musi wynosic co najmniej 5." << endl;
        return 1;
    }

    // Inicjalizacja
    widelce.resize(liczba_filozofow);
    jedzenie.resize(liczba_filozofow, false);

    for (int i = 0; i < liczba_filozofow; ++i) {
        widelce[i] = new mutex();
    }

    vector<thread> watki_filozofow;
    for (int i = 0; i < liczba_filozofow; ++i) {
        watki_filozofow.emplace_back(filozof, i);
    }

    thread watek_wyswietlania(wyswietlanie);

    for (auto& watek : watki_filozofow) {
        watek.join();
    }
    watek_wyswietlania.join();

    for (int i = 0; i < liczba_filozofow; ++i) {
        delete widelce[i];
    }

    return 0;
}