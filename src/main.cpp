// statemachine.cpp
#include <iostream>
#include <filesystem>
#include <vector>
#include <thread>
#include <chrono>
#include <string>
#include <algorithm>
#include <CLI/CLI.hpp>

namespace fs = std::filesystem;

namespace local
{
    struct StateEngine_T
    {
    private:
        enum class State_T
        {
            Panic_S,
            Idle_S,
            State1_S,
            State2_S,
            Exit_S
        };

        State_T currentState_ = State_T::Idle_S;
        fs::path workDir_;              // z. B. /tmp/test/state_machine
        int targetCount_ = 0;           // Nur für State1 relevant: gewünschte Dateianzahl

        // Hilfsfunktion: Anzahl Dateien im Arbeitsordner (nur reguläre Dateien)
        size_t countFiles() const
        {
            size_t count = 0;
            for (const auto& entry : fs::directory_iterator(workDir_))
            {
                if (entry.is_regular_file())
                    ++count;
            }
            return count;
        }

        // Alle Dateien als Vektor (nach Änderungszeit sortiert, älteste zuerst)
        std::vector<fs::path> getSortedFiles() const
        {
            std::vector<fs::path> files;
            for (const auto& entry : fs::directory_iterator(workDir_))
            {
                if (entry.is_regular_file())
                    files.push_back(entry.path());
            }
            std::sort(files.begin(), files.end(),
                      [](const fs::path& a, const fs::path& b)
                      {
                          return fs::last_write_time(a) < fs::last_write_time(b);
                      });
            return files;
        }

        // -------------------------------------------------------------
        // Transition Guards
        // -------------------------------------------------------------
        bool checkForProblems() const { return false; } // Kann später erweitert werden

        // -------------------------------------------------------------
        // State-Funktionen
        // -------------------------------------------------------------
        State_T panic()
        {
            std::cerr << "[PANIC] Unerwarteter Fehler!\n";
            return State_T::Exit_S;
        }

        State_T runIdle()
        {
            std::cout << "\n[IDLE] Sicherer Zustand – wähle eine Aktion:\n"
                      << "   1) Zahl eingeben → in State1 wechseln (warte auf genau diese Anzahl Dateien)\n"
                      << "   2) Alle Dateien leeren → in State2 wechseln\n"
                      << "Deine Wahl (1 oder 2): ";

            std::string input;
            while (true)
            {
                std::cout << "> ";
                std::cout.flush();

                if (!std::getline(std::cin, input))
                {
                    std::cout << "\n[INFO] Eingabe beendet (STRG+D/STRG+C) → Programmende\n";
                    return State_T::Exit_S;
                }

                if (input == "1")
                {
                    std::cout << "Wie viele Dateien sollen gewartet werden? ";
                    std::string numStr;
                    if (std::getline(std::cin, numStr))
                    {
                        try
                        {
                            int n = std::stoi(numStr);
                            if (n <= 0)
                            {
                                std::cout << "[FEHLER] Bitte eine positive Zahl eingeben.\n";
                                continue;
                            }
                            targetCount_ = n;

                            size_t current = countFiles();
                            if (current >= static_cast<size_t>(n))
                            {
                                std::cout << "[INFO] Bereits " << current << " Dateien vorhanden (>= " << n
                                          << ") → sofort zurück zu Idle.\n";
                                continue; // Bleibt in Idle
                            }

                            std::cout << "[TRANSITION] Wechsel zu State1 – warte auf " << n << " Dateien.\n";
                            return State_T::State1_S;
                        }
                        catch (...)
                        {
                            std::cout << "[FEHLER] Ungültige Zahl.\n";
                        }
                    }
                }
                else if (input == "2")
                {
                    if (countFiles() == 0)
                    {
                        std::cout << "[INFO] Ordner ist bereits leer → nichts zu tun.\n";
                        continue;
                    }
                    std::cout << "[TRANSITION] Wechsel zu State2 – lösche alle Dateien.\n";
                    return State_T::State2_S;
                }
                else
                {
                    std::cout << "[FEHLER] Bitte nur '1' oder '2' eingeben.\n";
                }

                std::cout << "\n[IDLE] Sicherer Zustand – wähle eine Aktion:\n"
                          << "   1) Zahl eingeben → in State1 wechseln\n"
                          << "   2) Alle Dateien leeren → in State2 wechseln\n"
                          << "Deine Wahl (1 oder 2): ";
            }

            return State_T::Exit_S;
        }

