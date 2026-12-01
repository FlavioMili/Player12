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
"classMatchEngine.html#a3fdbbb2e64f17840137a67aafba0ff81",
"classMatchEngine.html#a779778b61591ee5a62430d0f9d61767e",
"classMatchEngine.html#aadbcf6031238b894a82a36a3d7424643",
"classMatchEngine.html#af01737992c072cd2bab5aa814f1575bb",
"classMatchReview.html#a4bec62f2e159764bb17012178f54b8ab",
"classMatchScene.html#ae908e9545700ea1638368cf9506ee6b8",
"classNationalManagement.html#a8a08e9bf1a2f31723aa33de29b609adf",
"classPlayer.html#a549a0e5ea232bb9fc23b46f989632a43",
"classRecordingComparison.html#ade509d3b0441cb8a7c5fc4ae4ee1244a",
"classSandboxRecorder.html#a48edfa62df8548b64c61302016a02078",
"classScoutingSystem.html#a2c9b14b0cb876d4361abdcd980a2ca58",
"classShotMap.html#ad82ae0c6c4dc0ecf1754fcdf36854f87",
"classStoryEngine.html#a2be29d7fae4767d56ec47607b02e1ff5",
"classTechniqueBenchScene.html#a2e11d8ce396fdc56092ba083f6d921ca",
"classTransferMarket.html#a44b5ac2b904b9b43377f5622d63f6829",
"classTrueViewScene.html#abcbe9a54228b687a39c408f31aebc713",
"classWorldSimulation.html#a9fe836e5985cca3727c565f3705b04d9",
"classYouthAcademy.html#ad4a614449410aedbdcaaad94ef8b1bf4",
"continental_8h.html#a5c37cb9eb5ac4ff4a1a032d666c501cd",
"formation_8cpp.html#ae13d3c7e8946d3cd01580511626dfe9d",
"gui__scene_8h.html#aaf4bddc3ff70ab62a07943e024b9942fabc203dec0e2f4c9bab2181f4ebe84e1a",
"input__actions_8h.html#ac45298662c3678b82be79fd9d503f0e3",
"lab__stats_8cpp.html#a6a28ca2a93f796f29ed6d3a780525071",
"loan__negotiation_8h.html#a335a9bb17533ea37c418b45adde6a495a34348f756fae8037b07de6cb3edca118",
"match__ball__physics__aardvark__members_8h.html#a0895988c25c9171f6047dccf67c4586b",
"match__brain__aardvark_8cpp.html",
"match__brain__capybara__members_8h.html#aff6f5471840d0dc7dcb0b2c9b7475a4c",
"match__engine_8h.html#a3f2bffb7346b7caffae490d09ed55083a330fc6503c860962996e8d349a0c8f44",
"match__first__touch__knobs_8h.html#a1cbcef95209a1d93d71493b72d7d421cab25579b278b15cc7c8174b8a04495d8e",
"match__pitch_8h.html#a70b916ca7cb7e7b144259d9aca8e9f39a3cfcc89e41f86181b1eaffb39e2e16b0",
"match__possession__dispatch_8cpp.html",
"match__sandbox__drills_8cpp.html",
"match__sandbox__true__view__shapes_8cpp.html#a37bfbdf2de71755e247e31719f9972aa",
"match__strike__knobs_8h.html#ac8f4f586c44035afce9b9c927aff2441a7644d5e817d92aba17f55698bc57270d",
"md_docs_2user_2installation.html#autotoc_md168",
"namespaceBuyerNegotiation.html#ae14b96fbe35e926af0b1222a9aeab048a7b2dc9d9e9aee18ba79de52f39da8257",
"namespaceInput.html#a8ec13ec2f440d06f5516165e1d2d7a62",
"namespaceManagerMarketModel.html#acac26de366e02fc1d25fc48899ae6695",
"namespaceNavigation.html#acd36df145816b2a48bd0fd63bc212ea8",
"namespaceSandboxJson.html#a6ea668aa9d149753b005b78721079683",
"namespaceStandings.html#a544773f8fa08fea086ca5dfa0175ce10a0d4f668b22e2ceaca09f22ce0309cea8",
"namespaceTransferNegotiation.html#a9cc598b6a782993a73c041a9a70277e4",
"namespaceWorld.html#a263d5d3f76d6868c4964786fefd63221ad2bb2c560c5a6742a5571b65e8da109f",
"namespacemembers_vars_h.html",
"onboarding_8h.html#a90ff1381c79d6b3eb3a853e22f612426a7381655f6e41ebb51d11cfe92f4ded71",
"runtime__editor_8cpp.html#a9723d438d421f033f67d91cdbff15a6a",
"season__history_8cpp.html",
"stories_8h.html#a509d87b6a9be3963435af132a6ba0360",
"structAwardsScene_1_1Winner.html#a96f18faeaf0c6f7d1bf5bf56da0827ce",
"structBrainFlow_1_1OffBallRecord_1_1MeetPoint.html#a3348e152678bfe835a4efcc0d3fac2d6",
"structClubScene_1_1HistoryRow.html#a0732c9cae8f7ac5f2015323b232836ff",
"structContactRequest.html#a7fcc7092855b2b1fe04bc85e6e835764",
"structDebugInspector_1_1PlayerTotals.html#a654c4351151077327352f73c0d56b5cd",
"structFinanceSummary.html#ac2fdfdd5756de95c52fb6ab176393f08",
"structGameController_1_1YouthPlayerView.html#a653b9557d1faf81b2cf9c9ce0b247860",
"structInboxDilemmaCard_1_1EffectLine.html",
"structInternational_1_1Fixture.html#a7e963c4bbba0a10972efb89676d0e383",
"structLab_1_1MatchSample.html#a008c72e04de30b6414cecf36540374f2",
"structLab_1_1MatchSample.html#a8469144618cedf8232fab1fce93aaccb",
"structLab_1_1SeasonOptions.html#a452ac79756a06beb9a304535fea9403d",
"structLoadChartDay.html#a563a97cc95df78ff393c10b51d0f078f",
"structManagerStint.html#a3ba24974a568b2077f60a458ca27fdfa",
"structMatchDecisionDetail.html#a4e62d04e239cd5d9b9b3f89a0d18365f",
"structMatchEngine_1_1JitterTrack.html#a28b649fdd0c0360d6a3d99338663b9ef",
"structMatchGround_1_1Rect.html#a48b8f6f1a88421dcd44399a5bfde1939",
"structMatchPossessionState.html#a44cbe0364ba8cbb4dda1b8d98af2308f",
"structMatchRender3DTuning_1_1Camera.html#a7f4ffa20c103711b461013c23b87f996",
"structMatchRender3DTuning_1_1Hud.html#a6203d5f855ecbbe18a2a361c0423aa09",
"structMatchRender3DTuning_1_1Sky.html#a77133dfe2934c7b49c6c2e7f2bc8d50e",
"structMatchRenderer2D_1_1State.html#a70860ac588ae1cc4d9682e3ffad1c43a",
"structMatchRules_1_1FoulContext.html#a086391e7f38a7894ae0a8c782bc925f8",
"structMatchSetup.html#a06c043619bcbfcd9bc73653e7d43ffd5",
"structMatchStats.html#ae8742b6764df43ba3f7dfc128d4ee61a",
"structMatchTuning_1_1Control.html#a04d3fdc99d9fbd56b2b39cc514604b50",
"structMatchTuning_1_1Dribble.html#a6e74acec5d7ec3fd2d659602e7bb9f49",
"structMatchTuning_1_1KeeperHeld.html",
"structMatchTuning_1_1Player.html#a43d34cfe251e078affbcc7125875ba3e",
"structMatchTuning_1_1Shape.html#ae0bf89ccd05ba2eb32be1831f8b05dc5",
"structMatchTuning_1_1Strike_1_1Profile.html#a4aff6e2d1207bea180c10bb820cacff6",
"structMedicalRiskRow.html#a203dd5e2466f3ec539c13773770ae916",
"structNewsFilter.html#a7b63cddc607a36fe791f54278bf60fef",
"structPitchKit_1_1DummyShape.html#a635efd7fb16064d8cf161ef4478a3ed4",
"structPlayerNote.html#a1f04bfb64bf6a04f1e66890b5fffd85b",
"structPlayer_1_1MarketValueCache.html#a1eac4fc51872724bf8c6f264a99a90da",
"structRenderMath_1_1Projection.html#a0fb4e3aa0aa1ed2e784f8ae1af1578e7",
"structSandboxPageUI_1_1Style.html#abf66c63a5622355be442c5e9c529233a",
"structScoutingScene_1_1ReportLine.html#aa6c74644eb3f74ea8e33c7d6a9215946",
"structShotLegs.html#a93539014c9a7ec7e6c8cdbca907c40f2",
"structStadium3D_1_1Geometry.html#a19656e7e009a9c0a20535baa31d3c1c4",
"structStoryRecord.html#a8e950bb21052ef8e6165fa46582ce6a8",
"structTheme_1_1Appearance.html#a543b782abdb2b37ddad48617509f210a",
"structTransferMarketScene_1_1Filters.html#a10a7acc920c6c05a2fd6392bbc5348eb",
"structTransferNegotiation_1_1OfferTerms.html#a6987636ff76dffa4920f460ec86d6729",
"structTransferTuning_1_1Market.html#a6e513f2f9c12e9247ac204e3fe02bbc4",
"structTrueView_1_1Painter.html#a7f2374a1c665f1f1746f6241dc309423",
"structWorldEditorScene_1_1State.html#ac30a237533fec464afc404dee14bb765",
"structWorld_1_1FieldSpec.html#a84cd648823478d1045278eb12f323b26",
"structZoneRecording.html#a4b65e00499df25dffdd6119031fb248d",
"theme_8cpp.html#a74972883c09e1a9e0809747303407e48",
"transfer__negotiation_8cpp.html#a3cf5b0d9b3ca0166c43652df30d2a063",
"widgets_8h.html#a00b3a6224891324e07718e9971dd691b",
"world__io_8cpp.html#ab701e3ac61a85b337ec5c1abaad6742d",
"youth__academy_8cpp.html#afc622906245ecf0e0c0132cb312c7edb"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';