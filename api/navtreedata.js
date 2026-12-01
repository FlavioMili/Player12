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
"classMatchEngine.html#aec946066a319038c31cf2f746830a3ef",
"classMatchReportScene.html#aa6a2b318a5cba1f6dbfcf4ba4ae70540",
"classMatchScene.html#acb069eb7a477380e0ce806ea1ca74a2b",
"classNationalManagement.html#a10aa568581f8971d108d0af82c362043",
"classPlayer.html",
"classRecordBook.html#a51a22bcd1f0819d6440268c27e090107",
"classRuntimePaths.html#afc1af322ab9ca3f58b095afe5d104245",
"classScoutingSystem.html",
"classSettingsScene.html#afffae04fb7fb13bd84877ca4290842ab",
"classStandingsScene.html#adbd33ceb01c0a516345edb7ba615b52e",
"classTeamTalkDialog.html#ad89a6ba41269bdc997caa88907dfb572",
"classTransferMarket.html#a0d794d7c65c549597ddef48acdf62e89",
"classTrueViewScene.html#a62889b10162b15b13ee0b63dc25bcc17",
"classWorldSimulation.html#a7740ee7e63c150e15bad81be099223f6",
"classYouthAcademy.html#a9dbe60437f808bac10e32265a9b1fe0f",
"competition__view_8h.html#a78cfaa5c0f665fd9952435a96cc08e31",
"format_8h.html#a1050b2f3b40b879f2618a0c824634f70",
"gui__scene_8h.html#aaf4bddc3ff70ab62a07943e024b9942fa6ac3227c311790fb4c3ebbe16920f93a",
"input__actions_8h.html#a8b397083c654fc74349ac8549c31f99d",
"lab__runner_8h.html#aa4670de7a4e3b6b325866db20fc346fca81642e93a2976a93922ea3e89bfb8902",
"lineup__scene_8cpp.html",
"match__analysis__panel_8cpp.html",
"match__body__dispatch_8cpp.html",
"match__brain__capybara__members_8h.html#a9ec211a00d1d1b5a32eb07d831bc765f",
"match__derived__stats_8h.html#ae42178eb08665e5044f49811374c7086",
"match__events_8h.html#a6af6e0b936779ad5be26463896f0e5fdaf5cf47ab06d0d98b0d16d10c82d87953",
"match__manager__binturong__members_8h_source.html",
"match__possession_8h.html#ab6201f5c903b3901ca43081d4cf1171dadaaf3066104404db3e26e2b82a3eba66",
"match__sandbox__bench_8h.html#aab8899386fab91e8fe6cac2bb23489eb",
"match__sandbox__setup_8h.html#a88a57be5b3d51be1fa79d71334f2184f",
"match__state_8h.html#aca6448151e924d2cb062632532d9081fa4652c1e0327ad75fd82cbc5e7bf322bf",
"md_docs_2development_2testing.html#autotoc_md118",
"namespaceBrainFlow.html#aec6d24a83287de24b8680a9c6daf108b",
"namespaceFormation.html#a10f0c17a6d58cae61cf2e1cfad9d972c",
"namespaceLab.html#ab021b19469c2dd2522a234b6f98444b8",
"namespaceMatchdaySquad.html#aa2bceebd02986eaaa2c51fd37f039084",
"namespacePreseason.html#a6b5ecf0ddd227a01c65b110cebe2ab83",
"namespaceSquadNumbers.html#a2e5e5cbc92c0ee1ddc0c267f3b743ae8a4bbb8f967da6d1a610596d7257179c2b",
"namespaceTrainingGround.html#a43e8fcefe4b2a94020cbb6f767049d84",
"namespaceUI.html#a993c47f793264d76af4a0e9cd18eac18",
"namespaceZoneRecordings.html#ab407aea03bbb04cd491c9348765b27f2",
"next__action_8h.html#a3cc52534e435d7761875f3148340664da161cf575fcfe209020ccbe9e57ca0ecc",
"records_8h.html#a383076144c72e9cf23ea3458a9493e1da56f30c72a54aa636980a18f1fe61269c",
"scouting_8h.html#aadc80680b4c5c35f70bcdd250f21d56c",
"standings_8h.html#a6a8e7f0f4a3fa0dd1038650959481a95",
"structAudio_1_1Svf_1_1Output.html",
"structBrainFlow_1_1Chance.html#aea7d29b589812183c83b4dbe0745b8fd",
"structCareerDayEvents.html#af3a86f50135179dd42f049b7dc9bfece",
"structContactFactor.html",
"structContinental_1_1Prizes.html#ab22d970420f806132499b038111b23fc",
"structDrillParameter.html#af55c83e31765c879421646afd2de65da",
"structGameController_1_1NationalVacancyView.html#a1f70c5b0a9e36a6ddbad14d5a708463a",
"structHeldPenaltyDiveCapybara.html",
"structInternationalScene_1_1CalledLine.html#a01f5aa1f783beadfe3064aeb1bb09b87",
"structKitPalette.html#adda103d094395713c1b231c6a999b188",
"structLab_1_1MatchSample.html#a49ef084408b6a72c12fb3f06f933fb99",
"structLab_1_1MatchSample.html#abc471c662b43a311a93ca4eccca4ff29",
"structLab_1_1Summary.html#a34dd3ee591e1df4c820ced538dbdf719",
"structMainGameScene_1_1PlayedMatch.html#a26d85b7ddadea76a255555b4ca37736d",
"structMatchBall.html#a772e46e7eea428ea3615911a30216e01",
"structMatchEngine_1_1BrainTraits.html#a47ed21a2e9170f22788fd3a7b30ac920",
"structMatchEngine_1_1PokeRead.html#a9c92d6c749a67680475a8c1e6a24b45a",
"structMatchPitch.html#a67e5c91c633814e59905cf2a242e83bf",
"structMatchRender2DTuning_1_1Ball.html#ab9fcb68542d99127bc5f26792813fbdc",
"structMatchRender3DTuning_1_1Crowd.html#af08c8466b292f845282a3614c3302711",
"structMatchRender3DTuning_1_1Play.html#ab52d69d6a1c5d24fecd489203d2ccad1",
"structMatchRender3DTuning_1_1TouchlineFigure.html#afa5c57e862084a0520a4713c29db216e",
"structMatchRenderer3D_1_1State.html#a24376da7dc025b2623c4750a594c2305",
"structMatchScenario.html#a0f7ef13dd4798bc1710606a5b654276c",
"structMatchStats.html#a179d136cfad070457fdd3677e8e7ee91",
"structMatchTeamPlan.html#a862d09f7befaf19ee7216d8ae7c6f7d5",
"structMatchTuning_1_1DeadBall.html#a3b99122d157ec47b1bca129c6719ed05",
"structMatchTuning_1_1Dribble.html#ac71798f68a7b00ab65c7b5e9542083ba",
"structMatchTuning_1_1Officials.html#aae2326d14942742ec167a40a36a3a7f7",
"structMatchTuning_1_1Player.html#a99e3c3c5139036792d0c55c200b3b0f7",
"structMatchTuning_1_1Shooting.html#a3b46043274de6fc7fc0455b712c1651d",
"structMatchTuning_1_1Strike_1_1Shot.html#a4b65dc93dec005199a4b02e2109a288c",
"structMenteeState.html#a63cf63182d015ff0e485d0eaf46911f4",
"structNewsSources.html#a935e1653f0990e25a13002fb2a27db70",
"structPitchLaws.html#a44b604e8c7d5aa7042295f87212353f1",
"structPlayerProfileScene_1_1TransferLine.html#a90c2053228c0c30f9cab7e1dc57e722b",
"structPossessionControl_1_1Evidence.html",
"structRenderMath_1_1Projection.html#a4d358e0a8514b0bcd9b90538fd783e91",
"structSandboxRecorder_1_1IntentChange.html#a09d5e7299e989991cfb65e29d7b10d2d",
"structScoutingScene_1_1ScoutLine.html#ab6d91962622ff72c92aae32141c3e9b6",
"structShotLegs.html#afa04b18faf628572d7af117708fd93e8",
"structStadium3D_1_1Geometry.html#a58149191fa0bf507c4b8452dd46d18fa",
"structStoryState.html#acf8ef8677b8d396bfc56b3bc0caa154a",
"structTheme_1_1Appearance.html#abeefb046e129c5478dc778811762181f",
"structTransferMarketScene_1_1Filters.html#ac3ce3bff29958fc78f2cd791c9585599",
"structTransferNegotiation_1_1OfferTerms.html#ab59a36eeee6af5fdd40479d514d3a607",
"structTransferTuning_1_1Market.html#a90a7c9de7eac8d763686c3b2727f6a9f",
"structTrueView_1_1Painter.html#ab9457e80046cfda28fcf7da37ceed349",
"structWorldEditorScene_1_1State.html#ad1376fc863aff2ddbf4c98afe38c9725",
"structWorld_1_1FieldSpec.html#abe21b280d95437f35c01b343d8abe731",
"structZoneRecording.html#a80c049462d975ef1e74564c2fa2d6a2b",
"theme_8cpp.html#aa14c29b77c9ac5f72844970ad79a0eef",
"transfer__negotiation_8cpp.html#a8a233136ebdb9390a69c1c67dfae696e",
"widgets_8h.html#a1ab758aeec3fce0db7482370674190f2",
"world__io_8h.html#a02ec13683b044b2373a983f3b807d4c9",
"youth__academy_8h.html#a18c3ca646a43f69621eab471c38ba186"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';