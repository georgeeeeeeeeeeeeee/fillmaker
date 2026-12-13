# Decisions (locked)
Made 14 Dec 2026 from memory notes, the README and the commit history.
- F1 (20 Nov 2026) George's spec ("PROJECT: FILL MAKER") is the feature list; built in one pass. Check: README "What's in it" matches the plug-in.
- F2 (21 Nov 2026) Released as free and open source: AGPLv3, public repo, history on the no-reply email. Check: LICENSE is AGPLv3; `git log --format=%ae | sort -u` shows only the no-reply address.
- F3 (22 Nov 2026) 1.0.0 published (Mac universal VST3/AU/standalone, Windows x64 VST3). Parameter IDs are fixed from here (saved sets and automation). Check: the parameter IDs in PluginProcessor.cpp match tag v1.0.0.
- F4 (14 Dec 2026) The UI moves to the shared Lever look (lever-design kit), George: "Fill maker" (first of the older plug-ins). Layout by mockup first, built after his OK. Check: wiki/plan.md phase 1.
