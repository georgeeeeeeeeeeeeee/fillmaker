# Fill Maker
Generative MIDI drum fill instrument (VST3/AU/standalone, Lvrs/Fmkr, com.leverstudios.fillmaker). Public repo, AGPLv3, 1.0.0 released 22 Nov 2026; George uses it a lot in Live. README.md has the full feature list and the Live routing (Fill Maker on track A, drums on track B with MIDI From A).
- Engine: source/engine (juce_core only); playback: source/playback; plug-in and UI: source/plugin (Look, Panels, PatternView, PluginEditor).
- Build: cmake in build/ (ninja). Tests: FillMakerTests; CLI: fillmaker-cli generate/presets/snapshot. CI (Mac + Windows, pluginval 10) drafts a release on v* tags.
- UI screenshots of 1.0.0: docs/ui-0..3.png (1240 x 760).
Pages: [[decisions]], [[plan]], [[log]].
