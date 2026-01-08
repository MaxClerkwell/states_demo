# States - State Machine für Datei-basierte Ablaufsteuerung

Eine C++ State Machine Anwendung, die auf Dateiänderungen in einem Verzeichnis reagiert und verschiedene Zustände verwaltet.

## Beschreibung

Diese Anwendung implementiert eine State Machine mit drei Hauptzuständen:

- **Idle**: Sicherer Ausgangszustand mit Benutzerinteraktion
- **State1**: Wartet auf eine bestimmte Anzahl von Dateien im Arbeitsverzeichnis
- **State2**: Löscht alle Dateien nacheinander (älteste zuerst)

Die Anwendung erstellt automatisch ein `state_machine` Unterverzeichnis im angegebenen Basisordner und überwacht dieses auf Dateiänderungen.

## Build-Anweisungen

### Voraussetzungen

- CMake 3.16 oder höher
- C++17-fähiger Compiler (GCC, Clang, MSVC)
- Git (für das Herunterladen von Abhängigkeiten)

### Kompilieren

```bash
cmake -B build
cmake --build build
```

### Ausführen

```bash
./build/bin/states_demo /pfad/zum/basisordner
```

**Beispiel:**
```bash
./build/bin/states_demo /tmp/test
```

Dies erstellt ein Verzeichnis `/tmp/test/state_machine` und startet die State Machine.

## Verwendung

Nach dem Start befinden Sie sich im **Idle-Zustand** und können wählen:

1. **Zahl eingeben** → Wechsel zu State1
   - Geben Sie die gewünschte Anzahl Dateien ein
   - Die Anwendung wartet, bis genau diese Anzahl Dateien im Arbeitsverzeichnis vorhanden ist
   - Automatischer Rücksprung zu Idle nach Erreichen der Zielanzahl

2. **Alle Dateien leeren** → Wechsel zu State2
   - Löscht alle Dateien im Arbeitsverzeichnis nacheinander
   - Älteste Dateien werden zuerst gelöscht
   - Automatischer Rücksprung zu Idle nach vollständiger Löschung

## Abhängigkeiten

- **CLI11**: Command Line Interface Library (wird automatisch heruntergeladen)
- **Standard C++ Libraries**: filesystem, thread, chrono, iostream, vector, string, algorithm

## Projektstruktur

```
.
├── CMakeLists.txt          # CMake-Konfiguration
├── README.md              # Diese Datei
├── .gitignore             # Git-Ignore-Regeln
└── src/
    └── main.cpp           # Hauptprogramm mit State Machine
```

## Features

- ✅ Automatisches Verzeichnis-Management
- ✅ Realtime-Dateiüberwachung
- ✅ Robuste Fehlerbehandlung
- ✅ Benutzerfreundliche CLI
- ✅ Moderne C++17-Implementierung
- ✅ Cross-Platform-Unterstützung
