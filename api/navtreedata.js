/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "Player12", "index.html", [
    [ "Save migrations and save protocol", "index.html", "index" ],
    [ "Contributing to Player12", "md_CONTRIBUTING.html", [
      [ "Choose a starting point", "md_CONTRIBUTING.html#autotoc_md13", null ],
      [ "Your first pull request", "md_CONTRIBUTING.html#autotoc_md14", null ],
      [ "Set up for code changes", "md_CONTRIBUTING.html#autotoc_md15", null ],
      [ "Check your change", "md_CONTRIBUTING.html#autotoc_md16", null ],
      [ "Code and documentation conventions", "md_CONTRIBUTING.html#autotoc_md17", null ],
      [ "Names, credit and licence", "md_CONTRIBUTING.html#autotoc_md18", null ]
    ] ],
    [ "Contributors", "md_CONTRIBUTORS.html", [
      [ "Add your name", "md_CONTRIBUTORS.html#autotoc_md20", null ]
    ] ],
    [ "AI Guidelines", "md_AI__GUIDELINES.html", [
      [ "1. The Core Philosophy", "md_AI__GUIDELINES.html#autotoc_md22", null ],
      [ "2. Mandatory Declaration", "md_AI__GUIDELINES.html#autotoc_md23", null ],
      [ "3. Expectations for Reviewers", "md_AI__GUIDELINES.html#autotoc_md24", null ],
      [ "4. Expectations for AI Agents", "md_AI__GUIDELINES.html#autotoc_md25", null ]
    ] ],
    [ "Architecture", "md_docs_2ARCHITECTURE.html", [
      [ "Build targets", "md_docs_2ARCHITECTURE.html#autotoc_md27", null ],
      [ "Core model", "md_docs_2ARCHITECTURE.html#autotoc_md28", null ],
      [ "Match engine and scheduling", "md_docs_2ARCHITECTURE.html#autotoc_md29", null ],
      [ "Persistence", "md_docs_2ARCHITECTURE.html#autotoc_md30", null ],
      [ "Controller", "md_docs_2ARCHITECTURE.html#autotoc_md31", null ],
      [ "GUI", "md_docs_2ARCHITECTURE.html#autotoc_md32", null ],
      [ "Balance lab", "md_docs_2ARCHITECTURE.html#autotoc_md33", null ],
      [ "Tests", "md_docs_2ARCHITECTURE.html#autotoc_md34", null ]
    ] ],
    [ "Reproducible builds", "md_docs_2development_2builds.html", [
      [ "Fast builds", "md_docs_2development_2builds.html#autotoc_md36", null ],
      [ "Presets", "md_docs_2development_2builds.html#autotoc_md37", null ],
      [ "clang-tidy", "md_docs_2development_2builds.html#autotoc_md38", null ],
      [ "Dependency updates", "md_docs_2development_2builds.html#autotoc_md39", null ]
    ] ],
    [ "Design notes recovered from Spec Kitty", "md_docs_2development_2design-notes.html", [
      [ "Source provenance", "md_docs_2development_2design-notes.html#autotoc_md41", null ],
      [ "Rationale that still applies", "md_docs_2development_2design-notes.html#autotoc_md42", null ],
      [ "Planned contracts versus current implementation", "md_docs_2development_2design-notes.html#autotoc_md43", null ],
      [ "This documentation and extension pass", "md_docs_2development_2design-notes.html#autotoc_md44", null ]
    ] ],
    [ "Extending and modding", "md_docs_2development_2extending-and-modding.html", [
      [ "Edit data without rebuilding", "md_docs_2development_2extending-and-modding.html#autotoc_md46", null ],
      [ "Per-match settings for C++ tools", "md_docs_2development_2extending-and-modding.html#autotoc_md47", null ],
      [ "Choose the smallest behavior extension", "md_docs_2development_2extending-and-modding.html#autotoc_md48", null ],
      [ "Validate a behavior change", "md_docs_2development_2extending-and-modding.html#autotoc_md49", null ]
    ] ],
    [ "Match engine: implementation and rationale", "md_docs_2development_2match-engine.html", [
      [ "Ownership and data flow", "md_docs_2development_2match-engine.html#autotoc_md51", null ],
      [ "Coordinates and clocks", "md_docs_2development_2match-engine.html#autotoc_md52", null ],
      [ "One authoritative simulation step", "md_docs_2development_2match-engine.html#autotoc_md53", [
        [ "Round the pitch", "md_docs_2development_2match-engine.html#autotoc_md54", null ],
        [ "Training pitches", "md_docs_2development_2match-engine.html#autotoc_md55", null ],
        [ "Training sessions", "md_docs_2development_2match-engine.html#autotoc_md56", null ]
      ] ],
      [ "Choosing an advance API", "md_docs_2development_2match-engine.html#autotoc_md57", null ],
      [ "Ball flight, contacts and rules", "md_docs_2development_2match-engine.html#autotoc_md58", [
        [ "Calibrating finishing without changing keeper reach", "md_docs_2development_2match-engine.html#autotoc_md59", null ]
      ] ],
      [ "Determinism, replay and observation", "md_docs_2development_2match-engine.html#autotoc_md60", null ],
      [ "Implementation map and checks", "md_docs_2development_2match-engine.html#autotoc_md61", null ]
    ] ],
    [ "Player behavior: from attributes to actions", "md_docs_2development_2player-behavior.html", [
      [ "Persistent player versus match slot", "md_docs_2development_2player-behavior.html#autotoc_md63", [
        [ "Habits and taught positions", "md_docs_2development_2player-behavior.html#autotoc_md64", null ]
      ] ],
      [ "Behavior between matches", "md_docs_2development_2player-behavior.html#autotoc_md65", null ],
      [ "Team phase and coordinated assignments", "md_docs_2development_2player-behavior.html#autotoc_md66", null ],
      [ "Shape, roles and duties", "md_docs_2development_2player-behavior.html#autotoc_md67", null ],
      [ "Off-ball intentions and physical movement", "md_docs_2development_2player-behavior.html#autotoc_md68", null ],
      [ "On-ball choice and execution", "md_docs_2development_2player-behavior.html#autotoc_md69", null ],
      [ "Defending, keepers and external control", "md_docs_2development_2player-behavior.html#autotoc_md70", null ],
      [ "Reproducing a suspicious decision", "md_docs_2development_2player-behavior.html#autotoc_md71", null ]
    ] ],
    [ "Possession migration close-out", "md_docs_2development_2possession-validation.html", [
      [ "Evidence and reproduction", "md_docs_2development_2possession-validation.html#autotoc_md73", null ],
      [ "Scenario coverage", "md_docs_2development_2possession-validation.html#autotoc_md74", null ],
      [ "Ownership and compatibility audit", "md_docs_2development_2possession-validation.html#autotoc_md75", null ],
      [ "Remaining acceptance and follow-ups", "md_docs_2development_2possession-validation.html#autotoc_md76", null ]
    ] ],
    [ "Possession architecture", "md_docs_2development_2possession.html", [
      [ "Storage and mutation ownership", "md_docs_2development_2possession.html#autotoc_md78", null ],
      [ "Read queries and compatibility meanings", "md_docs_2development_2possession.html#autotoc_md79", null ],
      [ "Foot-control policy", "md_docs_2development_2possession.html#autotoc_md80", [
        [ "Claim expiry", "md_docs_2development_2possession.html#autotoc_md81", null ]
      ] ],
      [ "Friendly collection and receiver preference", "md_docs_2development_2possession.html#autotoc_md82", null ],
      [ "Version selection and persistence", "md_docs_2development_2possession.html#autotoc_md83", null ],
      [ "Boundary checks and diagnostics", "md_docs_2development_2possession.html#autotoc_md84", null ]
    ] ],
    [ "Building and releasing desktop packages", "md_docs_2development_2release.html", [
      [ "Development builds for main commits", "md_docs_2development_2release.html#autotoc_md89", null ],
      [ "Cutting a release", "md_docs_2development_2release.html#autotoc_md90", null ],
      [ "What each job does", "md_docs_2development_2release.html#autotoc_md91", null ],
      [ "Package layout and runtime paths", "md_docs_2development_2release.html#autotoc_md92", [
        [ "Crash reports and save recovery", "md_docs_2development_2release.html#autotoc_md93", null ]
      ] ],
      [ "Building a package locally (Linux)", "md_docs_2development_2release.html#autotoc_md94", null ],
      [ "Known limitations", "md_docs_2development_2release.html#autotoc_md95", null ]
    ] ],
    [ "Runtime editor architecture", "md_docs_2development_2runtime-editor.html", [
      [ "Persistence", "md_docs_2development_2runtime-editor.html#autotoc_md97", null ],
      [ "Runtime replacement", "md_docs_2development_2runtime-editor.html#autotoc_md98", null ],
      [ "Preserving custom data", "md_docs_2development_2runtime-editor.html#autotoc_md99", null ],
      [ "Extending a page or feature", "md_docs_2development_2runtime-editor.html#autotoc_md100", null ],
      [ "Checks", "md_docs_2development_2runtime-editor.html#autotoc_md101", null ]
    ] ],
    [ "Sandbox activity and Tools pages", "md_docs_2development_2sandbox-activities.html", [
      [ "Validation", "md_docs_2development_2sandbox-activities.html#autotoc_md103", null ],
      [ "Matches", "md_docs_2development_2sandbox-activities.html#autotoc_md104", null ],
      [ "Running a drill", "md_docs_2development_2sandbox-activities.html#autotoc_md105", null ],
      [ "Scrollbars", "md_docs_2development_2sandbox-activities.html#autotoc_md106", null ],
      [ "True View", "md_docs_2development_2sandbox-activities.html#autotoc_md107", null ],
      [ "Technique Bench", "md_docs_2development_2sandbox-activities.html#autotoc_md108", null ],
      [ "Contact Difficulty", "md_docs_2development_2sandbox-activities.html#autotoc_md109", null ],
      [ "Live training sessions", "md_docs_2development_2sandbox-activities.html#autotoc_md110", null ],
      [ "Drill Measure", "md_docs_2development_2sandbox-activities.html#autotoc_md111", null ],
      [ "Shot Map", "md_docs_2development_2sandbox-activities.html#autotoc_md112", null ],
      [ "Embedded recordings and analysis", "md_docs_2development_2sandbox-activities.html#autotoc_md113", null ]
    ] ],
    [ "Shared Sandbox engine settings", "md_docs_2development_2sandbox-engine-settings.html", [
      [ "Validation", "md_docs_2development_2sandbox-engine-settings.html#autotoc_md115", null ]
    ] ],
    [ "Sandbox sidebar", "md_docs_2development_2sandbox-sidebar.html", null ],
    [ "Sandbox splash", "md_docs_2development_2sandbox-splash.html", [
      [ "Timing", "md_docs_2development_2sandbox-splash.html#autotoc_md118", null ],
      [ "Validation", "md_docs_2development_2sandbox-splash.html#autotoc_md119", null ]
    ] ],
    [ "Tests and tools", "md_docs_2development_2testing.html", [
      [ "Lanes, labels and shards", "md_docs_2development_2testing.html#autotoc_md121", null ],
      [ "Shared fixtures (<tt>test/support/test_worlds.h</tt>)", "md_docs_2development_2testing.html#autotoc_md122", null ],
      [ "Run one area first", "md_docs_2development_2testing.html#autotoc_md123", null ],
      [ "Balance lab", "md_docs_2development_2testing.html#autotoc_md124", null ],
      [ "Screenshots", "md_docs_2development_2testing.html#autotoc_md125", null ],
      [ "Performance benchmarks", "md_docs_2development_2testing.html#autotoc_md126", null ],
      [ "Historical calibration failures", "md_docs_2development_2testing.html#autotoc_md127", null ]
    ] ],
    [ "Website documentation rendering", "md_docs_2development_2website.html", [
      [ "Lists and code examples", "md_docs_2development_2website.html#autotoc_md129", null ],
      [ "Diagram sizing and themes", "md_docs_2development_2website.html#autotoc_md130", null ],
      [ "Rendering repair walkthrough", "md_docs_2development_2website.html#autotoc_md131", null ],
      [ "Media and publication size", "md_docs_2development_2website.html#autotoc_md132", null ]
    ] ],
    [ "Controls", "md_docs_2user_2controls.html", [
      [ "Anywhere in the game", "md_docs_2user_2controls.html#autotoc_md134", null ],
      [ "Main menu and club choice", "md_docs_2user_2controls.html#autotoc_md135", null ],
      [ "Management screens", "md_docs_2user_2controls.html#autotoc_md136", [
        [ "Back and Forward", "md_docs_2user_2controls.html#autotoc_md137", null ],
        [ "Sidebar hubs", "md_docs_2user_2controls.html#autotoc_md138", null ],
        [ "Mouse on management screens", "md_docs_2user_2controls.html#autotoc_md139", null ]
      ] ],
      [ "Match day", "md_docs_2user_2controls.html#autotoc_md140", [
        [ "Playback", "md_docs_2user_2controls.html#autotoc_md141", null ],
        [ "Substitutions board and tactics", "md_docs_2user_2controls.html#autotoc_md142", null ],
        [ "Touchline shouts", "md_docs_2user_2controls.html#autotoc_md143", null ],
        [ "3D cameras", "md_docs_2user_2controls.html#autotoc_md144", null ],
        [ "Mouse in the match view", "md_docs_2user_2controls.html#autotoc_md145", null ],
        [ "Play mode", "md_docs_2user_2controls.html#autotoc_md146", null ]
      ] ],
      [ "Where your files are", "md_docs_2user_2controls.html#autotoc_md147", null ]
    ] ],
    [ "Saves, settings and troubleshooting", "md_docs_2user_2files-and-troubleshooting.html", [
      [ "Recover a save", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md149", null ],
      [ "Report a problem", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md150", null ],
      [ "Use an isolated test career", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md151", null ],
      [ "Player12 and earlier careers", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md152", null ]
    ] ],
    [ "Getting started", "md_docs_2user_2getting-started.html", [
      [ "1. Start a career", "md_docs_2user_2getting-started.html#autotoc_md154", null ],
      [ "2. Your first day", "md_docs_2user_2getting-started.html#autotoc_md155", null ],
      [ "3. Get to know the squad", "md_docs_2user_2getting-started.html#autotoc_md156", null ],
      [ "4. Lineup and tactics", "md_docs_2user_2getting-started.html#autotoc_md157", null ],
      [ "5. Training and staff", "md_docs_2user_2getting-started.html#autotoc_md158", null ],
      [ "6. Scouting and transfers", "md_docs_2user_2getting-started.html#autotoc_md159", null ],
      [ "7. The youth academy", "md_docs_2user_2getting-started.html#autotoc_md160", null ],
      [ "8. Advancing the calendar", "md_docs_2user_2getting-started.html#autotoc_md161", null ],
      [ "9. Match day", "md_docs_2user_2getting-started.html#autotoc_md162", [
        [ "3D camera controls", "md_docs_2user_2getting-started.html#autotoc_md163", null ]
      ] ],
      [ "10. Beyond the first season", "md_docs_2user_2getting-started.html#autotoc_md164", null ],
      [ "Tips", "md_docs_2user_2getting-started.html#autotoc_md165", null ]
    ] ],
    [ "In-game editor", "md_docs_2user_2in-game-editor.html", null ],
    [ "Install and run", "md_docs_2user_2installation.html", [
      [ "Download and play", "md_docs_2user_2installation.html#autotoc_md168", null ],
      [ "Build from source", "md_docs_2user_2installation.html#autotoc_md169", [
        [ "Linux", "md_docs_2user_2installation.html#autotoc_md170", null ],
        [ "macOS", "md_docs_2user_2installation.html#autotoc_md171", null ],
        [ "Windows", "md_docs_2user_2installation.html#autotoc_md172", null ],
        [ "Other build options", "md_docs_2user_2installation.html#autotoc_md173", null ]
      ] ],
      [ "Running", "md_docs_2user_2installation.html#autotoc_md174", null ]
    ] ],
    [ "Worlds: play, build and share", "md_docs_2user_2world-editor.html", [
      [ "Start a career in another world", "md_docs_2user_2world-editor.html#autotoc_md176", null ],
      [ "Build a world", "md_docs_2user_2world-editor.html#autotoc_md177", null ],
      [ "Problems", "md_docs_2user_2world-editor.html#autotoc_md178", null ],
      [ "Combine worlds", "md_docs_2user_2world-editor.html#autotoc_md179", null ],
      [ "Save and share", "md_docs_2user_2world-editor.html#autotoc_md180", null ]
    ] ],
    [ "Feature tour", "md_docs_2project_2features.html", [
      [ "Screenshots", "md_docs_2project_2features.html#autotoc_md182", null ]
    ] ],
    [ "Roadmap", "md_docs_2project_2roadmap.html", [
      [ "Start from what already works", "md_docs_2project_2roadmap.html#autotoc_md184", null ],
      [ "First priority: make existing decisions easier", "md_docs_2project_2roadmap.html#autotoc_md185", null ],
      [ "Release confidence and football quality", "md_docs_2project_2roadmap.html#autotoc_md186", null ],
      [ "In-game editing: safe changes before arbitrary worlds", "md_docs_2project_2roadmap.html#autotoc_md187", [
        [ "1. Edit supported data for a new career", "md_docs_2project_2roadmap.html#autotoc_md188", null ],
        [ "2. Make creations shareable and recoverable", "md_docs_2project_2roadmap.html#autotoc_md189", null ],
        [ "3. Separate countries from today's league-pyramid convention", "md_docs_2project_2roadmap.html#autotoc_md190", null ],
        [ "4. Expose competition rules, then expand supported formats", "md_docs_2project_2roadmap.html#autotoc_md191", null ]
      ] ],
      [ "Friendlies, invitations and summer competitions", "md_docs_2project_2roadmap.html#autotoc_md192", null ],
      [ "Community building: people and ownership", "md_docs_2project_2roadmap.html#autotoc_md193", null ],
      [ "Turn the roadmap into a contribution", "md_docs_2project_2roadmap.html#autotoc_md194", null ]
    ] ],
    [ "Add yourself as a player", "md_docs_2contributing_2player-cameo.html", [
      [ "1. Add the player in the World editor", "md_docs_2contributing_2player-cameo.html#autotoc_md196", null ],
      [ "2. Or add one line by hand", "md_docs_2contributing_2player-cameo.html#autotoc_md197", null ],
      [ "3. Check it in a new career", "md_docs_2contributing_2player-cameo.html#autotoc_md198", null ],
      [ "4. Include it in your contribution", "md_docs_2contributing_2player-cameo.html#autotoc_md199", null ]
    ] ],
    [ "Namespaces", "namespaces.html", [
      [ "Namespace List", "namespaces.html", "namespaces_dup" ],
      [ "Namespace Members", "namespacemembers.html", [
        [ "All", "namespacemembers.html", "namespacemembers_dup" ],
        [ "Functions", "namespacemembers_func.html", "namespacemembers_func" ],
        [ "Variables", "namespacemembers_vars.html", "namespacemembers_vars" ],
        [ "Typedefs", "namespacemembers_type.html", null ],
        [ "Enumerations", "namespacemembers_enum.html", null ],
        [ "Enumerator", "namespacemembers_eval.html", null ]
      ] ]
    ] ],
    [ "Concepts", "concepts.html", "concepts" ],
    [ "Classes", "annotated.html", [
      [ "Class List", "annotated.html", "annotated_dup" ],
      [ "Class Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ],
      [ "Class Members", "functions.html", [
        [ "All", "functions.html", "functions_dup" ],
        [ "Functions", "functions_func.html", "functions_func" ],
        [ "Variables", "functions_vars.html", "functions_vars" ],
        [ "Typedefs", "functions_type.html", null ],
        [ "Enumerations", "functions_enum.html", null ],
        [ "Enumerator", "functions_eval.html", null ],
        [ "Related Symbols", "functions_rela.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ],
      [ "File Members", "globals.html", [
        [ "All", "globals.html", "globals_dup" ],
        [ "Functions", "globals_func.html", "globals_func" ],
        [ "Variables", "globals_vars.html", "globals_vars" ],
        [ "Typedefs", "globals_type.html", null ],
        [ "Enumerations", "globals_enum.html", "globals_enum" ],
        [ "Enumerator", "globals_eval.html", null ],
        [ "Macros", "globals_defs.html", null ]
      ] ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"SQLLoader_8cpp.html",
"board__requests_8h.html#aa1ad4d9663c9ee7d505cdbd9cf0d005aa4905ac9d6a22bdfc1ae096094ce6248d",
"classAudio_1_1CrowdBed.html#a569d4aafe63612bb7803308ddb4a09a8",
"classAwardSystem.html#a884a93f0bad571d7f150d7f72eea1063",
"classCalendar.html#a3e41345afc3cd622b0cecc0b55d1daa8",
"classContinentalCompetitions.html#ae54d746f6e443d58b87e23d871d980b1",
"classDrawCeremonyDialog.html#a76397468431ecc4e89a750195e446e12",
"classFileDialog.html",
"classGame.html#a92c1eedc97e863989c9690782fa9e814",
"classGameController.html#a642cc1a4c8063fb497ca4796dfc9eda4",
"classGameController.html#ae6809c6c3c0c3b9e6208f0af81ffba40",
"classGameXgSweep.html#a4b14e8f481446f125229815ecd83bb90",
"classInput_1_1ActionRegistry.html#a96daca870f2868c189ce309052e7bc66",
"classLineupScene.html#a47af4b22598fde97089f7d00f462a1d6",
"classManagerCareer.html#a307ed3206433876acb069a139e74436d",
"classMatchAnalysisPanel.html#a607546d30edb6296c75b05ff837d0754",
"classMatchEngine.html#a1d7a5c54b70006bb3d4169ab89076104",
"classMatchEngine.html#a53cb04fb7f12e2660a1a96a335cec6fb",
"classMatchEngine.html#a872ce89ae905dfd243ad6d45b02642e8",
"classMatchEngine.html#ac94a4bd0c2863ff04632aba24db5b37b",
"classMatchInsightsView.html#a39c81d8ffd8786b8c8b29176a0b6e34b",
"classMatchSandboxScene.html#a9b49c9eaef723f0e30c267565033046c",
"classMatchSubsPanel.html#ae6ce581373d9954abf539f23f6657cb0",
"classNationalTeams.html#ab9c046ed855a78c224e21a454d8a9540",
"classPlayerCompareScene.html#a511c672ba1a56050d94968793d9763e9",
"classRegistrationScene.html#a76e8fe0518b10c00bfd9a7980493a311",
"classSandboxRecorder.html#a85d9a36c09bc19d10a2e5e6eab20b6da",
"classScoutingSystem.html#a0315d0543e985dda2251362491ad9a93",
"classSettingsScene.html#af4324644f11363af8c4bbb60dc9834d3",
"classStaffRoster.html#ab17977221fe4e985d8d2cd93c7f76bbf",
"classTeam.html#a380e9fd3b482d5fa61fd0feba360ffb5",
"classTrainingDrill.html#ae9c780273b612037ff3d07d00d5b199c",
"classTransferMarketScene.html#a2de18e1aa2c6db1fea462a8d0361d01d",
"classWalledBoxDrill.html#afaae54fbab7f773addc3f01c598d8ab4",
"classWorld_1_1Document.html#aa313ec85c62777888f955291eb130b87",
"classYouthScene.html#af95838bf660063c0ef16e08f73d5ff38",
"data__hub_8h.html#a8e77c1422dd14b0dbf058fceec6d8150",
"functions_n.html",
"gui__scene_8h.html#aaf4bddc3ff70ab62a07943e024b9942fabc203dec0e2f4c9bab2181f4ebe84e1a",
"input__actions_8h.html#abfea56fea6f4ed91cded855d88b364fc",
"lab__stats_8cpp.html#a31cb50dc9742822bfce5e518aa69c974",
"loan__negotiation_8cpp.html#a419586f469536a39bf0a586f6c9d7e8a",
"match__analysis_8cpp.html#a41b6cc603f12f3bed6f957875b79c738",
"match__body__binturong__members_8h.html#acb419b6ad52cee706410518a628ab3a8",
"match__brain__capybara__members_8h.html#a5ad3619ab705fc4008255be8f75ab26ba2f0492938095f67d986cf0fb13f02385",
"match__derived__stats_8h.html#a29866fbf0117477dc8f66886e38868aa",
"match__engine__internal_8h.html#a31de89c783bdbfbf02b9b66e7f055673",
"match__insights_8h.html#a0be38a17037ff25792effc411a3a92a2",
"match__possession_8h.html#a8f603b295033274c97031f60d4a01867a026519e9bb0a63d8b685cb801be85e4e",
"match__report_8h.html#ae0e7935b5d6c3ac3ce966e1ae769e054",
"match__sandbox__recording_8h.html#a649a881c95a1b057a3643fbbd71ea3ee",
"match__shouts__bar_8h.html#a4757a5e5dd7fd5eb1c73b917b035d31a",
"md_AI__GUIDELINES.html#autotoc_md24",
"mentoring__dialog_8cpp.html",
"namespaceClubEconomy.html#a74bc516379b767eb6e170d4bb3383883",
"namespaceHabitModel.html#aeb40981f377503995d4dabb30ac1b9c3",
"namespaceLoanNegotiation.html#a335a9bb17533ea37c418b45adde6a495ac5dd39b7fbfa5d03b291bb324b002bc9",
"namespaceMatchdaySquad.html#ae87adde326d9cc6632f322f76922ca21",
"namespacePossessionClaim.html#a531deb109d333a45ebbd18544e1ace54",
"namespaceSeasonCalendar.html#a91e055aacb375ae37ce0ca904ec45701",
"namespaceTacticsTuning.html#a2ade857bbae7ee89d4449016a41909e8",
"namespaceTransferWindows.html#aac191806b01dace44f066e52c90493db",
"namespaceWorld.html#ae9f7b11ec77d779da4efc700a3f528e7",
"national__teams_8h.html#ac03a863ce9a944cb2c387584fb879eb1",
"player__face_8h.html#a5500446000de560290141539723dd5c6ae0b7fc2d75e2085ba3f9ddbaca1c3118",
"records_8h.html#ad8e84dbab36ca177d9a40ef619339828",
"scouting_8h.html#a8898efb54cc93935eb8c05f5d1fc5906",
"staff_8h.html#a433116d230d9527be6fe87bc0ce3e966",
"structAdviceInputs.html#a4f337576b33255a0da41bedb084ff02b",
"structBenchTest.html#a819b29edf2a24753a7d961707fdbf745",
"structBrainFlow_1_1OffBallRecord.html#a0aaf84b4dc84a9aa0aad3a099ed321c3",
"structCarrierWeightsCapybara.html#ad54c0ff829a820683f51cfadffa9f5de",
"structContactOutcome.html#a4387534b6f9c0c634a46e2394978646e",
"structContractDemand.html#ae82bffe4bd6655bd1f8a121ac2150012",
"structDrillParameter.html#a9aa187172781cff38faffee0b07ebe70",
"structGameController_1_1EditorSession.html#ac1dc2683cc8cd9f2aa913293a2a54410",
"structGlossary_1_1Term.html#a640d2fb64c53aa2875f9dc790b71ce0d",
"structInput_1_1RebindResult.html#ae12b0b6b457f87127d1cd677455eb12f",
"structKeeperDive.html#af642d86c5fffc93448c352a8cbcaf854",
"structLab_1_1MatchSample.html#a2afb3a95c6c6c961bba560f42b4112ff",
"structLab_1_1MatchSample.html#a9b2e38b7e01ffc97cc0eb885070d987c",
"structLab_1_1SeasonOptions.html#afe1044f5c1534209d434b93721e9eebf",
"structLicenceCourse.html#a5fcbaf206ec622ff72074815e8f74df3",
"structManagerScene_1_1OpponentRow.html#a00e30b8618a43e67e65496fb1949652d",
"structMatchChanges_1_1SliderInfo.html#a7658c746bf319bf1c42fdabbe54ed145",
"structMatchEngine_1_1Challenge.html#aa889cc961f31c0083394d48c5de22ff1",
"structMatchEngine_1_1RestartLineUpStats.html#a1058d81b8db263e6fc46b2998998b21e",
"structMatchPitch.html#ab178d4072d55810fa8d425d98c206329",
"structMatchRender2DTuning_1_1Flight.html#a65054d630289cddf8747d22893aa0d32",
"structMatchRender3DTuning_1_1Day.html#a0d655e8861f3794f0a254fea7db19ea2",
"structMatchRender3DTuning_1_1Player.html#a0c8fa41633f7e8bf936194daff4cda2c",
"structMatchRenderBall.html#a414fc6a86c8b36893d2d713ee754777e",
"structMatchRenderer3D_1_1State.html#a228ba674075526716bfab4ae769758d8",
"structMatchScenario.html",
"structMatchStats.html#a179d136cfad070457fdd3677e8e7ee91",
"structMatchSubstitution.html#ae82125ef2d22ead3146a304b2f722b89",
"structMatchTuning_1_1Control.html#aefe39fc455033e49f11361307be751b6",
"structMatchTuning_1_1Dribble.html#aa6c8af840ead74a62b572466c8a9be86",
"structMatchTuning_1_1Load.html#a917a7e3eba85aeb05e5f4b70f2771008",
"structMatchTuning_1_1Rating.html#a760436142496f05fa65886c4cd236be2",
"structMatchTuning_1_1Shooting.html#ad72752dcf73e2704495f3948f72638b8",
"structMatchTuning_1_1Strike_1_1ToePoke.html#a9fa3a70776da0e02c8cbe52bf233149a",
"structMigrations_1_1Migration.html#ad5bbf3d3a9fc1a9dfde97821455eea1d",
"structNextActionFacts_1_1Offer.html#aa33f38fb8bc05ff17e8c325cabb35813",
"structPlannerPlayer.html#ab8aff7a6eedb27bc06ba97ecfdb9a694",
"structPlayerProfileScene_1_1StatsRow.html",
"structPlayer_1_1MarketValueCache.html#af4b18236d598875629eb1244886a6e5b",
"structRecruitmentFocus.html#a3e2ff3c262c5c08ad456d86a79683da9",
"structRuntimeEditor_1_1Column.html#afa6c220bec3773444deed3e6df00deba",
"structScoutReport.html#ae29793aac81fa2762e95665381b5b05b",
"structSessionZone.html#a2037913d65b9c461031e04206e8e742a",
"structSquadPlannerScene_1_1Group.html",
"structStaffEffects.html#aba63f2546d6a018df283d2214dc7a61d",
"structTackleTouch.html",
"structTimelineScene_1_1Row.html#a4e374e95dadf1cc00cb277fe86915a1f",
"structTransferMarketScene_1_1OfferDialog.html#a81795890998b2e80906c87305dba43d4",
"structTransferNegotiation_1_1PositionNeed.html",
"structTransferTuning_1_1Market.html#aeaaee1a004896e6d4eb8de4263402d62",
"structTrueView_1_1Tuning.html#a8fc801b2834d2a815fabf1d2b64071c6",
"structWorldEditorScene_1_1State.html#ae9f2641789e1dbd3c5eef2620f115d63",
"structWorld_1_1Geography.html#ac670c7ca7596c99a0b130c4acfb4d726",
"structZoneRecording_1_1PlayerSpec.html#a846a93d4192f0322ccf23c9917f3c561",
"theme_8h.html#a71e9f10ded152d0484e4a9290caa430c",
"transfer__negotiation_8cpp.html#af6a19d5ad371a59aecd20c814df1f38a",
"widgets_8h.html#a2acb3f64572dcb78264a39db7dfdc3b5",
"world__io_8cpp.html#aeacfaab72c07104750103d1d30d58ebd",
"youth__academy_8cpp.html#af6a90776d11e8d83a0e3eb4eba13b65e"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';