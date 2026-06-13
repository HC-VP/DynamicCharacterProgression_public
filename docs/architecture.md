# Architecture

## Project Context

This project originated from a real user request for a more immersive character progression experience.

The initial objective was simple: allow a character's appearance to evolve naturally over time. However, user testing quickly revealed several immersion and usability issues, leading to multiple design iterations.

Feedback-driven improvements included:

* Delaying appearance updates until loading screen transitions to avoid visible changes during gameplay.
* Separating hair and beard progression systems to create a more natural growth pace.
* Introducing external JSON configuration to allow progression tuning without recompilation.
* Adding pause and resume functionality to support user customization.
* Improving runtime validation and fallback behaviour.

As a result, the project evolved from a simple appearance swapping prototype into a configurable event-driven runtime progression system. 
The project followed an iterative development process involving requirement gathering, implementation, testing, user feedback and subsequent refinements.

## Project Goal

Dynamic Character Progression is a native C++ runtime plugin that manages character appearance progression based on elapsed in-game time and runtime events.

The current implementation focuses on dynamic hair and beard growth for Skyrim Special Edition using SKSE and CommonLibSSE NG.

## Technologies

* C++
* SKSE
* CommonLibSSE NG
* Papyrus
* JSON
* CMake
* Visual Studio 2022

## High-Level Flow

```text
Game Starts
    │
    ▼
SKSE Loads Plugin
    │
    ▼
Plugin Initialization
    │
    ├── Logging Setup
    ├── Event Registration
    └── Native Function Registration
    │
    ▼
JSON Configuration Loaded
    │
    ▼
Runtime Events Monitored
    │
    ▼
Progression State Evaluated
    │
    ▼
Safe Appearance Update
```

## System Architecture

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
        │
        ├── Progression System
        │
        └── Event Handling
                 │
                 ▼
          Skyrim Runtime
```

## Main Components

### Plugin Core

Responsible for:

* SKSE initialization
* Messaging registration
* Logging setup
* Runtime coordination

### Configuration System

Responsible for:

* Runtime JSON loading
* Configuration validation
* Fallback default values
* Error recovery

### Progression System

Responsible for:

* Character profile detection
* Hair progression tracking
* Beard progression tracking
* Progression rule evaluation
* Time calculations
* Stage validation
* Pause and resume logic

### Runtime Event Handling

Responsible for:

* Loading screen detection
* Runtime state monitoring
* Safe update timing
* Event-driven execution

### Papyrus Interface

Responsible for:

* Native function registration
* Communication between scripts and C++
* Gameplay integration



## Key Technical Features

### Event-Driven Architecture

The plugin reacts to game events rather than relying on continuous polling whenever possible.

### External Configuration

Progression timings are loaded from JSON files at runtime, allowing users to modify behaviour without recompilation.

### Runtime Safety

Appearance updates are deferred until loading screen transitions to avoid visible character changes during gameplay.

### Script Integration

Native C++ functionality is exposed to Papyrus scripts, enabling communication between gameplay scripts and the runtime plugin.



## Core Design Challenge

Updating a character's appearance in real time can create visible transitions and immersion-breaking artifacts.

To solve this problem, appearance updates are deferred until loading screen transitions, ensuring that all modifications occur during safe runtime states.

### Automatic Profile Selection

The system automatically selects the appropriate progression profile based on character attributes, allowing different progression rules to coexist within the same runtime framework.



## Technical Challenges

### Invisible Runtime Updates

Appearance changes are delayed until loading screen transitions to avoid visible character morphing during gameplay.

### External Configuration

Growth timings are stored in a JSON file, allowing progression values to be modified without recompiling the plugin.

### Persistent State

The system keeps track of progression stages and elapsed time so that character progression remains consistent between sessions.



## Current Implementation

The current implementation includes:

* Automatic character profile detection
* Dynamic hair progression stages
* Dynamic beard progression stages
* Independent progression timing systems
* Runtime JSON configuration loading
* Fallback configuration values
* Persistent progression state management
* Loading screen event detection
* Pause and resume functionality
* Runtime validation and error handling
* Native Papyrus integration
* Safe runtime appearance updates

