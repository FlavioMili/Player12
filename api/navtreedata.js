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
      [ "Choose a starting point", "md_CONTRIBUTING.html#autotoc_md12", null ],
      [ "Your first pull request", "md_CONTRIBUTING.html#autotoc_md13", null ],
      [ "Set up for code changes", "md_CONTRIBUTING.html#autotoc_md14", null ],
      [ "Check your change", "md_CONTRIBUTING.html#autotoc_md15", null ],
      [ "Code and documentation conventions", "md_CONTRIBUTING.html#autotoc_md16", null ],
      [ "Names, credit and licence", "md_CONTRIBUTING.html#autotoc_md17", null ]
    ] ],
    [ "Contributors", "md_CONTRIBUTORS.html", [
      [ "Add your name", "md_CONTRIBUTORS.html#autotoc_md19", null ]
    ] ],
    [ "AI Guidelines", "md_AI__GUIDELINES.html", [
      [ "1. The Core Philosophy", "md_AI__GUIDELINES.html#autotoc_md21", null ],
      [ "2. Mandatory Declaration", "md_AI__GUIDELINES.html#autotoc_md22", null ],
      [ "3. Expectations for Reviewers", "md_AI__GUIDELINES.html#autotoc_md23", null ],
      [ "4. Expectations for AI Agents", "md_AI__GUIDELINES.html#autotoc_md24", null ]
    ] ],
    [ "Architecture", "md_docs_2ARCHITECTURE.html", [
      [ "Build targets", "md_docs_2ARCHITECTURE.html#autotoc_md26", null ],
      [ "Core model", "md_docs_2ARCHITECTURE.html#autotoc_md27", null ],
      [ "Match engine and scheduling", "md_docs_2ARCHITECTURE.html#autotoc_md28", null ],
      [ "Persistence", "md_docs_2ARCHITECTURE.html#autotoc_md29", null ],
      [ "Controller", "md_docs_2ARCHITECTURE.html#autotoc_md30", null ],
      [ "GUI", "md_docs_2ARCHITECTURE.html#autotoc_md31", null ],
      [ "Balance lab", "md_docs_2ARCHITECTURE.html#autotoc_md32", null ],
      [ "Tests", "md_docs_2ARCHITECTURE.html#autotoc_md33", null ]
    ] ],
    [ "Reproducible builds", "md_docs_2development_2builds.html", [
      [ "Presets", "md_docs_2development_2builds.html#autotoc_md35", null ],
      [ "clang-tidy", "md_docs_2development_2builds.html#autotoc_md36", null ],
      [ "Dependency updates", "md_docs_2development_2builds.html#autotoc_md37", null ]
    ] ],
    [ "Design notes recovered from Spec Kitty", "md_docs_2development_2design-notes.html", [
      [ "Source provenance", "md_docs_2development_2design-notes.html#autotoc_md39", null ],
      [ "Rationale that still applies", "md_docs_2development_2design-notes.html#autotoc_md40", null ],
      [ "Planned contracts versus current implementation", "md_docs_2development_2design-notes.html#autotoc_md41", null ],
      [ "This documentation and extension pass", "md_docs_2development_2design-notes.html#autotoc_md42", null ]
    ] ],
    [ "Extending and modding", "md_docs_2development_2extending-and-modding.html", [
      [ "Edit data without rebuilding", "md_docs_2development_2extending-and-modding.html#autotoc_md44", null ],
      [ "Per-match settings for C++ tools", "md_docs_2development_2extending-and-modding.html#autotoc_md45", null ],
      [ "Choose the smallest behavior extension", "md_docs_2development_2extending-and-modding.html#autotoc_md46", null ],
      [ "Validate a behavior change", "md_docs_2development_2extending-and-modding.html#autotoc_md47", null ]
    ] ],
    [ "Match engine: implementation and rationale", "md_docs_2development_2match-engine.html", [
      [ "Ownership and data flow", "md_docs_2development_2match-engine.html#autotoc_md49", null ],
      [ "Coordinates and clocks", "md_docs_2development_2match-engine.html#autotoc_md50", null ],
      [ "One authoritative simulation step", "md_docs_2development_2match-engine.html#autotoc_md51", [
        [ "Round the pitch", "md_docs_2development_2match-engine.html#autotoc_md52", null ],
        [ "Training pitches", "md_docs_2development_2match-engine.html#autotoc_md53", null ],
        [ "Training sessions", "md_docs_2development_2match-engine.html#autotoc_md54", null ]
      ] ],
      [ "Choosing an advance API", "md_docs_2development_2match-engine.html#autotoc_md55", null ],
      [ "Ball flight, contacts and rules", "md_docs_2development_2match-engine.html#autotoc_md56", [
        [ "Calibrating finishing without changing keeper reach", "md_docs_2development_2match-engine.html#autotoc_md57", null ]
      ] ],
      [ "Determinism, replay and observation", "md_docs_2development_2match-engine.html#autotoc_md58", null ],
      [ "Implementation map and checks", "md_docs_2development_2match-engine.html#autotoc_md59", null ]
    ] ],
    [ "Player behavior: from attributes to actions", "md_docs_2development_2player-behavior.html", [
      [ "Persistent player versus match slot", "md_docs_2development_2player-behavior.html#autotoc_md61", null ],
      [ "Behavior between matches", "md_docs_2development_2player-behavior.html#autotoc_md62", null ],
      [ "Team phase and coordinated assignments", "md_docs_2development_2player-behavior.html#autotoc_md63", null ],
      [ "Shape, roles and duties", "md_docs_2development_2player-behavior.html#autotoc_md64", null ],
      [ "Off-ball intentions and physical movement", "md_docs_2development_2player-behavior.html#autotoc_md65", null ],
      [ "On-ball choice and execution", "md_docs_2development_2player-behavior.html#autotoc_md66", null ],
      [ "Defending, keepers and external control", "md_docs_2development_2player-behavior.html#autotoc_md67", null ],
      [ "Reproducing a suspicious decision", "md_docs_2development_2player-behavior.html#autotoc_md68", null ]
    ] ],
    [ "Possession migration close-out", "md_docs_2development_2possession-validation.html", [
      [ "Evidence and reproduction", "md_docs_2development_2possession-validation.html#autotoc_md70", null ],
      [ "Scenario coverage", "md_docs_2development_2possession-validation.html#autotoc_md71", null ],
      [ "Ownership and compatibility audit", "md_docs_2development_2possession-validation.html#autotoc_md72", null ],
      [ "Remaining acceptance and follow-ups", "md_docs_2development_2possession-validation.html#autotoc_md73", null ]
    ] ],
    [ "Possession architecture", "md_docs_2development_2possession.html", [
      [ "Storage and mutation ownership", "md_docs_2development_2possession.html#autotoc_md75", null ],
      [ "Read queries and compatibility meanings", "md_docs_2development_2possession.html#autotoc_md76", null ],
      [ "Foot-control policy", "md_docs_2development_2possession.html#autotoc_md77", [
        [ "Claim expiry", "md_docs_2development_2possession.html#autotoc_md78", null ]
      ] ],
      [ "Friendly collection and receiver preference", "md_docs_2development_2possession.html#autotoc_md79", null ],
      [ "Version selection and persistence", "md_docs_2development_2possession.html#autotoc_md80", null ],
      [ "Boundary checks and diagnostics", "md_docs_2development_2possession.html#autotoc_md81", null ]
    ] ],
    [ "Building and releasing desktop packages", "md_docs_2development_2release.html", [
      [ "Development builds for main commits", "md_docs_2development_2release.html#autotoc_md86", null ],
      [ "Cutting a release", "md_docs_2development_2release.html#autotoc_md87", null ],
      [ "What each job does", "md_docs_2development_2release.html#autotoc_md88", null ],
      [ "Package layout and runtime paths", "md_docs_2development_2release.html#autotoc_md89", [
        [ "Crash reports and save recovery", "md_docs_2development_2release.html#autotoc_md90", null ]
      ] ],
      [ "Building a package locally (Linux)", "md_docs_2development_2release.html#autotoc_md91", null ],
      [ "Known limitations", "md_docs_2development_2release.html#autotoc_md92", null ]
    ] ],
    [ "Runtime editor architecture", "md_docs_2development_2runtime-editor.html", [
      [ "Persistence", "md_docs_2development_2runtime-editor.html#autotoc_md94", null ],
      [ "Runtime replacement", "md_docs_2development_2runtime-editor.html#autotoc_md95", null ],
      [ "Preserving custom data", "md_docs_2development_2runtime-editor.html#autotoc_md96", null ],
      [ "Extending a page or feature", "md_docs_2development_2runtime-editor.html#autotoc_md97", null ],
      [ "Checks", "md_docs_2development_2runtime-editor.html#autotoc_md98", null ]
    ] ],
    [ "Sandbox activity and Tools pages", "md_docs_2development_2sandbox-activities.html", [
      [ "Validation", "md_docs_2development_2sandbox-activities.html#autotoc_md100", null ],
      [ "Matches", "md_docs_2development_2sandbox-activities.html#autotoc_md101", null ],
      [ "Running a drill", "md_docs_2development_2sandbox-activities.html#autotoc_md102", null ],
      [ "Scrollbars", "md_docs_2development_2sandbox-activities.html#autotoc_md103", null ],
      [ "True View", "md_docs_2development_2sandbox-activities.html#autotoc_md104", null ],
      [ "Technique Bench", "md_docs_2development_2sandbox-activities.html#autotoc_md105", null ],
      [ "Contact Difficulty", "md_docs_2development_2sandbox-activities.html#autotoc_md106", null ],
      [ "Live training sessions", "md_docs_2development_2sandbox-activities.html#autotoc_md107", null ],
      [ "Drill Measure", "md_docs_2development_2sandbox-activities.html#autotoc_md108", null ],
      [ "Shot Map", "md_docs_2development_2sandbox-activities.html#autotoc_md109", null ],
      [ "Embedded recordings and analysis", "md_docs_2development_2sandbox-activities.html#autotoc_md110", null ]
    ] ],
    [ "Shared Sandbox engine settings", "md_docs_2development_2sandbox-engine-settings.html", [
      [ "Validation", "md_docs_2development_2sandbox-engine-settings.html#autotoc_md112", null ]
    ] ],
    [ "Sandbox sidebar", "md_docs_2development_2sandbox-sidebar.html", null ],
    [ "Sandbox splash", "md_docs_2development_2sandbox-splash.html", [
      [ "Timing", "md_docs_2development_2sandbox-splash.html#autotoc_md115", null ],
      [ "Validation", "md_docs_2development_2sandbox-splash.html#autotoc_md116", null ]
    ] ],
    [ "Tests and tools", "md_docs_2development_2testing.html", [
      [ "Lanes, labels and shards", "md_docs_2development_2testing.html#autotoc_md118", null ],
      [ "Shared fixtures (<tt>test/support/test_worlds.h</tt>)", "md_docs_2development_2testing.html#autotoc_md119", null ],
      [ "Run one area first", "md_docs_2development_2testing.html#autotoc_md120", null ],
      [ "Balance lab", "md_docs_2development_2testing.html#autotoc_md121", null ],
      [ "Screenshots", "md_docs_2development_2testing.html#autotoc_md122", null ],
      [ "Performance benchmarks", "md_docs_2development_2testing.html#autotoc_md123", null ],
      [ "Historical calibration failures", "md_docs_2development_2testing.html#autotoc_md124", null ]
    ] ],
    [ "Website documentation rendering", "md_docs_2development_2website.html", [
      [ "Lists and code examples", "md_docs_2development_2website.html#autotoc_md126", null ],
      [ "Diagram sizing and themes", "md_docs_2development_2website.html#autotoc_md127", null ],
      [ "Rendering repair walkthrough", "md_docs_2development_2website.html#autotoc_md128", null ],
      [ "Media and publication size", "md_docs_2development_2website.html#autotoc_md129", null ]
    ] ],
    [ "Controls", "md_docs_2user_2controls.html", [
      [ "Anywhere in the game", "md_docs_2user_2controls.html#autotoc_md131", null ],
      [ "Main menu and club choice", "md_docs_2user_2controls.html#autotoc_md132", null ],
      [ "Management screens", "md_docs_2user_2controls.html#autotoc_md133", [
        [ "Back and Forward", "md_docs_2user_2controls.html#autotoc_md134", null ],
        [ "Sidebar hubs", "md_docs_2user_2controls.html#autotoc_md135", null ],
        [ "Mouse on management screens", "md_docs_2user_2controls.html#autotoc_md136", null ]
      ] ],
      [ "Match day", "md_docs_2user_2controls.html#autotoc_md137", [
        [ "Playback", "md_docs_2user_2controls.html#autotoc_md138", null ],
        [ "Substitutions board and tactics", "md_docs_2user_2controls.html#autotoc_md139", null ],
        [ "Touchline shouts", "md_docs_2user_2controls.html#autotoc_md140", null ],
        [ "3D cameras", "md_docs_2user_2controls.html#autotoc_md141", null ],
        [ "Mouse in the match view", "md_docs_2user_2controls.html#autotoc_md142", null ],
        [ "Play mode", "md_docs_2user_2controls.html#autotoc_md143", null ]
      ] ],
      [ "Where your files are", "md_docs_2user_2controls.html#autotoc_md144", null ]
    ] ],
    [ "Saves, settings and troubleshooting", "md_docs_2user_2files-and-troubleshooting.html", [
      [ "Recover a save", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md146", null ],
      [ "Report a problem", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md147", null ],
      [ "Use an isolated test career", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md148", null ],
      [ "Player12 and earlier careers", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md149", null ]
    ] ],
    [ "Getting started", "md_docs_2user_2getting-started.html", [
      [ "1. Start a career", "md_docs_2user_2getting-started.html#autotoc_md151", null ],
      [ "2. Your first day", "md_docs_2user_2getting-started.html#autotoc_md152", null ],
      [ "3. Get to know the squad", "md_docs_2user_2getting-started.html#autotoc_md153", null ],
      [ "4. Lineup and tactics", "md_docs_2user_2getting-started.html#autotoc_md154", null ],
      [ "5. Training and staff", "md_docs_2user_2getting-started.html#autotoc_md155", null ],
      [ "6. Scouting and transfers", "md_docs_2user_2getting-started.html#autotoc_md156", null ],
      [ "7. The youth academy", "md_docs_2user_2getting-started.html#autotoc_md157", null ],
      [ "8. Advancing the calendar", "md_docs_2user_2getting-started.html#autotoc_md158", null ],
      [ "9. Match day", "md_docs_2user_2getting-started.html#autotoc_md159", [
        [ "3D camera controls", "md_docs_2user_2getting-started.html#autotoc_md160", null ]
      ] ],
      [ "10. Beyond the first season", "md_docs_2user_2getting-started.html#autotoc_md161", null ],
      [ "Tips", "md_docs_2user_2getting-started.html#autotoc_md162", null ]
    ] ],
    [ "In-game editor", "md_docs_2user_2in-game-editor.html", null ],
    [ "Install and run", "md_docs_2user_2installation.html", [
      [ "Download and play", "md_docs_2user_2installation.html#autotoc_md165", null ],
      [ "Build from source", "md_docs_2user_2installation.html#autotoc_md166", [
        [ "Linux", "md_docs_2user_2installation.html#autotoc_md167", null ],
        [ "macOS", "md_docs_2user_2installation.html#autotoc_md168", null ],
        [ "Windows", "md_docs_2user_2installation.html#autotoc_md169", null ],
        [ "Other build options", "md_docs_2user_2installation.html#autotoc_md170", null ]
      ] ],
      [ "Running", "md_docs_2user_2installation.html#autotoc_md171", null ]
    ] ],
    [ "Worlds: play, build and share", "md_docs_2user_2world-editor.html", [
      [ "Start a career in another world", "md_docs_2user_2world-editor.html#autotoc_md173", null ],
      [ "Build a world", "md_docs_2user_2world-editor.html#autotoc_md174", null ],
      [ "Problems", "md_docs_2user_2world-editor.html#autotoc_md175", null ],
      [ "Combine worlds", "md_docs_2user_2world-editor.html#autotoc_md176", null ],
      [ "Save and share", "md_docs_2user_2world-editor.html#autotoc_md177", null ]
    ] ],
    [ "Feature tour", "md_docs_2project_2features.html", [
      [ "Screenshots", "md_docs_2project_2features.html#autotoc_md179", null ]
    ] ],
    [ "Roadmap", "md_docs_2project_2roadmap.html", [
      [ "Start from what already works", "md_docs_2project_2roadmap.html#autotoc_md181", null ],
      [ "First priority: make existing decisions easier", "md_docs_2project_2roadmap.html#autotoc_md182", null ],
      [ "Release confidence and football quality", "md_docs_2project_2roadmap.html#autotoc_md183", null ],
      [ "In-game editing: safe changes before arbitrary worlds", "md_docs_2project_2roadmap.html#autotoc_md184", [
        [ "1. Edit supported data for a new career", "md_docs_2project_2roadmap.html#autotoc_md185", null ],
        [ "2. Make creations shareable and recoverable", "md_docs_2project_2roadmap.html#autotoc_md186", null ],
        [ "3. Separate countries from today's league-pyramid convention", "md_docs_2project_2roadmap.html#autotoc_md187", null ],
        [ "4. Expose competition rules, then expand supported formats", "md_docs_2project_2roadmap.html#autotoc_md188", null ]
      ] ],
      [ "Friendlies, invitations and summer competitions", "md_docs_2project_2roadmap.html#autotoc_md189", null ],
      [ "Community building: people and ownership", "md_docs_2project_2roadmap.html#autotoc_md190", null ],
      [ "Turn the roadmap into a contribution", "md_docs_2project_2roadmap.html#autotoc_md191", null ]
    ] ],
    [ "Add yourself as a player", "md_docs_2contributing_2player-cameo.html", [
      [ "1. Add the player in the World editor", "md_docs_2contributing_2player-cameo.html#autotoc_md193", null ],
      [ "2. Or add one line by hand", "md_docs_2contributing_2player-cameo.html#autotoc_md194", null ],
      [ "3. Check it in a new career", "md_docs_2contributing_2player-cameo.html#autotoc_md195", null ],
      [ "4. Include it in your contribution", "md_docs_2contributing_2player-cameo.html#autotoc_md196", null ]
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
        [ "Variables", "globals_vars.html", null ],
        [ "Typedefs", "globals_type.html", null ],
        [ "Enumerations", "globals_enum.html", null ],
        [ "Enumerator", "globals_eval.html", null ],
        [ "Macros", "globals_defs.html", null ]
      ] ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"SQLLoader_8cpp.html",
"buyer__negotiation_8h.html#adcfa219ffeb419f93b6ca37c3b7c0d6aafe44ca8c56b1c2ef63141feeb23791a4",
"classAudio_1_1OnePole.html",
"classBrainFlowScene.html#a81ba911cf64d30014e53202b55fc9283",
"classContactViewScene.html#a84520009a09aa103398204190270dc2e",
"classDelegationPolicy.html#ac85849e003128b10e2bbf04ad884ce58",
"classEngineDebugger.html#a2051b767c1393eba2ca6a3386d87b174",
"classGame.html#a6a9e0e93590ed29fd847f066c9da72d1",
"classGameController.html#a716a73d47f8440dc076a003dafeeac7f",
"classGameData.html",
"classGameXgTable.html#a3f3671bd2b9a67375c42c629d1dd67d0",
"classInternationalScene.html#a0001113e4cf55758196bc3e9af7d2850",
"classMainGameScene.html#ab03572c4766155faffb0afc7bc0c2445",
"classManagerScene.html#a7d48b5725e324eac462d29cde6b99e65",
"classMatchEngine.html#a0729d375450feeb90773589b854f9211",
"classMatchEngine.html#a3f30986895be37f67f9000bab2feb292",
"classMatchEngine.html#a753fb700a7472db8e10b9b7dfca0ae15",
"classMatchEngine.html#aa993298d7782cf9c16e7343fef53acc3",
"classMatchEngine.html#aec8db833d9ec855a3b8c6dd0cebea3c7",
"classMatchReportScene.html#a98e2e58ca4ef8aa21879ea527e0a0dfa",
"classMatchScene.html#acab5a89d3999325433e4db2a63fb83b5",
"classNationalManagement.html#a08f578bb435b25786f36fcd5022166fe",
"classOppositionScene.html#af90271547ce92b9b476a5024b91f21b5",
"classRecordBook.html#a4fbd6fac1a0cfff57f9b67bb90e6d592",
"classRuntimePaths.html#aedd34fb245f047edd3057d21d0a400ab",
"classScoutingScene.html#afed49ad9d96de744f6ec18d6bbb1d5a2",
"classSettingsScene.html#aff9f5cdbddb73d988af688ddee4c2909",
"classStandingsScene.html#ad8f9af4824f15b49152ecd816eb4924c",
"classTeamTalkDialog.html#ad1e7813db53edfa13f5ef81b0a180098",
"classTransferMarket.html#a0d030c176ebded27935ae768c4b4d041",
"classTrueViewScene.html#a60da739881ba4dfa9acb4b8a3fb6feaa",
"classWorldSimulation.html#a75d170e087157bb76400c83d332be285",
"classYouthAcademy.html#a9ceb5fee1ffdb402285beded2122d5fe",
"competition__view_8h.html#a4b6d0726d6e1ef6797edf0fa7a04cce4",
"format_8h.html",
"gui__scene_8h.html#aaf4bddc3ff70ab62a07943e024b9942fa6a10ef350c59d8f8c85921c86ad75943",
"input__actions_8h.html#a8a654ed9d4649ea36dbe50b20f9743b2",
"lab__runner_8h.html#aa4670de7a4e3b6b325866db20fc346fca4912a737b0fb3d77c86d74267c58958e",
"lineup_8h_source.html",
"match__analysis_8h_source.html",
"match__body__binturong__members_8h_source.html",
"match__brain__capybara__members_8h.html#a9bff90484a9404c62854f9ddc0964711",
"match__derived__stats_8h.html#ad2d5016448969c0d8ffffd994247ef9d",
"match__events_8h.html#a6af6e0b936779ad5be26463896f0e5fdaefda66f5bcbc157a7bbfe70d58456e51",
"match__manager__binturong__members_8h.html#a12531f8b44b8126d349a28e028e933f5",
"match__possession_8h.html#ab6201f5c903b3901ca43081d4cf1171dad618870b6c18b3fe934c53cdf911203a",
"match__sandbox__bench_8h.html#a6a4902e04452dc1e0db93bf9e467a4bc",
"match__sandbox__setup_8h.html#a6ea668aa9d149753b005b78721079683",
"match__state_8h.html#aca6448151e924d2cb062632532d9081fa1b3081bf1a2ae1974b7c816e553d4b58",
"md_docs_2development_2sandbox-splash.html#autotoc_md116",
"namespaceBrainFlow.html#acbbd858a8f96db20f15770489ef745a8aa98f646b268fee827a65b60ef51941d4",
"namespaceFormat.html#afbc3776558ea9383328915cbf486ead3",
"namespaceLab.html#aa9e615f65f18f339638d02553fd63ef4",
"namespaceMatchdaySquad.html#a8546a982e752f092ebb42f3b93d32c4e",
"namespacePreseason.html#a363b2981329d341d008b4624bf1f4188",
"namespaceSquadNumbers.html",
"namespaceTrainingGround.html",
"namespaceUI.html#a842c6aea4cd1410ac2e6031afdbe7174",
"namespaceZoneRecordings.html#a0fd0f25089913507e8bc930e39fdc264",
"next__action_8h.html#a2b36e319f3d93cb4690bf692ffd220e8",
"records_8h.html#a383076144c72e9cf23ea3458a9493e1da4d56e693df2cb87c5f0c701c488e02f3",
"scouting_8h.html#aa533cfdf52b0ef9abd4ca06c8db28bd6",
"standings_8h.html#a33b67629ea0993c457924501a9e7ea0b",
"structAudio_1_1SoundCommand.html#ac75b83ddb59af241c94eba612fc35ad6",
"structBrainFlow_1_1Chance.html#acb2a23a5807778c32ca2d9c9bb667559",
"structCareerDayEvents.html#a60462f157a4ac771853bd0581ef7f4ed",
"structContactAssessment.html#aefb526cccf5b149670f502a5932f836c",
"structContinental_1_1Prizes.html#a8803cb2ecca2853d116ba2eee58e9727",
"structDrillParameter.html#adff459119a164c33494fb9e0a514a4cc",
"structGameController_1_1IncomingOfferView.html#afefc2992e8af78cb701758c81214dfb8",
"structHeldClearAimCapybara.html#a5f162026772fe5315f599b4eb6596aae",
"structInternationalScene_1_1AssociationLine.html#ae507a07ca01285f8f969ba5cd8c1d3b1",
"structKitPalette.html#a5d1bd8fb3718857801efdb337fd4c236",
"structLab_1_1MatchSample.html#a479bac210cd5ac354ba60b7ffcf0bc94",
"structLab_1_1MatchSample.html#abaa63e427fd8a4a64a50eddbc74e5d6c",
"structLab_1_1Summary.html",
"structMainGameScene_1_1LedgerRow.html",
"structMatchBall.html#a49bb0b9f02e15c97ed7f6bedb705085a",
"structMatchEngine_1_1BallRelease.html#a4d3024737a447e67cdb7b7f7d2f88a48",
"structMatchEngine_1_1PendingStrike.html#af311d84929e6956fdc4c464190138228",
"structMatchPitch.html#a25f38aa1a86f23be42089daae70bc3d3",
"structMatchRender2DTuning_1_1Ball.html#a4031919ca08157db364a683d4dd345f0",
"structMatchRender3DTuning_1_1Crowd.html#ab769bbda8ca0789fc5ee6500dfe776df",
"structMatchRender3DTuning_1_1Number.html#ad40284f2f9d5cd66193dbf3f23e06df5",
"structMatchRender3DTuning_1_1TouchlineFigure.html#a8e388610d548e255f4ff751bfb3d24e8",
"structMatchRenderer3D_1_1State.html#a141424e2d1b15257067c538984e7315e",
"structMatchSandboxScene_1_1ChosenSession.html#a3a7534182230d306d3f627d5b897489d",
"structMatchStats.html#a0bb62cd3babdc363f6f5296d812be8da",
"structMatchSubstitution.html#ae82125ef2d22ead3146a304b2f722b89",
"structMatchTuning_1_1DeadBall.html",
"structMatchTuning_1_1Dribble.html#aa8b8c72ea16bd9c0c900251bbd7444a7",
"structMatchTuning_1_1Officials.html",
"structMatchTuning_1_1Player.html#a7f3cf82e0b499fc0b7d821ea192dd370",
"structMatchTuning_1_1Shooting.html#a0a7d18dfd35ffc89639ebe79071f1c20",
"structMatchTuning_1_1Strike_1_1Profile.html#adfa2da08a63ffcba9cefa114f2ccdc2b",
"structMedicalScene_1_1RiskLine.html#a5291126396206013198094b06627057c",
"structNewsScene_1_1Row.html#a2b289d887ea8d43c0dec87cfc9f8970f",
"structPitchKit_1_1Line.html",
"structPlayerProfileScene_1_1ReportSummary.html#a0bef256687e6b01a0d2a77513a916245",
"structPossessionClaim_1_1Decision.html#aa5b67795ffafb566e973e16f5b37f8f0",
"structRenderMath_1_1Projection.html",
"structSandboxPageUI_1_1Style.html#a9b0282b76a1b8d65cd2c7a293651cdbe",
"structScoutingScene_1_1ReportLine.html#a3b353a1252f3e2d309d6089ad0a78b97",
"structShotLegs.html#a765cae67a33ac9afda036a6b5b0e8cf1",
"structStadium3D_1_1Geometry.html",
"structStoryDayContext.html#a92bc67b9875e84059643b053765ef7cc",
"structTheme_1_1Appearance.html",
"structTransferMarketSceneTuning_1_1Layout.html#ad07b112a8077a29952ed9520638e7c6a",
"structTransferNegotiation_1_1OfferTerms.html",
"structTransferTuning_1_1Market.html#a4bb7091f5a7a8addc5341025fa7762c7",
"structTrueView_1_1Painter.html#a2ae715d52b2a66c6df8a8e996a785ecc",
"structWorldEditorScene_1_1State.html#ab007d5ee7fa4a1e2bc0ee5f9ed9a18a7",
"structWorld_1_1FieldSpec.html#a0912b05971216e4eeb454a9120a75f20",
"structZoneFootprint.html#ab89b32cb1e2871fd9fd4b23428120407",
"theme_8cpp.html",
"transfer__negotiation_8cpp.html#a0df46e1ce256cf46492e98baa93f575b",
"widgets_8cpp.html#ac3344e2f055e10d32fbf6025172614fa",
"world__geography_8h_source.html",
"youth__academy_8cpp.html#abdfe5dce7a55d3e1c999f855ee3df434"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';