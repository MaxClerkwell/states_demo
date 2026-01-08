#include "statemachine/StateEngine.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <algorithm>

namespace statemachine {

StateEngine::StateEngine(const fs::path& basePath)
{
    workDir_ = basePath / "state_machine";

    if (!fs::exists(workDir_))
    {
        fs::create_directories(workDir_);
        wasDirectoryCreated_ = true;
        std::cout << "[INFO] Arbeitsordner angelegt: " << workDir_ << "\n";
    }
    else
    {
        wasDirectoryCreated_ = false;
        std::cout << "[INFO] Verwende bestehenden Ordner: " << workDir_ << "\n";
    }

    currentState_ = State::Idle;
}

StateEngine::~StateEngine()
{
    cleanup();
}

void StateEngine::cleanup()
{
    if (wasDirectoryCreated_ && fs::exists(workDir_))
    {
        try
        {
            // Nur entfernen wenn der Ordner leer ist
            if (fs::is_empty(workDir_))
            {
                fs::remove(workDir_);
                std::cout << "[INFO] Arbeitsordner entfernt: " << workDir_ << "\n";
            }
            else
            {
                std::cout << "[INFO] Arbeitsordner nicht leer, bleibt bestehen: " << workDir_ << "\n";
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "[WARNUNG] Konnte Arbeitsordner nicht entfernen: " << e.what() << "\n";
        }
    }
}

int StateEngine::exec()
{
    currentState_ = State::Idle;

    while (currentState_ != State::Exit)
    {
        switch (currentState_)
        {
            case State::Panic:
                currentState_ = panic();
                break;
            case State::Idle:
                currentState_ = runIdle();
                break;
            case State::State1:
                currentState_ = runState1();
                break;
            case State::State2:
                currentState_ = runState2();
                break;
            case State::Exit:
                break;
        }
    }

    return 0;
}

size_t StateEngine::countFiles() const
{
    size_t count = 0;
    for (const auto& entry : fs::directory_iterator(workDir_))
    {
        if (entry.is_regular_file())
            ++count;
    }
    return count;
}

std::vector<fs::path> StateEngine::getSortedFiles() const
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

bool StateEngine::checkForProblems() const
{
    return false; // Kann später erweitert werden
}

StateEngine::State StateEngine::panic()
{
    std::cerr << "[PANIC] Unerwarteter Fehler!\n";
    return State::Exit;
}

StateEngine::State StateEngine::runIdle()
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
            return State::Exit;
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
                    return State::State1;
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
            return State::State2;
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

    return State::Exit;
}

StateEngine::State StateEngine::runState1()
{
    std::cout << "[STATE1] Warte auf insgesamt " << targetCount_ << " Dateien...\n";

    size_t lastCount = countFiles();

    while (true)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));

        if (checkForProblems()) return State::Panic;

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
            return State::Idle;
        }
    }

    return State::Exit;
}

StateEngine::State StateEngine::runState2()
{
    std::cout << "[STATE2] Lösche alle Dateien nacheinander...\n";

    while (true)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        if (checkForProblems()) return State::Panic;

        auto files = getSortedFiles();
        if (files.empty())
        {
            std::cout << "[STATE2] Alle Dateien gelöscht → zurück zu Idle\n";
            return State::Idle;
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

    return State::Exit;
}

} // namespace statemachine