# Dynamic Character Progression

A native C++ runtime plugin developed for Skyrim Special Edition using SKSE and CommonLibSSE NG.

The project originated from a real user request for a more immersive character progression system. Requirements evolved through testing and feedback, leading to multiple iterations of the progression logic, configuration system and runtime update workflow.

## Overview

Dynamic Character Progression is an event-driven runtime system that manages character appearance progression based on elapsed in-game time.

The current implementation focuses on dynamic hair and beard growth, while the underlying architecture was designed as a configurable progression framework featuring runtime event handling, state management and native script integration.

## Key Features

* Native C++ runtime plugin
* Event-driven architecture
* Runtime JSON configuration with fallback defaults
* Persistent progression state management
* Runtime-safe appearance updates
* Native Papyrus integration
* Separate progression systems for hair and beard
* Loading screen event detection
* Automatic gender-based progression selection
* User-configurable progression timings
* Runtime validation and error handling

## Technical Challenges

This project focuses on solving several runtime programming challenges:

* Applying appearance updates without visible transitions.
* Synchronizing progression with in-game time.
* Exposing native C++ functionality to Papyrus scripts.
* Allowing runtime customization through external JSON configuration.
* Maintaining progression consistency across gameplay sessions.
* Automatically selecting progression profiles based on character attributes.
* Providing fallback behaviour when configuration data is unavailable.
* Applying updates only during safe runtime states.

## Technologies

* C++
* SKSE
* CommonLibSSE NG
* Papyrus
* JSON
* CMake
* Visual Studio 2022

## Architecture Overview

```text
Papyrus Scripts
        │
        ▼
 Native Functions
        │
        ▼
 Runtime Plugin
        │
        ├── Configuration System
        ├── Progression System
        └── Event Handling
                 │
                 ▼
          Skyrim Runtime
```

## Project Structure

```text
src/        C++ source code
papyrus/    Papyrus scripts
config/     JSON configuration
docs/       Technical documentation
cmake/      Build configuration
```

## Current Implementation

The current implementation provides:

* Dynamic hair progression
* Dynamic beard progression
* Automatic gender-based progression selection
* Independent progression rules per character profile
* Runtime JSON configuration loading
* Fallback configuration values
* Persistent progression state management
* Loading screen event detection
* Pause and resume functionality
* Runtime validation and error handling
* Safe runtime appearance updates

## Documentation

Additional technical documentation is available in:

* docs/architecture.md

## Development Process

The project followed an iterative development process involving:

1. Requirement gathering
2. Prototype implementation
3. User testing
4. Feedback collection
5. System redesign and refinement
6. Final runtime integration

This workflow resulted in several architectural improvements, including runtime-safe updates, configurable progression timing and improved script-to-native communication.
