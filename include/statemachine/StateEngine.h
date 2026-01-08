#pragma once

#include <filesystem>
#include <vector>
#include <string>

namespace statemachine {

namespace fs = std::filesystem;

class StateEngine
{
public:
    explicit StateEngine(const fs::path& basePath);
    ~StateEngine();
    
    int exec();

private:
    enum class State
    {
        Panic,
        Idle,
        State1,
        State2,
        Exit
    };

    State currentState_ = State::Idle;
    fs::path workDir_;
    int targetCount_ = 0;
    bool wasDirectoryCreated_ = false;

    // Helper functions
    size_t countFiles() const;
    std::vector<fs::path> getSortedFiles() const;
    bool checkForProblems() const;
    void cleanup();

    // State functions
    State panic();
    State runIdle();
    State runState1();
    State runState2();
};

} // namespace statemachine