# Implementing this backend in another port

Read README.md, docs/INTEGRATION.md, docs/BANK_FORMAT.md, and docs/VALIDATION.md
before making implementation changes. This archive is reference material; work
in the receiving port's own checkout and follow that project's instructions.

1. Identify the receiving game's sound owner and its actual FM/PSG/PCM semantics.
   Report any use of hardware LFO, channel-three special mode, SSG-EG, DAC streaming,
   arbitrary per-operator key masks or continuous unbounded instrument changes.
   Do not call these supported by this sampled backend without implementing and
   testing them. Do not replace the game's sequencer with the Chaotix sequencer.
2. Preserve the reference files. Initially compile the unchanged bank loader,
   voice controller and transport. Adapt their concrete game-state inputs and
   filesystem/report hooks at the target boundary. Avoid building a general
   middleware layer or silently inventing behavior to satisfy an interface.
3. Inventory the target game's normalized instruments and pitch zones from real
   native sound publications. Include SFX interruptions, restoration, fades,
   transitions and same-time retriggers, not just isolated songs. Use the same
   normalization/key calculation in the producer and runtime lookup.
4. Generate a target-specific bank offline. Keep exact instrument identity, note
   edges and timestamps. A missing patch is a coverage/implementation failure:
   never substitute a nearest patch, silence the note or hide the error.
5. Preserve the single sound consumer and queued/playing loop pinning. Do not
   overwrite AICA loops before ARM consumption, free sound RAM while ARM is live,
   reintroduce per-voice double-buffer waits, or submit simultaneously through
   another KOS channel owner. Keep controls and starts on one timestamp timeline.
6. Integrate the original game logic cadence independently of rendered frames.
   Pausing/loading is explicit. Retained retrigger flags during a volume-only
   publication must not manufacture notes. Muting is not sequencer advancement.
7. Run transport, original command trace and receiving-game coverage tests before
   connecting the whole game. Test fixtures stay outside production startup.
   Keep host, SH4 compile/link, emulator and physical hardware evidence separate.
8. Measure actual late commands, queue blocking, sample upload peaks, memory and
   audible pacing on Dreamcast. A compiling ELF or a host hash match is not
   acceptance of sound quality, coverage or hardware frame time.

Deliver concrete source changes, bank input/output hashes, memory budgets,
command-trace comparisons, known feature gaps and a reproducible build command.
Do not inherit a Chaotix-specific approximation as a newly approved tradeoff for
the receiving game. Discuss material behavior/quality compromises with its owner.
