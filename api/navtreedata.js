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
        [ "Variables", "globals_vars.html", "globals_vars" ],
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
"classBrainFlowScene.html#a810219b890c552092430a1e7a536c8b9",
"classContactViewScene.html#a84520009a09aa103398204190270dc2e",
"classDelegationPolicy.html#ac85849e003128b10e2bbf04ad884ce58",
"classDropdown.html#ada1eb2c45f5e4b1eadc569dee6ee4c92",
"classGame.html#a42d83745dd32304645e3185713fc3e1b",
"classGameController.html#a6bee65561c9176d5f27e7775da465a00",
"classGameController.html#af9e82c960287e2d2f406f99411ad4350",
"classGameXgSweep.html#afb7af4874849d6ab950a83d8ce4cf160",
"classInteractionSystem.html#acbc9034a56fde8e7e694bba5b0cec955",
"classMainGameScene.html#a8a7bd1db9f842878c2c3122a71347062",
"classManagerScene.html#a53b1d356d53deeaa86f394e232a2af94",
"classMatchEngine.html#a03752aa5da8e54fb1e4528ab53874ae3",
"classMatchEngine.html#a3ce1ec0ddca4f61c73ccac02b55f66b1",
"classMatchEngine.html#a71bdfe2116e9502cde02dff8e1c5d65d",
"classMatchEngine.html#aa5f86a71f3ab2d7d59d7e1ad541dca58",
"classMatchEngine.html#aeb3561d88c37f313d67e5d4e715e97b0",
"classMatchReportScene.html#a27012f02690b0b195854a67be02f65d3",
"classMatchScene.html#ab2840d43ad91585bc8f4fcad44b4e581",
"classMigrations_1_1FutureVersionError.html#a675288bf26fe399b34a2158ad49e18db",
"classOppositionScene.html#a12b1b61ae76833e444646a0494d89b3a",
"classPreseasonScene.html#adc7a0e172b4f270809f500b5e1a70d51",
"classRuntimeEditor_1_1Payloads.html#a6569c6a3f2f7a9490075fb7fae559728",
"classScoutingScene.html#ae98b707459eb38c2a1dfd30a4e300f59a633a6c7a6b9958f8174250094daf1e6a",
"classSettingsScene.html#aab8a7ac45eb9e82e8209d091b8d545d0",
"classStandingsScene.html#a569830308da4ef8891e2f5bf9fb443a2",
"classTeamSelectionScene.html#ae27b545cc138384acecd9636055d4fde",
"classTrainingSessionScene.html#a8c7a0dad7cb51ee3573f0ccc2ae3322c",
"classTransferMarketScene.html#ac9a3badb36a72ce29a6fd53d5f6410d7",
"classWorldRng.html#a152f79a4f64313e77617183533d31883",
"classXgMapScene.html#a7b9d47e9522edcf756dd033f85005659",
"club__economy_8cpp.html#a66352421cdaf01a4057fe01e9ef803a8",
"dir_cc4e523a6256dd0c96c16a7a93e22270.html",
"global_8h.html#a3eff294c745f828bf470bbc2a105c76b",
"inbox_8h.html#aefbfe5315c710b2b30ed3cd277a43c2b",
"interactions_8h.html#aa8e7a97ca6d6cad147e8a063859337ff",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da88588bacf0dad76870d7ede67a0ddbdf",
"manager__career_8h.html#a3e20c4b023a150749de55e8aa62f5bed",
"match__body__binturong__members_8h.html#a34d57b02b859fbb3b8b9f77d9ea0fe60",
"match__brain__capybara_8cpp.html",
"match__changes_8h.html#aa0c7a8c1fad8daa8c2b7ab93d1d22c9ba17e63d315312d1dbee13ccccf09bfa96",
"match__engine_8h.html#abda29f16afa6758b217a10755c432d2b",
"match__ground_8h.html#abe2b3ac5606f9e294b65a80c08644e95",
"match__player__rig_8h.html#a162ebd1acd775c5431589ad1e84c482a",
"match__referee__binturong__members_8h.html#a0a627b265d62b9567b5b3cec4a438399",
"match__sandbox__page__ui_8h.html",
"match__sandbox__tuning_8h.html#a68369b78a83b930ae13a0c03172d8da1",
"match__touchline_8h.html#a4b3150e6a9c57dbf4def7ee87dbdd7fc",
"mentoring_8h.html#a18a3f2780dfeb32c1c2e4421ce111265",
"namespaceCompetitionView.html#a4b6d0726d6e1ef6797edf0fa7a04cce4",
"namespaceInput_1_1Ids.html#a9874f818bb59e20e1df513aeeab20277",
"namespaceMatchChanges.html#ab4bf13bd1e2ba9ebb8288d09dfc9493a",
"namespaceOppositionRules.html#ab1c12d8ff77fba38afd3a22a73ddf7d8",
"namespaceSandboxPageUI.html#ae3498dfd5326bd9ee18bbc6488a1b905",
"namespaceStories.html#a33d9aeb4171fa83c585bde4aaf2688c7",
"namespaceTransferNegotiation.html#ac16348065bc0972cf21588fc7f36cd50a9ba166ad8bf53dfacfeb01d9aa9a9493",
"namespaceWorld.html#a80089e4194b83ba15eea689f7113eccf",
"national__job_8h.html#a85e27015bc99f80cf1847ac30b01c82a",
"opposition__report_8h.html#a5c9fbf51d02e1a2eb2155f132340f6e1",
"runtime__editor__validation_8h.html",
"set__pieces__dialog_8h_source.html",
"stories_8h.html#aac6801c23c9984cac4794a1683a61d1a",
"structBenchSpec.html",
"structBrainFlow_1_1OffBallRecord_1_1MeetPoint.html#ab8aff404f71b6e468e781f599fd62de8",
"structClubScene_1_1SupporterLine.html#a7d5a2b8a1d5fd3c2bbae7d321cd8b456",
"structContactRequest.html#a7fcc7092855b2b1fe04bc85e6e835764",
"structDebugInspector_1_1PlayerTotals.html#a484067d0c328cc67ed3f95f9223aee18",
"structFinanceSummary.html#a360ab998cd207f45dccf66a486978383",
"structGameController_1_1YouthPlayerView.html#a422ba2714e745894a62699446b7fdb4a",
"structHolidaySummary.html#acf31514e51317dd1f4235dd2a7108d29",
"structInternational_1_1Fixture.html#a6f3375ff1cb46fbe8798bc85bb530347",
"structLab_1_1MatchJob.html#acebda6a17ff3990c762f3e02620cde66",
"structLab_1_1MatchSample.html#a76a1a5aff1d4ecbaf7797fd7dfb0fb44",
"structLab_1_1MatchSample.html#ae13c4c53be6b97f1b7de8abfeb737f91",
"structLab_1_1TierVitals.html#a3828bdd6c3f516fd4a4f4e70bc559fca",
"structManagerScene_1_1AwardRow.html#a3e5cf8ef78beb744701066cab3ffe939",
"structMatchChanges_1_1PlannedSubstitution.html#a6215e369982cf05c35846a67b1cbe59a",
"structMatchEngine_1_1EnduranceLanes.html#a0638ab3a54fabc9cbf67f8b1898f5df7",
"structMatchEngine_1_1ShotAim.html#a7e4b81a600192859b0c1a7f0320fe2b1",
"structMatchPlayer.html#a460000feb5ef59f3af9740942373cc5c",
"structMatchRender2DTuning_1_1RefereeSignal.html#aa7794bf34b4dce53d001d79dba956358",
"structMatchRender3DTuning_1_1Fixtures.html#a256a36066a92f0aa8a6044e5a57052aa",
"structMatchRender3DTuning_1_1Player.html#ae77a0ff278e1aa2e000d5625754d80a8",
"structMatchRenderSnapshot.html#a2a779fdc91f1bd4bb66a39550b62cc64",
"structMatchRenderer3D_1_1State.html#ab2148bde514e403ed43e84caf829b522",
"structMatchSceneTuning_1_1Marker.html#af46f53bb26af90064afe0a251d294706",
"structMatchStats.html#a5c32f7f8b73447b15ac4f2a399d8e3ec",
"structMatchTuning_1_1Aerial.html#a9ac166c34b4e48a8985d56f54eac982c",
"structMatchTuning_1_1Decision.html#a736d7bab6b80a374945b851c00ca25d9",
"structMatchTuning_1_1FirstTouch.html#a34fc476b8831a9bcc7a6bca4d66b2d34",
"structMatchTuning_1_1Passing.html#a4bdd96d05f067e871f4365269ba8bb0c",
"structMatchTuning_1_1Rating.html#afe59cc594ec38b45d3c1d8aba8474dbf",
"structMatchTuning_1_1ShotBlock.html#a68c2c3c478037ad27f80a0b38cd4e51e",
"structMatchTuning_1_1Substitution.html#aad4f63b366fe2965d7570c7a66036d44",
"structMigrations_1_1MigrationReport.html#a07b110a3bd36ab3f6d43b67b10316bd3",
"structNumberFormat_1_1Locale.html",
"structPlayerAgent_1_1Demands.html#a81bf2a7c4b0166d4a29262503dcacc70",
"structPlayerRig_1_1GaitBands.html#a0080fd650c46511eba9b25eb8ecb185e",
"structPossessionSnapshot.html#a485e5b4a0d1b75d0e9f5102f34632b14",
"structRenderMath_1_1Vec3.html#abf349ceea11ee71c29909d221083d9aa",
"structSaveError.html#a72ca4b9429b272a84f3f6086aa639c76",
"structSeasonReview.html#a200ea2e3ca0e4144622bd742f20e3179",
"structSideSummary.html#a74ad0f9834c5809b98b497d8c48b6d67",
"structStadium3D_1_1NetPanel.html#a72105d89d818b7a4db3a5c50b8355748",
"structSupporterFacts.html#a9739531a22b0433a50aded653f85a9b4",
"structTheme_1_1Swatch.html#ae3481bb2463707cd326f4dcf0acde8f2",
"structTransferMarketScene_1_1OfferDialog.html",
"structTransferNegotiation_1_1PlayerContext.html#afef9eccd2f73809ba5eb57bd639f3732",
"structTransferTuning_1_1Market.html#ad27050fb410869385d5695d4a86f7a38",
"structTrueView_1_1Tuning.html#a83e02c0f72c36450917c60bcd38d9144",
"structWorldEditorScene_1_1State.html#ae761265d66fa7dc76f08f256e23984df",
"structWorld_1_1Geography.html#ac670c7ca7596c99a0b130c4acfb4d726",
"structZoneRecording_1_1PlayerSpec.html#ac4ccafdaa60db69bf8021f674687ee61",
"theme_8h.html#a74972883c09e1a9e0809747303407e48",
"transfer__negotiation_8h.html#a09dbeaea699677e5a1209bc03fd1f2f0",
"widgets_8h.html#a447d65d2b3f344c9fb5a68da9a2c78bd",
"world__library_8cpp.html#a0c6bd00efbec9da35a929f75253bb616",
"youth__academy_8h.html#a39bfc9866bbf3cdf41c63e6c0dfcd061aa60852f204ed8028c1c58808b746d115"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';