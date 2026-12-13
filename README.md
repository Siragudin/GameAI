# GameAI

**A lightweight, deterministic-first C++ engine for NPC conversations, memory, rumors, and decisions powered by local LLMs.**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)]()
[![API: Pure C](https://img.shields.io/badge/API-Pure%20C-lightgrey.svg)]()
[![Status: In Development](https://img.shields.io/badge/Status-In%20Development-orange.svg)]()

---

## Core Philosophy

Modern AI integration in games often treats LLMs as general-purpose chatbots bolted onto characters. **GameAI** takes a fundamentally different approach: **simulation-first AI**.

1. **Engine is the product, LLM is a swappable parameter.** Everything model-specific (`llama.cpp`, GGUF, tokenizers, chat templates, grammars) is isolated behind `IModelBackend`.
2. **Engine handles mechanics, the game defines content.** Zero hardcoded roles, items, stats, or genres in C++.
3. **Rules decide, the model voices.** Rumor propagation, relationship shifts, memory decay, and NPC-to-NPC outcomes are computed deterministically by code. In player dialogues, the model may *propose* actions or deals, but only the game validates and applies them.
4. **A small working engine beats a large lagging one.** Only active NPCs consume inference slots; sleeping NPCs simulate purely via lightweight rules.

---

## Key Features (v1.0 Target)

* **Three-Tier Memory System:**
  * *Dialogue Memory:* ephemeral per-conversation history and KV-cache slots.
  * *Personality:* persistent stats, relationship scores, and threshold-driven traits.
  * *Knowledge:* world events, rumors with confidence decay, and tracked deals/promises.
* **Deterministic Rumor & Event Engine:** Seed-reproducible gossip spread, witness weighting, confidence aggregation from multiple sources, and priority-based forgetting.
* **Strict Pure-C ABI (`GameAI.h`):** Zero STL or C++ exceptions crossing the boundary. Designed for seamless integration with **Unreal Engine, Unity (C#), Godot, Python, and Android (NDK/JNI)**.
* **Asynchronous Polling & Cancellation:** Non-blocking request queue with token budgets, cancellation checks during GPU prefill, and safe `IDLE` fallbacks on timeout.
* **Versioned Binary Serialization:** Forward- and backward-compatible save format preserving unknown fields across migrations.

---

## Repository Structure

```text
GameAI/
├── docs/              # Architecture specification (ARCHITECTURE.md) & conceptual whitepapers
├── include/           # Public Pure-C API (GameAI.h) and backend interface (GameAI_Backend.h)
├── src/               # Core engine, scheduler, memory, world rules, and backends (LlamaCpp, Mock)
├── schemas/           # Data-driven game definitions (stats, actions, events, traits)
├── examples/          # Reference integrations (Chelopark 2D sim, Space Station, Unity C#)
├── tests/             # ABI, scheduler, cancellation, token budget, and serialization tests
├── tools/             # Prompt and token budget inspector CLI
└── third_party/       # External dependencies (llama.cpp)
```

---

## Documentation & Whitepapers

* **[Architecture Specification v1.1 (RU)](docs/ARCHITECTURE.md)** — Full technical blueprint, C-API contracts, memory rules, and Definition of Done.
* **[Conceptual Whitepaper (EN)](docs/Whitepaper_game_ai.pdf)** / **[Концептуальный документ (RU)](docs/Whitepaper_game_ai_ru.pdf)** — Theoretical foundation exploring specialized simulation-native AI for interactive worlds.

---

## Roadmap

* [x] **Phase 0:** Architecture specification v1.1 & CMake project scaffold.
* [ ] **Phase 1:** Core C-API (`GameAI.h`), `MockBackend`, memory, rumors, and deals engine + unit tests.
* [ ] **Phase 2:** *Chelopark* — 2D autonomous NPC sandbox running purely on deterministic rules.
* [ ] **Phase 3:** `LlamaCppBackend` integration, `prompt_inspector` tool, and local 1B model benchmarks (60 FPS, p95 ≤ 2s).
* [ ] **Phase 4:** Multi-genre validation (*Space Station* data pack) & engine bindings (Unity / Godot / Python).

---

## Building (CMake)

```bash
git clone https://github.com
cd GameAI
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

---

## Purpose & License

This is an open, non-commercial engineering project built for the game development and simulation community.

Distributed under the **MIT License**. See [LICENSE](LICENSE) for more information.

