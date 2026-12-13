# Changelog

## 0.0.1 (not released)

- The build pipeline: `setup.sh` pins GoldenEye-Recomp, its ReXGlue SDK fork and reKing's PS5 toolchain, builds the
  ReXGlue CLI and recompiles the game from your own `default.xex`; `build-ps5.sh` compiles it with the PS5 compiler
  (listing what still fails), then links and packages it as reKing does.
- The porting plan: `docs/PORTING.md`.
- Diagnostics on the console: `crash.txt` (the call stack at an abort), `heapcheck.txt` (heap checks that find what
  damages the heap, `ps5/heapcheck_ps5.c`, on while `HEAPCHECK=1`), and `tools/symbolize-crash.sh` for both.
- 4K by default: the game draws at 3x its 1280x720 (`resolution_scale = 3`) and VideoOut shows 3840x2160
  (`ps5_output_height`, new). Both can be lowered in `/data/reeye/ge.toml`.
- Look Up/Down is set to Upright by default (`ge_look_upright`, new): bit 0x8 of the game's settings word, set when
  the settings load or are rewritten, and at the first mission. Changing the option in the game is kept.