        State_T runState1()
        {
            std::cout << "[STATE1] Warte auf insgesamt " << targetCount_ << " Dateien...\n";

            size_t lastCount = countFiles();

            while (true)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(300));

                if (checkForProblems()) return State_T::Panic_S;

                size_t current = countFiles();

                if (current > lastCount)
                {
                    size_t toGo = (current >= static_cast<size_t>(targetCount_)) ? 0 : targetCount_ - current;
                    std::cout << "neue Datei gefunden, jetzt " << current
                              << " Dateien vorhanden, " << toGo << " to go\n";
                    lastCount = current;
                }

                if (current >= static_cast<size_t>(targetCount_))
                {
                    std::cout << "[STATE1] Ziel erreicht (" << targetCount_ << " Dateien) → zurück zu Idle\n";
                    return State_T::Idle_S;
                }
            }

            return State_T::Exit_S;
        }

        State_T runState2()
        {
            std::cout << "[STATE2] Lösche alle Dateien nacheinander...\n";

            while (true)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));

                if (checkForProblems()) return State_T::Panic_S;

                auto files = getSortedFiles();
                if (files.empty())
                {
                    std::cout << "[STATE2] Alle Dateien gelöscht → zurück zu Idle\n";
                    return State_T::Idle_S;
                }

                const auto& oldest = files.front();
                std::string filename = oldest.filename().string();

                try
                {
                    fs::remove(oldest);
                    size_t remaining = countFiles();
                    std::cout << "Datei " << filename << " wurde gelöscht, verbleiben "
                              << remaining << " Dateien\n";
                }
                catch (const std::exception& e)
                {
                    std::cerr << "[FEHLER] Konnte Datei nicht löschen: " << filename << " (" << e.what() << ")\n";
                }
            }

            return State_T::Exit_S;
        }

    public:
        int exec()
        {
            currentState_ = State_T::Idle_S;

            while (currentState_ != State_T::Exit_S)
            {
                switch (currentState_)
                {
                    case State_T::Panic_S:
                        currentState_ = panic();
                        break;
                    case State_T::Idle_S:
                        currentState_ = runIdle();
                        break;
                    case State_T::State1_S:
                        currentState_ = runState1();
                        break;
                    case State_T::State2_S:
                        currentState_ = runState2();
                        break;
                    case State_T::Exit_S:
                        break;
                }
            }

            return 0;
        }

        explicit StateEngine_T(const fs::path& basePath)
        {
            workDir_ = basePath / "state_machine";

            if (!fs::exists(workDir_))
            {
                fs::create_directories(workDir_);
                std::cout << "[INFO] Arbeitsordner angelegt: " << workDir_ << "\n";
            }
            else
            {
                std::cout << "[INFO] Verwende bestehenden Ordner: " << workDir_ << "\n";
            }

            currentState_ = State_T::Idle_S;
        }
    };
}

int main(int argc, char** argv)
{
    CLI::App app{"State-Machine für Datei-basierte Ablaufsteuerung (zwei Terminals)"};

    std::string basePathStr;
    app.add_option("base_folder", basePathStr, "Pfad zum Basisordner (state_machine wird darin angelegt)")
        ->required()
        ->check(CLI::ExistingDirectory);

    CLI11_PARSE(app, argc, argv);

    fs::path basePath = basePathStr;

    try
    {
        local::StateEngine_T engine(basePath);
        return engine.exec();
    }
    catch (const std::exception& e)
    {
        std::cerr << "[KRITISCHER FEHLER] " << e.what() << "\n";
        return 1;
    }
}