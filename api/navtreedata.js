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
      [ "Presets", "md_docs_2development_2builds.html#autotoc_md36", null ],
      [ "clang-tidy", "md_docs_2development_2builds.html#autotoc_md37", null ],
      [ "Dependency updates", "md_docs_2development_2builds.html#autotoc_md38", null ]
    ] ],
    [ "Design notes recovered from Spec Kitty", "md_docs_2development_2design-notes.html", [
      [ "Source provenance", "md_docs_2development_2design-notes.html#autotoc_md40", null ],
      [ "Rationale that still applies", "md_docs_2development_2design-notes.html#autotoc_md41", null ],
      [ "Planned contracts versus current implementation", "md_docs_2development_2design-notes.html#autotoc_md42", null ],
      [ "This documentation and extension pass", "md_docs_2development_2design-notes.html#autotoc_md43", null ]
    ] ],
    [ "Extending and modding", "md_docs_2development_2extending-and-modding.html", [
      [ "Edit data without rebuilding", "md_docs_2development_2extending-and-modding.html#autotoc_md45", null ],
      [ "Per-match settings for C++ tools", "md_docs_2development_2extending-and-modding.html#autotoc_md46", null ],
      [ "Choose the smallest behavior extension", "md_docs_2development_2extending-and-modding.html#autotoc_md47", null ],
      [ "Validate a behavior change", "md_docs_2development_2extending-and-modding.html#autotoc_md48", null ]
    ] ],
    [ "Match engine: implementation and rationale", "md_docs_2development_2match-engine.html", [
      [ "Ownership and data flow", "md_docs_2development_2match-engine.html#autotoc_md50", null ],
      [ "Coordinates and clocks", "md_docs_2development_2match-engine.html#autotoc_md51", null ],
      [ "One authoritative simulation step", "md_docs_2development_2match-engine.html#autotoc_md52", [
        [ "Round the pitch", "md_docs_2development_2match-engine.html#autotoc_md53", null ],
        [ "Training pitches", "md_docs_2development_2match-engine.html#autotoc_md54", null ],
        [ "Training sessions", "md_docs_2development_2match-engine.html#autotoc_md55", null ]
      ] ],
      [ "Choosing an advance API", "md_docs_2development_2match-engine.html#autotoc_md56", null ],
      [ "Ball flight, contacts and rules", "md_docs_2development_2match-engine.html#autotoc_md57", [
        [ "Calibrating finishing without changing keeper reach", "md_docs_2development_2match-engine.html#autotoc_md58", null ]
      ] ],
      [ "Determinism, replay and observation", "md_docs_2development_2match-engine.html#autotoc_md59", null ],
      [ "Implementation map and checks", "md_docs_2development_2match-engine.html#autotoc_md60", null ]
    ] ],
    [ "Player behavior: from attributes to actions", "md_docs_2development_2player-behavior.html", [
      [ "Persistent player versus match slot", "md_docs_2development_2player-behavior.html#autotoc_md62", null ],
      [ "Behavior between matches", "md_docs_2development_2player-behavior.html#autotoc_md63", null ],
      [ "Team phase and coordinated assignments", "md_docs_2development_2player-behavior.html#autotoc_md64", null ],
      [ "Shape, roles and duties", "md_docs_2development_2player-behavior.html#autotoc_md65", null ],
      [ "Off-ball intentions and physical movement", "md_docs_2development_2player-behavior.html#autotoc_md66", null ],
      [ "On-ball choice and execution", "md_docs_2development_2player-behavior.html#autotoc_md67", null ],
      [ "Defending, keepers and external control", "md_docs_2development_2player-behavior.html#autotoc_md68", null ],
      [ "Reproducing a suspicious decision", "md_docs_2development_2player-behavior.html#autotoc_md69", null ]
    ] ],
    [ "Possession migration close-out", "md_docs_2development_2possession-validation.html", [
      [ "Evidence and reproduction", "md_docs_2development_2possession-validation.html#autotoc_md71", null ],
      [ "Scenario coverage", "md_docs_2development_2possession-validation.html#autotoc_md72", null ],
      [ "Ownership and compatibility audit", "md_docs_2development_2possession-validation.html#autotoc_md73", null ],
      [ "Remaining acceptance and follow-ups", "md_docs_2development_2possession-validation.html#autotoc_md74", null ]
    ] ],
    [ "Possession architecture", "md_docs_2development_2possession.html", [
      [ "Storage and mutation ownership", "md_docs_2development_2possession.html#autotoc_md76", null ],
      [ "Read queries and compatibility meanings", "md_docs_2development_2possession.html#autotoc_md77", null ],
      [ "Foot-control policy", "md_docs_2development_2possession.html#autotoc_md78", [
        [ "Claim expiry", "md_docs_2development_2possession.html#autotoc_md79", null ]
      ] ],
      [ "Friendly collection and receiver preference", "md_docs_2development_2possession.html#autotoc_md80", null ],
      [ "Version selection and persistence", "md_docs_2development_2possession.html#autotoc_md81", null ],
      [ "Boundary checks and diagnostics", "md_docs_2development_2possession.html#autotoc_md82", null ]
    ] ],
    [ "Building and releasing desktop packages", "md_docs_2development_2release.html", [
      [ "Development builds for main commits", "md_docs_2development_2release.html#autotoc_md87", null ],
      [ "Cutting a release", "md_docs_2development_2release.html#autotoc_md88", null ],
      [ "What each job does", "md_docs_2development_2release.html#autotoc_md89", null ],
      [ "Package layout and runtime paths", "md_docs_2development_2release.html#autotoc_md90", [
        [ "Crash reports and save recovery", "md_docs_2development_2release.html#autotoc_md91", null ]
      ] ],
      [ "Building a package locally (Linux)", "md_docs_2development_2release.html#autotoc_md92", null ],
      [ "Known limitations", "md_docs_2development_2release.html#autotoc_md93", null ]
    ] ],
    [ "Runtime editor architecture", "md_docs_2development_2runtime-editor.html", [
      [ "Persistence", "md_docs_2development_2runtime-editor.html#autotoc_md95", null ],
      [ "Runtime replacement", "md_docs_2development_2runtime-editor.html#autotoc_md96", null ],
      [ "Preserving custom data", "md_docs_2development_2runtime-editor.html#autotoc_md97", null ],
      [ "Extending a page or feature", "md_docs_2development_2runtime-editor.html#autotoc_md98", null ],
      [ "Checks", "md_docs_2development_2runtime-editor.html#autotoc_md99", null ]
    ] ],
    [ "Sandbox activity and Tools pages", "md_docs_2development_2sandbox-activities.html", [
      [ "Validation", "md_docs_2development_2sandbox-activities.html#autotoc_md101", null ],
      [ "Matches", "md_docs_2development_2sandbox-activities.html#autotoc_md102", null ],
      [ "Running a drill", "md_docs_2development_2sandbox-activities.html#autotoc_md103", null ],
      [ "Scrollbars", "md_docs_2development_2sandbox-activities.html#autotoc_md104", null ],
      [ "True View", "md_docs_2development_2sandbox-activities.html#autotoc_md105", null ],
      [ "Technique Bench", "md_docs_2development_2sandbox-activities.html#autotoc_md106", null ],
      [ "Contact Difficulty", "md_docs_2development_2sandbox-activities.html#autotoc_md107", null ],
      [ "Live training sessions", "md_docs_2development_2sandbox-activities.html#autotoc_md108", null ],
      [ "Drill Measure", "md_docs_2development_2sandbox-activities.html#autotoc_md109", null ],
      [ "Shot Map", "md_docs_2development_2sandbox-activities.html#autotoc_md110", null ],
      [ "Embedded recordings and analysis", "md_docs_2development_2sandbox-activities.html#autotoc_md111", null ]
    ] ],
    [ "Shared Sandbox engine settings", "md_docs_2development_2sandbox-engine-settings.html", [
      [ "Validation", "md_docs_2development_2sandbox-engine-settings.html#autotoc_md113", null ]
    ] ],
    [ "Sandbox sidebar", "md_docs_2development_2sandbox-sidebar.html", null ],
    [ "Sandbox splash", "md_docs_2development_2sandbox-splash.html", [
      [ "Timing", "md_docs_2development_2sandbox-splash.html#autotoc_md116", null ],
      [ "Validation", "md_docs_2development_2sandbox-splash.html#autotoc_md117", null ]
    ] ],
    [ "Tests and tools", "md_docs_2development_2testing.html", [
      [ "Lanes, labels and shards", "md_docs_2development_2testing.html#autotoc_md119", null ],
      [ "Shared fixtures (<tt>test/support/test_worlds.h</tt>)", "md_docs_2development_2testing.html#autotoc_md120", null ],
      [ "Run one area first", "md_docs_2development_2testing.html#autotoc_md121", null ],
      [ "Balance lab", "md_docs_2development_2testing.html#autotoc_md122", null ],
      [ "Screenshots", "md_docs_2development_2testing.html#autotoc_md123", null ],
      [ "Performance benchmarks", "md_docs_2development_2testing.html#autotoc_md124", null ],
      [ "Historical calibration failures", "md_docs_2development_2testing.html#autotoc_md125", null ]
    ] ],
    [ "Website documentation rendering", "md_docs_2development_2website.html", [
      [ "Lists and code examples", "md_docs_2development_2website.html#autotoc_md127", null ],
      [ "Diagram sizing and themes", "md_docs_2development_2website.html#autotoc_md128", null ],
      [ "Rendering repair walkthrough", "md_docs_2development_2website.html#autotoc_md129", null ],
      [ "Media and publication size", "md_docs_2development_2website.html#autotoc_md130", null ]
    ] ],
    [ "Controls", "md_docs_2user_2controls.html", [
      [ "Anywhere in the game", "md_docs_2user_2controls.html#autotoc_md132", null ],
      [ "Main menu and club choice", "md_docs_2user_2controls.html#autotoc_md133", null ],
      [ "Management screens", "md_docs_2user_2controls.html#autotoc_md134", [
        [ "Back and Forward", "md_docs_2user_2controls.html#autotoc_md135", null ],
        [ "Sidebar hubs", "md_docs_2user_2controls.html#autotoc_md136", null ],
        [ "Mouse on management screens", "md_docs_2user_2controls.html#autotoc_md137", null ]
      ] ],
      [ "Match day", "md_docs_2user_2controls.html#autotoc_md138", [
        [ "Playback", "md_docs_2user_2controls.html#autotoc_md139", null ],
        [ "Substitutions board and tactics", "md_docs_2user_2controls.html#autotoc_md140", null ],
        [ "Touchline shouts", "md_docs_2user_2controls.html#autotoc_md141", null ],
        [ "3D cameras", "md_docs_2user_2controls.html#autotoc_md142", null ],
        [ "Mouse in the match view", "md_docs_2user_2controls.html#autotoc_md143", null ],
        [ "Play mode", "md_docs_2user_2controls.html#autotoc_md144", null ]
      ] ],
      [ "Where your files are", "md_docs_2user_2controls.html#autotoc_md145", null ]
    ] ],
    [ "Saves, settings and troubleshooting", "md_docs_2user_2files-and-troubleshooting.html", [
      [ "Recover a save", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md147", null ],
      [ "Report a problem", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md148", null ],
      [ "Use an isolated test career", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md149", null ],
      [ "Player12 and earlier careers", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md150", null ]
    ] ],
    [ "Getting started", "md_docs_2user_2getting-started.html", [
      [ "1. Start a career", "md_docs_2user_2getting-started.html#autotoc_md152", null ],
      [ "2. Your first day", "md_docs_2user_2getting-started.html#autotoc_md153", null ],
      [ "3. Get to know the squad", "md_docs_2user_2getting-started.html#autotoc_md154", null ],
      [ "4. Lineup and tactics", "md_docs_2user_2getting-started.html#autotoc_md155", null ],
      [ "5. Training and staff", "md_docs_2user_2getting-started.html#autotoc_md156", null ],
      [ "6. Scouting and transfers", "md_docs_2user_2getting-started.html#autotoc_md157", null ],
      [ "7. The youth academy", "md_docs_2user_2getting-started.html#autotoc_md158", null ],
      [ "8. Advancing the calendar", "md_docs_2user_2getting-started.html#autotoc_md159", null ],
      [ "9. Match day", "md_docs_2user_2getting-started.html#autotoc_md160", [
        [ "3D camera controls", "md_docs_2user_2getting-started.html#autotoc_md161", null ]
      ] ],
      [ "10. Beyond the first season", "md_docs_2user_2getting-started.html#autotoc_md162", null ],
      [ "Tips", "md_docs_2user_2getting-started.html#autotoc_md163", null ]
    ] ],
    [ "In-game editor", "md_docs_2user_2in-game-editor.html", null ],
    [ "Install and run", "md_docs_2user_2installation.html", [
      [ "Download and play", "md_docs_2user_2installation.html#autotoc_md166", null ],
      [ "Build from source", "md_docs_2user_2installation.html#autotoc_md167", [
        [ "Linux", "md_docs_2user_2installation.html#autotoc_md168", null ],
        [ "macOS", "md_docs_2user_2installation.html#autotoc_md169", null ],
        [ "Windows", "md_docs_2user_2installation.html#autotoc_md170", null ],
        [ "Other build options", "md_docs_2user_2installation.html#autotoc_md171", null ]
      ] ],
      [ "Running", "md_docs_2user_2installation.html#autotoc_md172", null ]
    ] ],
    [ "Worlds: play, build and share", "md_docs_2user_2world-editor.html", [
      [ "Start a career in another world", "md_docs_2user_2world-editor.html#autotoc_md174", null ],
      [ "Build a world", "md_docs_2user_2world-editor.html#autotoc_md175", null ],
      [ "Problems", "md_docs_2user_2world-editor.html#autotoc_md176", null ],
      [ "Combine worlds", "md_docs_2user_2world-editor.html#autotoc_md177", null ],
      [ "Save and share", "md_docs_2user_2world-editor.html#autotoc_md178", null ]
    ] ],
    [ "Feature tour", "md_docs_2project_2features.html", [
      [ "Screenshots", "md_docs_2project_2features.html#autotoc_md180", null ]
    ] ],
    [ "Roadmap", "md_docs_2project_2roadmap.html", [
      [ "Start from what already works", "md_docs_2project_2roadmap.html#autotoc_md182", null ],
      [ "First priority: make existing decisions easier", "md_docs_2project_2roadmap.html#autotoc_md183", null ],
      [ "Release confidence and football quality", "md_docs_2project_2roadmap.html#autotoc_md184", null ],
      [ "In-game editing: safe changes before arbitrary worlds", "md_docs_2project_2roadmap.html#autotoc_md185", [
        [ "1. Edit supported data for a new career", "md_docs_2project_2roadmap.html#autotoc_md186", null ],
        [ "2. Make creations shareable and recoverable", "md_docs_2project_2roadmap.html#autotoc_md187", null ],
        [ "3. Separate countries from today's league-pyramid convention", "md_docs_2project_2roadmap.html#autotoc_md188", null ],
        [ "4. Expose competition rules, then expand supported formats", "md_docs_2project_2roadmap.html#autotoc_md189", null ]
      ] ],
      [ "Friendlies, invitations and summer competitions", "md_docs_2project_2roadmap.html#autotoc_md190", null ],
      [ "Community building: people and ownership", "md_docs_2project_2roadmap.html#autotoc_md191", null ],
      [ "Turn the roadmap into a contribution", "md_docs_2project_2roadmap.html#autotoc_md192", null ]
    ] ],
    [ "Add yourself as a player", "md_docs_2contributing_2player-cameo.html", [
      [ "1. Add the player in the World editor", "md_docs_2contributing_2player-cameo.html#autotoc_md194", null ],
      [ "2. Or add one line by hand", "md_docs_2contributing_2player-cameo.html#autotoc_md195", null ],
      [ "3. Check it in a new career", "md_docs_2contributing_2player-cameo.html#autotoc_md196", null ],
      [ "4. Include it in your contribution", "md_docs_2contributing_2player-cameo.html#autotoc_md197", null ]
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
"classDelegationPolicy.html#a9c7a5cdd9306c10ad3d1dd9a54f45aab",
"classDropdown.html#ad351ff7dece6554a9a169bf79332a625",
"classGame.html#a3fbd9b84e4d3699eb60020c56edef6bd",
"classGameController.html#a69f3fd6ab54064d2c7d2fb12530a124a",
"classGameController.html#af97ad62e516d401fc0b7d168208a28d0",
"classGameXgSweep.html#af1a8dc6fbcde00b3fe48ebbfdd630392",
"classInteractionSystem.html#ac58c25da2a1a26e3412d9a11c650c1e1",
"classMainGameScene.html#a79fce57c9513cfa239d9680566972a76",
"classManagerScene.html#a4808306b9e194d0f999055389dea063f",
"classMatchEngine.html#a0328ee9a7e4c12cf444ba5ce80190f01",
"classMatchEngine.html#a3be77d5e87bbf2f98adb6a6e948e0c29",
"classMatchEngine.html#a7162e1fad98522bbb2d54c3522332244",
"classMatchEngine.html#aa57145878b28a70a51512cba92a20a6a",
"classMatchEngine.html#aeb036041f3f2053f81eff39069504cce",
"classMatchReportScene.html#a093dec5da14aff18f2b0fbaca92377b1",
"classMatchScene.html#aafc4c64ab6d6608f28fc8bb86054b38d",
"classMigrations_1_1FutureVersionError.html#a0f498a5a2fd53c157876f51af9985ee0",
"classOppositionScene.html#a0e45c744b4dd16addc86cb1ece2a751f",
"classPreseasonScene.html#aca86aa367808cd1ba7952a4fa02d99a0",
"classRuntimeEditor_1_1Payloads.html#a37f28e73c8901b43cd8c9b491fc337ac",
"classScoutingScene.html#ae98b707459eb38c2a1dfd30a4e300f59a07c80e2a355d91402a00d82b1fa13855",
"classSettingsScene.html#aa81b72a3bdf4b16491fa54343e11c028",
"classStandingsScene.html#a4dc2b5cfbd76fb6efcd5af10e2b7109f",
"classTeamSelectionScene.html#adbe8ce0b591683e636d4b08ce11f5f8d",
"classTrainingSessionScene.html#a5ad1a8cfba13c9980b43d2290b7255d2",
"classTransferMarketScene.html#ab810edeba81ce7ebbdcf68feefea5d6c",
"classWorldRng.html#a00d365ed1fa9c395e35ae2975d1e572b",
"classXgMapScene.html#a70acf84368dc36cb36cc81f823ac3a8f",
"club__economy_8cpp.html#a473ed7affa527df11a3668a0e62c5fb2",
"dir_b2821661dc9c4fab9c79e930831eaad4.html",
"gamedate_8cpp.html",
"inbox_8h.html#a31343273402baf03a41b70c99567b786a6036d0a8b885529156168b3b69ee03cc",
"interactions_8h.html#a79a2ca2ecc5f303378fb6bec918261ada6adf97f83acf6453d4a6a4b1070f3754",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da758951cac5e62129e654698c8ca0333b",
"manager__career_8h.html#a2a3b46b07c057fc7c19a37c28d597751",
"match__body__binturong__members_8h.html#a29d52e5d60f5ed88a3a0c236106d3e07",
"match__brain__binturong__members_8h.html#aeceb6aab1f667ed0f4fb097136081b53",
"match__changes_8h.html#a5fccfef1a551b17e5109a38960208911",
"match__engine_8h.html#ab8b493e059af180eb5a1c5fb41ebc389ac11f05532feb92ef97d414c1d7bf9075",
"match__ground_8h.html#a454ef630e01677f86aacf4f0abaa1e92",
"match__player__rig_8h.html#a03d6fa85e3be60b2cfbf681db5a6ccd8ab4bece16f41bf005ca3fb5358b67b0c6",
"match__referee__aardvark__members_8h.html#a215b7be1d2c5696575acbf04f0534584",
"match__sandbox__names_8h.html#a26b2aeca953abfd6b85dce4733b92ec3",
"match__sandbox__true__view__shapes_8h.html#a90d19b418056d6387b85448955ef91e1",
"match__touchline_8cpp.html#a5928b5b9286d2d8c4b6b74e3f30f900b",
"mentoring_8cpp.html#a2d47bb3ac99c1fea296e232847421693",
"namespaceClubStature.html#a7ee9674f1287ae1ec33ff726883c01cb",
"namespaceInput_1_1Ids.html#a745d58fe42f4bde79d05cb3fbacc59d6",
"namespaceMatchChanges.html#aa0c7a8c1fad8daa8c2b7ab93d1d22c9ba3d49b5cb41d88e381beb0d887d7023a2",
"namespaceOppositionRules.html",
"namespaceSandboxJson.html#a2b24f51ed151bba6deb2bf4dd46a6809",
"namespaceStandings.html#a544773f8fa08fea086ca5dfa0175ce10",
"namespaceTransferNegotiation.html#a8a233136ebdb9390a69c1c67dfae696e",
"namespaceWorld.html#a263d5d3f76d6868c4964786fefd63221a9f7654b30f723b0da32f178f7652481e",
"namespacemembers_vars_d.html",
"onboarding_8h.html#a4c48bf29158d92c91f240c194229aab7",
"render__scale_8h_source.html",
"scouting_8h.html#aff3a7cab60ca5402167f6f06c843a384a525c60bc5b6fc463f44f887863122fa4",
"standings__race_8h.html#a90c45eee77f26baf8bd9ff4c7fcb1311a6f9dccd85b2e0786c8d522045365eb48",
"structAwardClubTally.html#abdb314f2f5dce1f634f5ea8091722af1",
"structBrainFlow_1_1OffBallRecord.html#a1ada370b13d8777d1ad0f3f48ebbd358",
"structCarrierWeightsCapybara.html#adf834126365d3ba9e827461ea28cbfe9",
"structContactOutcome.html#a57e34f7d56879e6c0c0a39645c2aad97",
"structCounterTactic.html#a447dadf442dce125721998488bd63db5",
"structDrillRun_1_1Slot.html",
"structGameController_1_1PlayerWorkload.html#a25b1a9bc5e481deb8f72904952fe59c3",
"structHeldTackleCapybara.html#ac86cbf57592019eac6b27099d38fc03f",
"structInternationalScene_1_1EntrantLine.html#af6bbd9c6499f81a19453041a656ab248",
"structLab_1_1Estimate.html#a09582492b2cd53f32461c3026309ef36",
"structLab_1_1MatchSample.html#a4be3d5ac5a6a373079b94ccbfff7d8aa",
"structLab_1_1MatchSample.html#abd32601cff19bd5f4740ceba82d6863b",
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
"structMatchSubsPanel_1_1PitchMarker.html#a824dd4055a4a1cd944e3247adfdd58cc",
"structMatchTuning_1_1Control.html#ab96f52cdfd21ed410f6f4069bb0d793b",
"structMatchTuning_1_1Dribble.html#a91d49fbc0337973ad14b4ccc9b711180",
"structMatchTuning_1_1KeeperSmother.html#ac5f8047669c72710e18f5763cf138df8",
"structMatchTuning_1_1Player.html#a67d6463a2cabd4d0670a9ce024b2c684",
"structMatchTuning_1_1Shape.html#af77ebbf91b032acff2153a9e3f7a6e7e",
"structMatchTuning_1_1Strike_1_1Profile.html#a982935c32d78aab69c4c167a378bd83e",
"structMedicalScene_1_1InjuryLine.html#a8e3514cf412d51a126bc3bf86d7dcaf8",
"structNewsItem.html#ac1d7a4ae3d053dd635fb81e2d6feb597",
"structPitchKit_1_1Layout.html#a5c060e10258a992cedf6d2ae84a1e48a",
"structPlayerMatchStats.html#a9c691e6794e361d56dd8d80efc2c5c06",
"structPlayerView_1_1PlayerRow.html#a7bfbcf31a306bfd579cd095a51d03342",
"structRecordings_1_1Replay.html#a53840af3bf5d22b9c511adcc4ffc7a5d",
"structRuntimeEditor_1_1Payloads_1_1Payload.html#ab4e34f70f0b8f30966310ad38d8d2a27",
"structScoutedPlayerRow.html#ad89252bd2ea487404860266318c7ee6d",
"structSettings.html#afb19cf4faaa5a9ae599b695163f4b1a9",
"structStadium3D_1_1CrowdClump.html#ab1ecf65c15961bca602a38e41b3653a9",
"structStandings_1_1RaceNeed.html#a0b933963e043516d9dae854dac0e0fe2",
"structTeamTalkDialog_1_1ToneRow.html",
"structTrainingScene_1_1PlayerRow.html#abccec9c65b950a819cbd01386051947c",
"structTransferNegotiation_1_1ContractDemand.html#a71c9c713de2bd2fe274c503b87b4d038",
"structTransferTuning_1_1Buyer.html#a9779712b19a352313f9574c9543e30dc",
"structTrueView_1_1Body.html#a3939da4bea2551485398e8d449681292",
"structWorldEditorScene_1_1State.html#a31549512c78d1da59c5d9c59869e333c",
"structWorldTuning_1_1Youth.html#ace1d1f1d6f7caaecf63b7b1fe5888aff",
"structYouthEstimate.html#a371aba1f4f314234b6e2bc2fce72bc70",
"tactics_8h.html#a881873cd22e18431a091f4b42dea2593a034ba5710292a2a6996139848b42183a",
"training_8h.html#a9a4e3a7d02610ffdee695682fff65a61a5159fea72bfd6543cf8ea3ec27e4d3cb",
"transfer__windows_8h.html#a38c212a2c535e79d0958b0d4f066a076",
"world__editor__conflicts_8cpp.html#a0ef7886e47fecb67ed16236f6845ef7e",
"world__simulation_8cpp.html#a67107a62dc2214104a4039738559b574"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';