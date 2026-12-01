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
"match__derived__stats_8h_source.html",
"match__events_8h.html#ae257f0d2298bc549b1760ca062ab8c5eab3a576f5cc2060ab5c6ffc525bd9b7fd",
"match__out__of__play__aardvark__members_8h.html#a62fff13670056e4964f7c641e21cb7e0",
"match__possession_8h.html#ad22c51d405f163b53460b8790c8a3847aada26a5f5de8705df157bc75769119f6",
"match__sandbox__checks_8h.html#a33890eaa757b6413061ec9f5f72b9fc4",
"match__sandbox__splash_8h.html",
"match__state_8h_source.html",
"md_docs_2project_2roadmap.html#autotoc_md185",
"namespaceBuyerNegotiation.html#a1bb3ce5fc0dca9ef8bd80e679c23cf48",
"namespaceGameXg.html#a96a1744692ef318716d8643ac6e16d26",
"namespaceLoanNegotiation.html#a335a9bb17533ea37c418b45adde6a495",
"namespaceMedicalCentre.html#afe7aed0122ae148e438ddbf2a9048962",
"namespaceRecords.html#ad8e84dbab36ca177d9a40ef619339828",
"namespaceSquadStatusModel.html#a9d14502673a61f3d080a10444642a2c8",
"namespaceTrainingModel.html#a6882da818bed2deeab58667b24d8de11",
"namespaceUI.html#ade05cfb9bf2ebb85903eb463e21851b1",
"namespacemembers_func_f.html",
"next__action_8h.html#afe8abeecfdf325d03a089ad0454b8b8ea8a7cc34b5468aee1d74754ceee7f35de",
"registry_8cpp.html",
"scouting_8h.html#afb6a9b99bbda0a8ffebebd5c5db9dced",
"standings__race_8h.html#a90c45eee77f26baf8bd9ff4c7fcb1311a3ba600b22d9bdd208addfc7e734daa56",
"structAwardClubTally.html#aa0733cd8ad67e096aa07e8422efefd88",
"structBrainFlow_1_1OffBallRecord.html#a0ec2410e614ec881e98fdc9a768ab08f",
"structCarrierWeightsCapybara.html#ad7c87a18a7457e9ee2d678f8e423cae8",
"structContactOutcome.html#a6ca0cf4d7776ab12973a0a3c6debac83",
"structCrashReport_1_1Pending.html#aaab9cbb38bc5c609f6134df468a6b20a",
"structDropdownStyle.html#a93951e7da357c1f329cda57e38e6c52e",
"structGameController_1_1PotentialEstimate.html",
"structHolidayDay.html",
"structInternationalScene_1_1FixtureLine.html#ab57878295c470649db095828f7f4463e",
"structLab_1_1Estimate.html#ade8d46eca1c12fadd253ae20648b3199",
"structLab_1_1MatchSample.html#a4a3506d4dc39c887211c4fa7cf1f064b",
"structLab_1_1MatchSample.html#ab94a1237f29de36a129c7be07bbf81a8",
"structLab_1_1SeasonVitals.html#add846c706985f085d4123c9e1d108ca3",
"structLoosePathPointCapybara.html#a87ac2825b02bd799ad4acbcb906a6a02",
"structMatchBall.html#a2e4ac018b47c82f23d47c3c1a2f8781e",
"structMatchEngine_1_1BallMotion.html#a1f25947e632729076ced4aafed6a21e5",
"structMatchEngine_1_1PendingStrike.html#a7eba400b890bc81be36d2822562e66d2a813461e0c58e7ad59a2fd83ca2237fec",
"structMatchKits.html#af86df46484df2828428165593185dc92",
"structMatchRender2DTuning_1_1Ball.html#a4031919ca08157db364a683d4dd345f0",
"structMatchRender3DTuning_1_1Crowd.html#ab769bbda8ca0789fc5ee6500dfe776df",
"structMatchRender3DTuning_1_1Number.html#ad40284f2f9d5cd66193dbf3f23e06df5",
"structMatchRender3DTuning_1_1TouchlineFigure.html#a8e388610d548e255f4ff751bfb3d24e8",
"structMatchRenderer3D_1_1State.html#a141424e2d1b15257067c538984e7315e",
"structMatchSandboxScene_1_1ChosenSession.html#a3a7534182230d306d3f627d5b897489d",
"structMatchStats.html#a0ea628d0edeea9f2a6daf4ef71b65fd8",
"structMatchStats.html#afe56e13d336dc0c7927d1710723ce8c5",
"structMatchTuning_1_1Control.html#a86c40f65ca5994133a3d302d8803bb32",
"structMatchTuning_1_1Dribble.html#a96e07bc31bbc36bb7560f422642e2e6b",
"structMatchTuning_1_1KeeperSmother.html#af2dcc98d3ab50636a398af8fe8dc7694",
"structMatchTuning_1_1Player.html#a6b96486c00ed36957c72cd2986c2f02d",
"structMatchTuning_1_1Shape.html#afa59fa83320859c29e7f009461c49421",
"structMatchTuning_1_1Strike_1_1Profile.html#ab018976fbde3e15cb8e15de363241aba",
"structMedicalScene_1_1InjuryLine.html#ae66e686c1043a6daf3c6f81872c6ee9c",
"structNewsItem.html#aeb80c3ad77523f4ccb45d3dbdb875670",
"structPitchKit_1_1Layout.html#a950dcae9a2ed17774da70248f2f7aaac",
"structPlayerProfileScene_1_1AttributeLine.html#a725bdefdf87876c8d48ce271a7df92f8",
"structPoint3F.html#a1168b9f62ec9cd9837cce6777dcf3791",
"structRenderMath_1_1Mat4.html#ae14ac99764d3a08118a1eaa7f2e75861",
"structSandboxPageUI_1_1Style.html#a2ad84520e7896d7d53b14712b22cc736",
"structScoutingScene_1_1ReportLine.html",
"structShotLegs.html#a6b9e76cacf4c58de2f4a472af5b5bac3",
"structStadium3D_1_1Face.html#af62547d19eaa2acfc49f4b8c72435fc3",
"structStoryDayContext.html",
"structTheme_1_1Appearance.html#a1b240bd651fc487a268a2df1832cf326",
"structTransferMarketSceneTuning_1_1Tables.html#a18b0ad6e12f94ea6a2127306dc1a11a3",
"structTransferNegotiation_1_1OfferTerms.html#a13a8c0ed6d921a0307faed94d1816ffc",
"structTransferTuning_1_1Market.html#a624dbfa6fdf4b6b0377eb5676758efdd",
"structTrueView_1_1Painter.html#a5bc96d35ce9844aad18c4d19b2911741",
"structWorldEditorScene_1_1State.html#ab74f34653c419b5bec2558f6905effd2",
"structWorld_1_1FieldSpec.html#a4fd7de54d0cc1d079c760eb1a0377b57",
"structZoneRecording.html#a166398cca57efffe2d77fbd4ec5f3b55",
"theme_8cpp.html#a470581765af350dab1b006ba01867111",
"transfer__negotiation_8cpp.html#a1e859fa873babe538538792ba064df0c",
"widgets_8cpp.html#ade05cfb9bf2ebb85903eb463e21851b1",
"world__io_8cpp.html#a363cc65927183009514cb367669e179f",
"youth__academy_8cpp.html#acccc99bab789698260d4b3ac5ffe40f0"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';