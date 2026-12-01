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
"classMatchEngine.html#a3f363519083b01e15387dc3d218a40f6",
"classMatchEngine.html#a7688bcb4b36546d3a93260d76c586169",
"classMatchEngine.html#aab56fe33bd18dc202e3b066234135aa5",
"classMatchEngine.html#aee28487f48e738cf5d650c0ea2fc52a4",
"classMatchReportScene.html#ad6e3d58ab0a55a86e05069a0144a4b4a",
"classMatchScene.html#ad30e4747de53bb742489c0b43ed6613c",
"classNationalManagement.html#a58074a375c237b4ebcbcbf2f11fcfa88",
"classPlayer.html#a1eb78a29d3f4e3f4394c78a684b82409",
"classRecordBook.html#a89e5cdf89f66fb0a4826650419901b4b",
"classSQLLoader.html#ac56e379115c14a9a295c9f11671e6bb8",
"classScoutingSystem.html#a0ebf1bf1a7e0488a2c83eb23fd92f697",
"classShotMap.html#a58279a0a9c4782ca83f0a7cd9d11f4bf",
"classStandingsScene.html#afcb89e9c05302af191e6b4b5187b4780",
"classTechniqueBenchScene.html#a042e560ee63ac32fb748e36943c6c7de",
"classTransferMarket.html#a26432bbf96ff014a5488b1bd6bcc92f3",
"classTrueViewScene.html#a855421d66c7afbc8697e4289be081650",
"classWorldSimulation.html#a7f1f57ae4b61d51b690817cf18d70333",
"classYouthAcademy.html#abf8b355b1b5f51aeba4f1b95ae7e52e9",
"competition__view_8h_source.html",
"format_8h.html#ac3441c924829946e40179ea8447c001b",
"gui__scene_8h.html#aaf4bddc3ff70ab62a07943e024b9942fa81c6e276aa3bbdb46adc904bac7f7886",
"input__actions_8h.html#aa2e50dbf7534ce80973bdf57266a4bb2a5995d98caf31b9445202b0f054fdc54e",
"lab__runner_8h.html#adb609db3ca64d81cfed0e162bb760f1d",
"loan__negotiation_8cpp.html#a60da498a65c8250b0ebf82da360d445b",
"match__audio_8h_source.html",
"match__body__shape__binturong_8h_source.html",
"match__brain__capybara__members_8h.html#ab26aab9d5430a8a8c84ddddb004fe868",
"match__engine_8cpp.html",
"match__events_8h.html#ae257f0d2298bc549b1760ca062ab8c5eacb90b4d795d28958c5940e3aaf6efe73",
"match__out__of__play__aardvark__members_8h.html#a7c9f468405ffe9a8216ae214bc4f7e01",
"match__possession_8h.html#ad22c51d405f163b53460b8790c8a3847ab32819dd27aceb8bc701f79dd48f6ff0",
"match__sandbox__checks_8h.html#acd5c7127b62e734c1217aadb97e98d6e",
"match__sandbox__splash_8h_source.html",
"match__strike__knobs_8h.html",
"md_docs_2project_2roadmap.html#autotoc_md186",
"namespaceBuyerNegotiation.html#a1bb3ce5fc0dca9ef8bd80e679c23cf48a009d482d7a7f2c31a448769637079f4c",
"namespaceGameXg.html#a9cdc01c6a9def008bdd2804bce40e49a",
"namespaceLoanNegotiation.html#a335a9bb17533ea37c418b45adde6a495a13727661cffa8b83aef4332c92dfad1e",
"namespaceMentoring.html",
"namespaceRenderMath.html",
"namespaceSquadStatusModel.html#aaf3d8d7da822e034244329a799f02565",
"namespaceTrainingModel.html#a7064ed1c640897ec57a0b8b875a1c7cb",
"namespaceUI.html#adfaf3045feff23ea1f4d62a55749a087",
"namespacemembers_func_g.html",
"next__action_8h.html#afe8abeecfdf325d03a089ad0454b8b8ea9c05d15f9917693938d30a4d7512719e",
"render__scale_8h.html",
"scouting_8h.html#aff3a7cab60ca5402167f6f06c843a384",
"standings__race_8h.html#a90c45eee77f26baf8bd9ff4c7fcb1311a6da7303be1f764b9ee9509a3b515dd63",
"structAwardClubTally.html#aa5306d31ae0b0635904cdb1ea10bcb3b",
"structBrainFlow_1_1OffBallRecord.html#a0ec2410e614ec881e98fdc9a768ab08f",
"structCarrierWeightsCapybara.html#ad9664ac21ffd14bf162c24e86b78fbf1",
"structContactOutcome.html#a9493ab76712534551c123e7d1b8af9fe",
"structCrashReport_1_1Pending.html#aaab9cbb38bc5c609f6134df468a6b20a",
"structDropdownStyle.html#a97a6f1fa1aaa47360c07441d0cd40c6a",
"structGameController_1_1PotentialEstimate.html#a83d964c4a3c4a5377d95c9c8f05677e7",
"structHolidayDay.html#a1d6ca704a5e2c5b64d1ea7b4ec63013c",
"structInternationalScene_1_1FixtureLine.html#abd4e27d11e317beeff226f4c9e6fe876",
"structLab_1_1Estimate.html#adeaec810725e5e4dec7400a6cd4fbf6c",
"structLab_1_1MatchSample.html#a51927ed56c019b2073cdf2638d70220a",
"structLab_1_1MatchSample.html#accc5c04e8a20750f3af45aaf3ea7b5a0",
"structLab_1_1TargetSpec.html#acbd77660d5a0fdfdeb46208898c068f5",
"structManagementScene_1_1PaletteEntry.html#adc927f734a87725f0ef81da574d2c434",
"structMatchCameraControl.html",
"structMatchEngine_1_1CollisionSide.html#a5b7ea693a1a20af5500cfb35e3e4de61",
"structMatchEngine_1_1RunAtTrack.html#a4624dcf39478744a75e7758e10a943d2",
"structMatchPlayer.html",
"structMatchRender2DTuning_1_1Grass.html#a611ef75e7df6f0cd2fb2feb3e2926654",
"structMatchRender3DTuning_1_1Day.html#ad9c7c8e5a61795a87e2a3f5bcfddc42c",
"structMatchRender3DTuning_1_1Player.html#a7b2b63e79f5e47bdc5011b18cc7afde4",
"structMatchRenderPlayer.html#a4a6156d003c0b83d15eea05445475aaf",
"structMatchRenderer3D_1_1State.html#a69009903aed7bdb8425ea78904776f55",
"structMatchSceneTuning_1_1GoalFrame.html",
"structMatchStats.html#a3e9fe2db577d45bf8453819fadbe1f4b",
"structMatchTuning_1_1Aerial.html#a58c5154f9d5ebafc0c3a3eaa7b6c8bab",
"structMatchTuning_1_1Decision.html#a0979dbd0e508339c30db40c7a3519046",
"structMatchTuning_1_1FirstTouch.html#a04d41f6e6e613067b1d9c859ca27788b",
"structMatchTuning_1_1Passing.html#a376849fa57ae9e1ea698df43b391a9d1",
"structMatchTuning_1_1Rating.html#ac402db39b943207e6c5cfe899897880b",
"structMatchTuning_1_1Shooting.html#af9e56005cdccd8ae4db8858e2fa10e61",
"structMatchTuning_1_1Substitution.html#a6fe80e0f71dc9cdb13f5c2f27f4baf2f",
"structMigrations_1_1MigrationContext.html#a1a7202859845a46f49e037fdaf5fb9e4",
"structNextActionFacts_1_1Report.html#a6bc0ada84d806e24dafe767a256478f9",
"structPlayerAgent_1_1Demands.html",
"structPlayerRig_1_1FootState.html#a49f35b820dd7a4ff837e38ea574fcf04",
"structPossessionSnapshot.html#a1d7c0245eba194f06fbfb97c2c4bbb60",
"structRenderMath_1_1Vec3.html#aa6af3385461623338e5cc26b459eb85e",
"structSaveError.html",
"structSeasonReview.html#a1a558f99bf9734189d308106d75e991f",
"structSideSummary.html#a585c353b71c1007722eb6028c063a597",
"structStadium3D_1_1NetPanel.html#a50a40157d329e237f08e30457ed9e0b6",
"structSupporterFacts.html#ae0ceecec2815905f8af54a5729de68aa",
"structTimelineEntry.html#a65bb2d2be0f782b3e6ad976d3679ad50",
"structTransferMarketScene_1_1OfferDialog.html#aa4ed2d4cd449d385e06bdf0b2b25f1d5",
"structTransferNegotiation_1_1SaleContext.html#a7516f384fa5ed684edbd8133899177e6",
"structTransferTuning_1_1Negotiation.html#ab2617fd77330c09efb96a55c1f846f1c",
"structUI_1_1Column.html#ab0c913e8f6c4bcb3d8cf736c27ba0dd8",
"structWorldTuning_1_1Board.html#a8cc4ce6d6b21a4c753a739c24f13989e",
"structWorld_1_1Library_1_1Entry.html#acf82f84f6344aed13cb447180c14008b",
"supporters_8h.html#aa48394cc3d97914b23573a4c83b1a4eaaf042fb0b5d98622563544a7c9f9f6829",
"thread__pool_8h.html",
"transfer__negotiation_8h.html#ac16348065bc0972cf21588fc7f36cd50a34668aea00cecc152cadc65aa483a1f9",
"widgets_8h.html#ab348516b6ffb4995e9ddd800117444e1",
"world__rng_8h.html#a524e3a7f11d051a2d8ad8b3d22ab4407a62aa3a09e8eda9892309a7e4eb6b96d0",
"youth__academy_8h.html#a9cf56b8aa1251a33c96e51201a494b33ab4dae53508b9c0e4eece24b4970db203"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';