#include <iostream>
#include <filesystem>
#include <CLI/CLI.hpp>
#include "statemachine/StateEngine.h"

namespace fs = std::filesystem;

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
        statemachine::StateEngine engine(basePath);
        return engine.exec();
    }
    catch (const std::exception& e)
    {
        std::cerr << "[KRITISCHER FEHLER] " << e.what() << "\n";
        return 1;
    }
}