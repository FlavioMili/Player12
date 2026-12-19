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
"classDelegationPolicy.html#ab337dd2ab22418f28abaf9f66a8cadeb",
"classDropdown.html#ad46f75e322a0a0a3ba466a86066da1b2",
"classGame.html#a41181341ebf83a401791ed12cede84f7",
"classGameController.html#a6b6b9057bfe8f5a6bf26481714d330b3",
"classGameController.html#af97cdaa3a0a5f1337bc5b6b51985337f",
"classGameXgSweep.html#af42798d3b9e506050c3c891c182eb7e2",
"classInteractionSystem.html#ac5e090434933f4f3f2812f50abf973dd",
"classMainGameScene.html#a7e55595bc68ccbdf856bbdfd3f0634c8",
"classManagerScene.html#a52fe88d2b218275a6a8fb0deac6372a4",
"classMatchEngine.html#a0342bfa852ca0695606096b8da5d1445",
"classMatchEngine.html#a3c7a17defebded0936d206f28d8915c7",
"classMatchEngine.html#a7164c8f979533064e55ba6423327d255",
"classMatchEngine.html#aa5b63bfbad83a370c9256f971ea989bb",
"classMatchEngine.html#aeb22d012112424bfc6bd01c24afc3f67",
"classMatchReportScene.html#a0df6f6df0935fa7005afd9aad00d07d0",
"classMatchScene.html#ab207ea856116396ad80ad18c1e434aa9",
"classMigrations_1_1FutureVersionError.html#a0f498a5a2fd53c157876f51af9985ee0",
"classOppositionScene.html#a0ea943b22d134ff7e81963f57b9303d9",
"classPreseasonScene.html#ad277d02e88e8e96b973d2ec928e24889",
"classRuntimeEditor_1_1Payloads.html#a6569c6a3f2f7a9490075fb7fae559728",
"classScoutingScene.html#ae98b707459eb38c2a1dfd30a4e300f59a215ac9dcf8fff13c0993a67a0be94747",
"classSettingsScene.html#aa86f4fa16a2c5df5552998b90f840994",
"classStandingsScene.html#a4f07a83872d2d5bfb980d5baa9c0f0ce",
"classTeamSelectionScene.html#ae1b9cfe6870fa21b09c6d8e15c0cd8da",
"classTrainingSessionScene.html#a8c0e1bab318691476346d03f1dbd07cf",
"classTransferMarketScene.html#ac159073103942ffd6fb7163a8aab540c",
"classWorldRng.html#a14016bcdde028393ced8d390c77c632d",
"classXgMapScene.html#a72ed8243ee9e6f6e648288617241b087",
"club__economy_8cpp.html#a5ab128f71d7d8da1fc82faf2b1e63e54",
"dir_b5cd8e7fdc4b3f1169d06247ffeae034.html",
"global_8h.html#a386520616d21ce8efb04305ab25834be",
"inbox_8h.html#a8d457768aed878b5e0a32b47efd1f753",
"interactions_8h.html#a8c2335c34c01fca4cac1c2643e524149",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da87a47565be4714701a8bc2354cbaea36",
"manager__career_8h.html#a3c49ebb8fea620a3c3ddecada918e054afcf32928038737c4751802aeabc44d43",
"match__body__binturong__members_8h.html#a33232a5c99369498d5bcf7f31ef108d1",
"match__brain__binturong__members_8h_source.html",
"match__changes_8h.html#aa0c7a8c1fad8daa8c2b7ab93d1d22c9b",
"match__engine_8h.html#ab8e1c5d3a9a6a2005b98c5dca7823662a60cba2874369bd3790e14ea5f8a7bc58",
"match__ground_8h.html#aa575839b8d8de776182b9296b464bb58",
"match__player__rig_8h.html#a03d6fa85e3be60b2cfbf681db5a6ccd8afe92f0e834026a1c16e620212f2cc9a4",
"match__referee__binturong__members_8h.html",
"match__sandbox__names_8h_source.html",
"match__sandbox__tuning_8h.html",
"match__touchline_8h.html#a3d1b58bc17a4bdcec22b225706198a58",
"mentoring_8h.html#a091e2bf319ea6c6c4663b992bb5ce950",
"namespaceCompetitionView.html",
"namespaceInput_1_1Ids.html#a8b397083c654fc74349ac8549c31f99d",
"namespaceMatchChanges.html#aa0c7a8c1fad8daa8c2b7ab93d1d22c9bafc64ac33e8e50b107d42b5389a5ae8de",
"namespaceOppositionRules.html#aadd58f2e16d3899a417da4db6e5e25fb",
"namespaceSandboxPageUI.html#ae0ef8e6eb5f602d19a9fc6a8b6a0d7f8",
"namespaceStories.html#a27cb273d08f1b21b177b822cbeb54eff",
"namespaceTransferNegotiation.html#ac16348065bc0972cf21588fc7f36cd50a8844770da92a14498769814de17e31bb",
"namespaceWorld.html#a7d8eec755cf55e4a82ccc7bf788e604a",
"national__job_8h.html#a5a588de5a4c2e14f9cfa461da9c206b4",
"opposition__report_8h.html#a30c45877971573855b4e77d3d4eb9e49",
"runtime__editor__validation_8cpp.html#aa7b36871a10bfa589f989605012dc460",
"set__pieces__dialog_8cpp.html",
"stories_8h.html#aa6cc7037e81b77c7e5dd9920956654b4",
"structBenchRunner_1_1Job.html#a7bdb5c35483c5ae70b101c4f663cec2f",
"structBrainFlow_1_1OffBallRecord_1_1MeetPoint.html#ab6fbbab8e126fdbd43672211cd407361",
"structClubScene_1_1SupporterLine.html",
"structContactRequest.html#a67e0cf514d1c66dc7f0769d551fd4966",
"structDebugInspector_1_1PlayerTotals.html#a15310ce80f197c567f64cf0b111d2aa4",
"structFinanceSummary.html",
"structGameController_1_1YouthPlayerView.html#a37e619014959cc5b6fdf3748908be187",
"structHolidaySummary.html#ab7827cfa73795911c03f092527d914d4",
"structInternational_1_1Fixture.html#a5c887561c94773a813e9e928f72f976b",
"structLab_1_1MatchJob.html#aa668e4abca9f469c09d51e651765dcb6",
"structLab_1_1MatchSample.html#a75e14f71e250bb8146a2d4d584450aac",
"structLab_1_1MatchSample.html#ae0b1e87def3802319696d04854d73d71",
"structLab_1_1TierVitals.html#a2e494a4051ce411fe9ba70003330a14d",
"structManagerProfile.html#af41e507b0408cacc9b3b34df8efe8dd6",
"structMatchChanges_1_1PlannedSubstitution.html",
"structMatchEngine_1_1DrillTarget.html#ad84278bb69ff97622757968d9d4edeff",
"structMatchEngine_1_1ShotAim.html",
"structMatchPlayer.html#a41a37117acb7c482154d3262fb193f5b",
"structMatchRender2DTuning_1_1RefereeSignal.html#a82ad37dba25450b0f824dfb45e163a6a",
"structMatchRender3DTuning_1_1Fixtures.html",
"structMatchRender3DTuning_1_1Player.html#ade4d5b6fa30d2e1df28a82d366905511",
"structMatchRenderSnapshot.html#a0d4eede2fad5d47e7ab3d614ef7bc549",
"structMatchRenderer3D_1_1State.html#aaffe73f976fa7f79482efbfa4990a60b",
"structMatchSceneTuning_1_1Marker.html#ab8fe403b4d0e8082c6d97f65b3b2d2fb",
"structMatchStats.html#a5b44c68a3dfedbf59bc04d7ac9a6b8e6",
"structMatchTuning_1_1Aerial.html#a9a14f701dadf817ffc0ed6ec380020d8",
"structMatchTuning_1_1Decision.html#a72948bd35a20a3adf9bd0b42ea5c0b1b",
"structMatchTuning_1_1FirstTouch.html#a2afcc03667df12d86f150746e6aa731b",
"structMatchTuning_1_1Passing.html#a45f8741eb7b3a470d5c251fd0a5e4210",
"structMatchTuning_1_1Rating.html#af75ac1bba8580b15738f3f7b552764a2",
"structMatchTuning_1_1ShotBlock.html#a331a007b29fe4aed72c04611302528fc",
"structMatchTuning_1_1Substitution.html#aa44bb69e49973600f8a88ef87f6717c9",
"structMigrations_1_1MigrationReport.html#a00936a25a236ac93bec064eba60c54af",
"structNextStepsCard_1_1Row.html#afd5de1f09565ddca46d5dba33854d208",
"structPlayerAgent_1_1Demands.html#a6e0710340c1fb01b99243f4ce1c10ecf",
"structPlayerRig_1_1GaitBands.html",
"structPossessionSnapshot.html#a34bc86137086a54dc2a29a30acc1e9f3",
"structRenderMath_1_1Vec3.html#aa6af3385461623338e5cc26b459eb85e",
"structSaveError.html",
"structSeasonReview.html#a1a558f99bf9734189d308106d75e991f",
"structSideSummary.html#a585c353b71c1007722eb6028c063a597",
"structStadium3D_1_1NetPanel.html#a50a40157d329e237f08e30457ed9e0b6",
"structSupporterFacts.html",
"structTheme_1_1Swatch.html#acd1f89c00c81da8fb83ae61171bcb61c",
"structTransferMarketScene_1_1LoanRow.html#afa68f6218c638ce3da5f298918248ba6",
"structTransferNegotiation_1_1PlayerContext.html#aa7b9ee8b9f194f93a1af68e1783d3998",
"structTransferTuning_1_1Market.html#ac33ce6d91222be292b5ef0179d3ef998",
"structTrueView_1_1Tuning.html",
"structWorldEditorScene_1_1State.html#addc6fe8b48fe1b62a85a5b11d451ada1",
"structWorld_1_1Geography.html#a24b84bbab2c8c9b937b7cf55b67b09d4",
"structZoneRecording.html#af47b9c25a5714d1683bf9b7a1b3bbddd",
"theme_8h.html#a58bc334ae428f0d1202d3d5115f1d3ad",
"transfer__negotiation_8cpp.html#ae53be8f76db51ff228e14c0ab543c6ad",
"widgets_8h.html#a260c913f03e3d1bee01d5c9ae8963aaeae3d507ddaf2e3d4d357b049cdeb0fb2e",
"world__io_8h_source.html",
"youth__academy_8h.html#a2c0ab4484cddc774e853987fae5cfe0a"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';