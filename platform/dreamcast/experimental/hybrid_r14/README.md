# Withdrawn R14 hybrid trial

Archived renderer sources and host model from R14. Hardware capture 13-27-23 shows missing backgrounds and black rectangles around sprites. Host pixel/depth checks passed but did not reproduce the mixed-list hardware behavior. These files are not part of the game build. Do not treat R14 frame-rate measurements as a valid speedup. Root cause remains unconfirmed.

R15 restores the preceding all-punch-through submission path, removes solid classification overhead, and retains R13 audio fixes and HUD preferences. Any future mixed-list trial needs a hardware-level transparency/depth reproduction before integration.
