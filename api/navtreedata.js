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
"match__possession_8h.html#a41fc56f07b99d839e98c82eacda755fdab9fc11fd6300a7941cea38642af6583a",
"match__renderer__2d_8h_source.html",
"match__sandbox__recorder_8h_source.html",
"match__shouts__bar_8cpp.html#a4757a5e5dd7fd5eb1c73b917b035d31a",
"match__tracking_8h_source.html",
"mentoring_8h.html#a83da2296066160bea1de2f15cbaf1d0c",
"namespaceClubEconomy.html",
"namespaceHabitModel.html#aaf0ab21ddd360128ab8228199f3e9d33",
"namespaceLoanNegotiation.html#a335a9bb17533ea37c418b45adde6a495a4905ac9d6a22bdfc1ae096094ce6248d",
"namespaceMatchdaySquad.html#a37cfab1848cc6216423134c394a3e86c",
"namespacePortableRandom.html#a3c99372333bdc77595c7d55b623ac6bf",
"namespaceSeasonCalendar.html#a2d4a5a41f987c7d90f48934e235f2a5a",
"namespaceTactics.html#ac8c6cb3187596ebbf04466daaf0137f4",
"namespaceTransferTermsEditor.html#ab40e725cef13aa427c34f9fdd6b323eb",
"namespaceWorld.html#ace0dc5621c2c620153915641134e2cd0a59716c97497eb9694541f7c3d37b1a4d",
"national__teams_8h.html#a6193c753aa18195fe6c6da32fc956eaa",
"player__compare__scene_8h.html",
"records_8h.html#a383076144c72e9cf23ea3458a9493e1da494348f25bcc85aaf6573ba0811d7e18",
"scouting_8h.html#a5d57348f6c0bf6958ec14817316aa2d8a636da1d35e805b00eae0fcd8333f9234",
"staff_8cpp.html#a7c99b3dfafa6bd745e82c49ffcf36842",
"structAcademyClub.html#a974aea2dcbe541841b78db64360c8641",
"structBenchSuccess.html#a4ff60de5c041f12d7fbd7387fbd2b2b0",
"structBrainFlow_1_1OffBallOption.html#aaac91e1aeb950f0af9cae3ed14e8ec38",
"structCarrierWeightsCapybara.html",
"structContactAssessment.html#aefb526cccf5b149670f502a5932f836c",
"structContinental_1_1Prizes.html#a8803cb2ecca2853d116ba2eee58e9727",
"structDressingRoom.html#ac173a1c38aa861abbff5bf9af56fc8b4",
"structGameController_1_1ContractTalkResult.html#a885a6597073d93afa1d04230c2cb9020",
"structGameXgSweep_1_1SweepSpot.html#a446b9b66c25f67adb48943b91e3aedd7",
"structInput_1_1ActionDef.html#ac8cbe7c4e59c4327d32f3928adde4559",
"structKeeperDive.html#a6fbedc25ca551b007d0e004035b87d73",
"structLab_1_1MatchSample.html#a24caea3cb7c04d8ff8e958d129b1d3ce",
"structLab_1_1MatchSample.html#a964e17a5f41bc5b1b11449cb98d19c18",
"structLab_1_1SeasonOptions.html#a32d69be220871bedb15796ca41f38c0d",
"structLegPose.html",
"structManagerScene_1_1OfferRow.html",
"structMatchChanges_1_1ShoutInfo.html",
"structMatchEngine_1_1BrainTraits.html#a47ed21a2e9170f22788fd3a7b30ac920",
"structMatchEngine_1_1PokeRead.html#a9c92d6c749a67680475a8c1e6a24b45a",
"structMatchPitch.html#a67e5c91c633814e59905cf2a242e83bf",
"structMatchRender2DTuning_1_1Ball.html#a83e32f9a726d30cd63f58880a573d441",
"structMatchRender3DTuning_1_1Crowd.html#acf22cf73cb14dd8e88c9b58569f5c287",
"structMatchRender3DTuning_1_1Play.html#a577f96ea8f7635151b79876e0ea43b5c",
"structMatchRender3DTuning_1_1TouchlineFigure.html#abeab25191a7e85f7427ba380c59b6b0d",
"structMatchRenderer3D_1_1State.html#a0cb6a58152a4ee37c46f2b6e391d3f53",
"structMatchRules_1_1TackleContext.html#aef2ff7617c520e7bcde347f073042653",
"structMatchStats.html#a087bec7d3f42c16c6112a5c44342d0ba",
"structMatchSubsPanel_1_1PitchMarker.html#a2b55ac75741f5f1aa018c859c0fbd9bf",
"structMatchTuning_1_1Control.html#a8922ecd4abf7845b62af1e3a4954a5e7",
"structMatchTuning_1_1Dribble.html#a79006f267e2e9da059d13a721ed96629",
"structMatchTuning_1_1KeeperHeld.html#abd54c1f81dd1aff485df1a7861831e56",
"structMatchTuning_1_1Player.html#afe0f5d0c7807e8c3dd792d2e1414283e",
"structMatchTuning_1_1Shooting.html#a944c2043963d5b942b8a3f8259d96521",
"structMatchTuning_1_1Strike_1_1Throw.html#a44089580613ea0f2e3cfd05f851282be",
"structMigrations_1_1ColumnSpec.html#a1e3b638099f45acfb43dcabcce4f3b98",
"structNextActionFacts.html#a9d3e8f9ab2ba2bf7c3d41fb92cc810e3",
"structPitchPoint.html#a978121226a3f38088722319ef1d0fd7c",
"structPlayerProfileScene_1_1AttributeLine.html#a725bdefdf87876c8d48ce271a7df92f8",
"structPlayerView_1_1PlayerRow.html#a7bfbcf31a306bfd579cd095a51d03342",
"structRecordings_1_1Replay.html#a2e62235c475435a2b2926c9a0b0f961c",
"structRoleProfile.html#af3ae7148858f618b3152d1b2d2d109bd",
"structScoutBrief.html#a8859087a10ec1a383a19117adab36e43",
"structSeasonVerdictInputs.html#a6c1b9bd7ab0653d42176a8771762824e",
"structSpeedBandTops.html",
"structStadium3D_1_1SponsorStyle.html#a0545e0df91d8cb82ccb9c4c2cddaec72",
"structStrikeContactStats_1_1ByKind.html#a4cb97df5a103842f1d96e9150888b5fc",
"structTheme_1_1Palette.html#a8a64e29538350c9757a41884894e4db0",
"structTransferMarketScene_1_1HistoryRow.html#a809ef996bbe77cdbdc88e10dc31ad6ba",
"structTransferNegotiation_1_1OfferTerms.html#a319e1165076d391a8853ec9c82ccb384",
"structTransferTuning_1_1Market.html#a4bb7091f5a7a8addc5341025fa7762c7",
"structTrueView_1_1Painter.html#a19d9f0e6eaea6741efd8e3316bd32306",
"structWorldEditorScene_1_1State.html#aaf35c2ebda3a9113ef3a51c585be1723a9bfe773312569d82b4190687fdf1e669",
"structWorld_1_1Conflict.html#ae826808bda402a1c3df9a9373a76dc56",
"structYouthTableRow.html#a9b9aed14e0419e148043ebf41905a84f",
"text_8h.html#acd3e926439dc8096012e7f835a383640",
"transfer__market_8h.html#acd7b3257d13499dde8d04b969fcf2979ab8e7b465df7c5979dc731d06e84ce2cf",
"widgets_8cpp.html#a683d2dc9147f109df7d5deec65bb2408",
"world__generation_8cpp.html#afda09bd221fbf265b5e5b8e10ced52d2",
"world__validate_8h.html#a263d5d3f76d6868c4964786fefd63221a9f7654b30f723b0da32f178f7652481e"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';