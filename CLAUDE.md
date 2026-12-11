# Project: TMNT II (NES) -> 1989 Arcade Engine Port
Methodology: AWS AI-DLC (Inception -> Construction Bolts -> Operations)
Game Repo (Current Dir): ~/projects/tmnt-workspace/tmnt-port
AI-DLC Control Plane: ../tmnt-aidlc-ops

## 1. Build, Test & IP Rules
* Build: cmake -B build && cmake --build build -j$(nproc)
* Test: ctest --test-dir build --output-on-failure
* Strict IP Rule: NEVER commit copyrighted 1989 Konami ROM binaries or raw audio dumps to git.

## 2. 1989 Konami GX963 Hardware Guardrails (Mandatory)
* Zero Floating-Point Math: Never use float or double inside custom/stages/, custom/bosses/, or custom/entities/. Use fixed-point integers only.
* Zero Heap Allocation: Never call malloc(), calloc(), realloc(), free(), or new in gameplay loops. Use pre-allocated static structs sized for 16KB Work RAM.
* Code Location: All new gameplay code goes under custom/. Never add files under src/: tools/decompile.py deletes them.
* Platform Isolation: Keep all #include <SDL3/...> calls out of gameplay logic modules (freestanding C11).
* Art Limits: Align custom sprites/tiles to a 16x16 pixel meta-tile grid and <= 15 opaque colors + index 0 transparency.

## 3. Local Builder Rules (claude-local / 16GB VRAM)
* Implement ONLY ONE [ ] item from ../tmnt-aidlc-ops/BOLT_PLAN.md per session.
* Touch at most 1-3 files per task and keep active context under 32K tokens.
* Read ../tmnt-aidlc-ops/docs/ARCHITECTURE.md before writing code.
* DoD: Build cleanly -> pass tests -> mark [x] in ../tmnt-aidlc-ops/BOLT_PLAN.md -> git commit in tmnt-port.
