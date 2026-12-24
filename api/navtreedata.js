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
"classMatchTacticsPanel.html#a3117875474fa316f3c4a86a7477f05d2",
"classNationalTeams.html#ac6da2e1f3e012c568f1ef00ceaeff777",
"classPlayerCompareScene.html#a87eb0ecf375fa5792d1ca319d0a5b6f1",
"classRegistrationScene.html#acdc27c7c6db50d4dd4f8674168c7be85",
"classSandboxRecorder.html#aa58e47e91ee55c46874f29281cd33fce",
"classScoutingSystem.html#a14d458eceae99f1690b746b3b299ae4d",
"classSettingsScene.html#af70851c82f5c5d3e1b6b40e55b6d8532",
"classStaffRoster.html#ae563255815035cfecdbea58dbadc20fa",
"classTeam.html#a57e6262d7b6a4117f814a26c11c7a66e",
"classTrainingRegistry.html#a01ffdf102cbeca57975fa1bda85882d9",
"classTransferMarketScene.html#a397362b5da85d34ba0d833c40840a44c",
"classWelcomeTour.html#a34674d00b63c93820eb5e8a7be9df763",
"classWorld_1_1Document.html#aab4747c859a937e3cf4b101c36390f2b",
"classZoneReplayScene.html#a3f8d1527817c798870d35a061b38a3cc",
"data__hub_8h.html#aab46021be89eb2baa2d7ab9d3253dbe3",
"functions_rela.html",
"gui__scene_8h.html#aaf4bddc3ff70ab62a07943e024b9942faea68388b0642cfd18735a4a166494310",
"input__actions_8h.html#acf12f70be1b1b358c13b0e8717ac5a5d",
"lab__stats_8cpp.html#a6fad31e96727cded38e20fd491a0849b",
"loan__negotiation_8cpp.html#a71c4151a38006f6605f96e913a65456e",
"match__analysis_8h.html#a41b6cc603f12f3bed6f957875b79c738",
"match__body__binturong__members_8h.html#aced900ea017d897c8d96a9d17c92f26a",
"match__brain__capybara__members_8h.html#a5ad3619ab705fc4008255be8f75ab26bae279b54305660b26c80f6f8f74a3d510",
"match__derived__stats_8h.html#a3cae7bc3274f1076bbc5b728b6b93647",
"match__engine__internal_8h.html#a3641507f56befb366848d30eec55c09b",
"match__insights_8h.html#a5e213cfc61dd826473af09f9e9718fee",
"match__possession_8h.html#a8f603b295033274c97031f60d4a01867af158da656c1da887353764abf34c3a8e",
"match__report_8h.html#ae0e7935b5d6c3ac3ce966e1ae769e054af38d556ff22683652461f203fec9e941",
"match__sandbox__review_8cpp.html",
"match__stadium__3d_8cpp.html",
"md_CONTRIBUTING.html#autotoc_md15",
"migrations_8h.html#a2478051cb706bb7d962025c5a6eda16d",
"namespaceClubEconomy.html#aadb88c88aca0fc216b958730afbf29f8",
"namespaceHoliday.html#aa86f6ec795d5fc6b3e547aa5332c27f9",
"namespaceLoanNegotiation.html#a604af1799340b4bcda22e82c90761846",
"namespaceMedicalCentre.html#a572fa7ed9185e611581871cce2c0313c",
"namespacePossessionClaim.html#a7f28bc65254eaefe91ec90586eb62009ab50339a10e1de285ac99d4c3990b8693",
"namespaceSeasonCalendar.html#aaff74f1fdd00391e2c3066252e4b8411",
"namespaceTacticsTuning.html#a84ae88308192eb033817020daa9424c0",
"namespaceTrueView.html",
"namespaceWorldEditorUi.html#a0a5c152d2adcceab5659d5d62e87726b",
"nationality_8cpp.html#a35193bdd41f1a127bf190ab356f65aad",
"player__face_8h.html#a67642f1bcaa6d14102ce5dc5a207c249a4905ac9d6a22bdfc1ae096094ce6248d",
"records__scene_8cpp.html",
"scouting_8h.html#a958a12af689f56faf4a5e771f2c08c15a9d5ed678fe57bcca610140957afab571",
"staff_8h.html#a73e9c36f852bff4788170c5013c3e0c3",
"structAdviceInputs.html#a93a3ac91767838085af35dd656b22f3f",
"structBinturongShapeDetail_1_1FootPose.html#a1bdf18f4d834f4f6a7586f48a39a905c",
"structBrainFlow_1_1OffBallRecord.html#a1b3e1cb46e2be737c1fa0b19ccc400ff",
"structCarrierWeightsCapybara.html#af0562209ae7b72dae35e81d4a95c809a",
"structContactOutcome.html#a6b054a48e782b309e18d882091f09857",
"structContractRenewal.html#a49347e892ab4a2ff1fe20b74e2d13e17",
"structDrillParameter.html#ac3d3e748acbda1547e9498d5da3a0fb5",
"structGameController_1_1IncomingOfferView.html#a200fe3f699f2449c1eb36cf5a87a2cd6",
"structGoalCandidate.html#aa1174da5f1cc2780388c01012298c5af",
"structInsightInput.html#a0f840b8973c43ca4a7f1b1c39357e8c9",
"structKeeperDivePose.html#a5538b84f3871ea8133a2a768a63d6175",
"structLab_1_1MatchSample.html#a2c286edf463352f7882cd3e8343a96d4",
"structLab_1_1MatchSample.html#a9d5329975a96110b748ad2209b3ed9a8",
"structLab_1_1SeasonVitals.html#a0b72482a6707105aa6eff6cc259a621a",
"structLicenceCourseCard_1_1Offer.html#a599bcf7d616571e3f4218cbfae70a86c",
"structManagerScene_1_1OpponentRow.html#ab6978541bc67f849e867c49ffe3fc145",
"structMatchChanges_1_1SubstitutionOutcome.html#a2bdd7ad80f61255f779e3a9058848a76",
"structMatchEngine_1_1CollisionHit.html#a33de5507b119d010e94f948c9143c045",
"structMatchEngine_1_1RestartLineUpStats.html#a8beea703fe223bd8b4c78b2f50376c33",
"structMatchPitch.html#ad4fefd76a261caa51133f3fd77df1bf5",
"structMatchRender2DTuning_1_1Goal.html",
"structMatchRender3DTuning_1_1Day.html#a3c4463f59160ee66595e4951f0c41019",
"structMatchRender3DTuning_1_1Player.html#a32f586916a44405d2ed40d2350efb6b9",
"structMatchRenderBall.html#ab403b00eeffabe4ba611d02adeff9a5b",
"structMatchRenderer3D_1_1State.html#a2ef57c3f0f124ba46368fc00835f8f25",
"structMatchScenarioPlayer.html",
"structMatchStats.html#a18cc38ffa8a076b0070dc68630b0766a",
"structMatchTacticsPanel_1_1Snapshot.html#a86761fa4476c9a9073de77a60c4ca527",
"structMatchTuning_1_1DeadBall.html#a066e3cad9ea88e126fbf2342c2d32966",
"structMatchTuning_1_1Dribble.html#aaa93ef5e85fe8f9fe90cded6256b148d",
"structMatchTuning_1_1Officials.html#a059dc30c038b927140f1e64b6dd0b63d",
"structMatchTuning_1_1Rating.html#a8ab574f2bab06c3db0eca7ed0e1ebe1f",
"structMatchTuning_1_1Shooting.html#af216773b63a4f6073cac61725d335ff9",
"structMatchTuning_1_1Substitution.html#a0dd0bfe3a3220250250dfc82c58ed345",
"structMigrations_1_1MigrationContext.html",
"structNextActionFacts_1_1Person.html",
"structPlannerPlayer.html#aff7b97438252498952ae483971472730",
"structPlayerProfileScene_1_1TransferLine.html",
"structPoint3F.html#a1168b9f62ec9cd9837cce6777dcf3791",
"structRecruitmentFocus.html#ac710fb6e4914546b0c49a0e02f7a0a14",
"structRuntimeEditor_1_1Extensions_1_1ExtraTable.html#a1ab7162d2b94bf46d4124e48b606e191",
"structScoutReport.html#af4eb55732ba4e05bb3946d7a7e22d9ad",
"structSessionZone.html#a47734a17e0d5a04830cb7da2bb8b6733",
"structSquadPlannerScene_1_1Group.html#abf6de26d9a43f9ebc37069af51e99c7e",
"structStaffEffects.html#ae53a103ec582b30067ce265f2c197eff",
"structTackleTouch.html#ae8823c4b2c1da3e52de56a9b3d50754f",
"structTimelineScene_1_1Row.html#abc22d8b2bb878ad33ec1770d69049722",
"structTransferMarketScene_1_1OfferDialog.html#aa4ed2d4cd449d385e06bdf0b2b25f1d5",
"structTransferNegotiation_1_1PositionNeed.html#a5fbe97f3af481870f248efa0b52529e8",
"structTransferTuning_1_1Market.html#afe4b7345959d2607df57ab0ceccb9630",
"structTrueView_1_1Tuning.html#aadddb5fb0c35a8409cfd1639a1d39926",
"structWorldEditorScene_1_1State.html#aeb55c9199f67139652770d2ce700d285",
"structWorld_1_1Geography.html#ae25edb1ca30e487f9b61711ee7242b75",
"structZoneRecording_1_1PlayerSpec.html#ac9d6b017251f0c4babb2543b9a5fd22d",
"theme_8h.html#a87a63b4871ae9b9f4ada18b0eb5a68e7",
"transfer__negotiation_8h.html#a09dbeaea699677e5a1209bc03fd1f2f0",
"widgets_8h.html#a3693f2d6fccbb22cdcd3b92d2988fef7",
"world__io_8h.html#a363cc65927183009514cb367669e179f",
"youth__academy_8h.html"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';