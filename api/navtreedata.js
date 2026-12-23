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
      [ "Persistent player versus match slot", "md_docs_2development_2player-behavior.html#autotoc_md62", [
        [ "Habits and taught positions", "md_docs_2development_2player-behavior.html#autotoc_md63", null ]
      ] ],
      [ "Behavior between matches", "md_docs_2development_2player-behavior.html#autotoc_md64", null ],
      [ "Team phase and coordinated assignments", "md_docs_2development_2player-behavior.html#autotoc_md65", null ],
      [ "Shape, roles and duties", "md_docs_2development_2player-behavior.html#autotoc_md66", null ],
      [ "Off-ball intentions and physical movement", "md_docs_2development_2player-behavior.html#autotoc_md67", null ],
      [ "On-ball choice and execution", "md_docs_2development_2player-behavior.html#autotoc_md68", null ],
      [ "Defending, keepers and external control", "md_docs_2development_2player-behavior.html#autotoc_md69", null ],
      [ "Reproducing a suspicious decision", "md_docs_2development_2player-behavior.html#autotoc_md70", null ]
    ] ],
    [ "Possession migration close-out", "md_docs_2development_2possession-validation.html", [
      [ "Evidence and reproduction", "md_docs_2development_2possession-validation.html#autotoc_md72", null ],
      [ "Scenario coverage", "md_docs_2development_2possession-validation.html#autotoc_md73", null ],
      [ "Ownership and compatibility audit", "md_docs_2development_2possession-validation.html#autotoc_md74", null ],
      [ "Remaining acceptance and follow-ups", "md_docs_2development_2possession-validation.html#autotoc_md75", null ]
    ] ],
    [ "Possession architecture", "md_docs_2development_2possession.html", [
      [ "Storage and mutation ownership", "md_docs_2development_2possession.html#autotoc_md77", null ],
      [ "Read queries and compatibility meanings", "md_docs_2development_2possession.html#autotoc_md78", null ],
      [ "Foot-control policy", "md_docs_2development_2possession.html#autotoc_md79", [
        [ "Claim expiry", "md_docs_2development_2possession.html#autotoc_md80", null ]
      ] ],
      [ "Friendly collection and receiver preference", "md_docs_2development_2possession.html#autotoc_md81", null ],
      [ "Version selection and persistence", "md_docs_2development_2possession.html#autotoc_md82", null ],
      [ "Boundary checks and diagnostics", "md_docs_2development_2possession.html#autotoc_md83", null ]
    ] ],
    [ "Building and releasing desktop packages", "md_docs_2development_2release.html", [
      [ "Development builds for main commits", "md_docs_2development_2release.html#autotoc_md88", null ],
      [ "Cutting a release", "md_docs_2development_2release.html#autotoc_md89", null ],
      [ "What each job does", "md_docs_2development_2release.html#autotoc_md90", null ],
      [ "Package layout and runtime paths", "md_docs_2development_2release.html#autotoc_md91", [
        [ "Crash reports and save recovery", "md_docs_2development_2release.html#autotoc_md92", null ]
      ] ],
      [ "Building a package locally (Linux)", "md_docs_2development_2release.html#autotoc_md93", null ],
      [ "Known limitations", "md_docs_2development_2release.html#autotoc_md94", null ]
    ] ],
    [ "Runtime editor architecture", "md_docs_2development_2runtime-editor.html", [
      [ "Persistence", "md_docs_2development_2runtime-editor.html#autotoc_md96", null ],
      [ "Runtime replacement", "md_docs_2development_2runtime-editor.html#autotoc_md97", null ],
      [ "Preserving custom data", "md_docs_2development_2runtime-editor.html#autotoc_md98", null ],
      [ "Extending a page or feature", "md_docs_2development_2runtime-editor.html#autotoc_md99", null ],
      [ "Checks", "md_docs_2development_2runtime-editor.html#autotoc_md100", null ]
    ] ],
    [ "Sandbox activity and Tools pages", "md_docs_2development_2sandbox-activities.html", [
      [ "Validation", "md_docs_2development_2sandbox-activities.html#autotoc_md102", null ],
      [ "Matches", "md_docs_2development_2sandbox-activities.html#autotoc_md103", null ],
      [ "Running a drill", "md_docs_2development_2sandbox-activities.html#autotoc_md104", null ],
      [ "Scrollbars", "md_docs_2development_2sandbox-activities.html#autotoc_md105", null ],
      [ "True View", "md_docs_2development_2sandbox-activities.html#autotoc_md106", null ],
      [ "Technique Bench", "md_docs_2development_2sandbox-activities.html#autotoc_md107", null ],
      [ "Contact Difficulty", "md_docs_2development_2sandbox-activities.html#autotoc_md108", null ],
      [ "Live training sessions", "md_docs_2development_2sandbox-activities.html#autotoc_md109", null ],
      [ "Drill Measure", "md_docs_2development_2sandbox-activities.html#autotoc_md110", null ],
      [ "Shot Map", "md_docs_2development_2sandbox-activities.html#autotoc_md111", null ],
      [ "Embedded recordings and analysis", "md_docs_2development_2sandbox-activities.html#autotoc_md112", null ]
    ] ],
    [ "Shared Sandbox engine settings", "md_docs_2development_2sandbox-engine-settings.html", [
      [ "Validation", "md_docs_2development_2sandbox-engine-settings.html#autotoc_md114", null ]
    ] ],
    [ "Sandbox sidebar", "md_docs_2development_2sandbox-sidebar.html", null ],
    [ "Sandbox splash", "md_docs_2development_2sandbox-splash.html", [
      [ "Timing", "md_docs_2development_2sandbox-splash.html#autotoc_md117", null ],
      [ "Validation", "md_docs_2development_2sandbox-splash.html#autotoc_md118", null ]
    ] ],
    [ "Tests and tools", "md_docs_2development_2testing.html", [
      [ "Lanes, labels and shards", "md_docs_2development_2testing.html#autotoc_md120", null ],
      [ "Shared fixtures (<tt>test/support/test_worlds.h</tt>)", "md_docs_2development_2testing.html#autotoc_md121", null ],
      [ "Run one area first", "md_docs_2development_2testing.html#autotoc_md122", null ],
      [ "Balance lab", "md_docs_2development_2testing.html#autotoc_md123", null ],
      [ "Screenshots", "md_docs_2development_2testing.html#autotoc_md124", null ],
      [ "Performance benchmarks", "md_docs_2development_2testing.html#autotoc_md125", null ],
      [ "Historical calibration failures", "md_docs_2development_2testing.html#autotoc_md126", null ]
    ] ],
    [ "Website documentation rendering", "md_docs_2development_2website.html", [
      [ "Lists and code examples", "md_docs_2development_2website.html#autotoc_md128", null ],
      [ "Diagram sizing and themes", "md_docs_2development_2website.html#autotoc_md129", null ],
      [ "Rendering repair walkthrough", "md_docs_2development_2website.html#autotoc_md130", null ],
      [ "Media and publication size", "md_docs_2development_2website.html#autotoc_md131", null ]
    ] ],
    [ "Controls", "md_docs_2user_2controls.html", [
      [ "Anywhere in the game", "md_docs_2user_2controls.html#autotoc_md133", null ],
      [ "Main menu and club choice", "md_docs_2user_2controls.html#autotoc_md134", null ],
      [ "Management screens", "md_docs_2user_2controls.html#autotoc_md135", [
        [ "Back and Forward", "md_docs_2user_2controls.html#autotoc_md136", null ],
        [ "Sidebar hubs", "md_docs_2user_2controls.html#autotoc_md137", null ],
        [ "Mouse on management screens", "md_docs_2user_2controls.html#autotoc_md138", null ]
      ] ],
      [ "Match day", "md_docs_2user_2controls.html#autotoc_md139", [
        [ "Playback", "md_docs_2user_2controls.html#autotoc_md140", null ],
        [ "Substitutions board and tactics", "md_docs_2user_2controls.html#autotoc_md141", null ],
        [ "Touchline shouts", "md_docs_2user_2controls.html#autotoc_md142", null ],
        [ "3D cameras", "md_docs_2user_2controls.html#autotoc_md143", null ],
        [ "Mouse in the match view", "md_docs_2user_2controls.html#autotoc_md144", null ],
        [ "Play mode", "md_docs_2user_2controls.html#autotoc_md145", null ]
      ] ],
      [ "Where your files are", "md_docs_2user_2controls.html#autotoc_md146", null ]
    ] ],
    [ "Saves, settings and troubleshooting", "md_docs_2user_2files-and-troubleshooting.html", [
      [ "Recover a save", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md148", null ],
      [ "Report a problem", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md149", null ],
      [ "Use an isolated test career", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md150", null ],
      [ "Player12 and earlier careers", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md151", null ]
    ] ],
    [ "Getting started", "md_docs_2user_2getting-started.html", [
      [ "1. Start a career", "md_docs_2user_2getting-started.html#autotoc_md153", null ],
      [ "2. Your first day", "md_docs_2user_2getting-started.html#autotoc_md154", null ],
      [ "3. Get to know the squad", "md_docs_2user_2getting-started.html#autotoc_md155", null ],
      [ "4. Lineup and tactics", "md_docs_2user_2getting-started.html#autotoc_md156", null ],
      [ "5. Training and staff", "md_docs_2user_2getting-started.html#autotoc_md157", null ],
      [ "6. Scouting and transfers", "md_docs_2user_2getting-started.html#autotoc_md158", null ],
      [ "7. The youth academy", "md_docs_2user_2getting-started.html#autotoc_md159", null ],
      [ "8. Advancing the calendar", "md_docs_2user_2getting-started.html#autotoc_md160", null ],
      [ "9. Match day", "md_docs_2user_2getting-started.html#autotoc_md161", [
        [ "3D camera controls", "md_docs_2user_2getting-started.html#autotoc_md162", null ]
      ] ],
      [ "10. Beyond the first season", "md_docs_2user_2getting-started.html#autotoc_md163", null ],
      [ "Tips", "md_docs_2user_2getting-started.html#autotoc_md164", null ]
    ] ],
    [ "In-game editor", "md_docs_2user_2in-game-editor.html", null ],
    [ "Install and run", "md_docs_2user_2installation.html", [
      [ "Download and play", "md_docs_2user_2installation.html#autotoc_md167", null ],
      [ "Build from source", "md_docs_2user_2installation.html#autotoc_md168", [
        [ "Linux", "md_docs_2user_2installation.html#autotoc_md169", null ],
        [ "macOS", "md_docs_2user_2installation.html#autotoc_md170", null ],
        [ "Windows", "md_docs_2user_2installation.html#autotoc_md171", null ],
        [ "Other build options", "md_docs_2user_2installation.html#autotoc_md172", null ]
      ] ],
      [ "Running", "md_docs_2user_2installation.html#autotoc_md173", null ]
    ] ],
    [ "Worlds: play, build and share", "md_docs_2user_2world-editor.html", [
      [ "Start a career in another world", "md_docs_2user_2world-editor.html#autotoc_md175", null ],
      [ "Build a world", "md_docs_2user_2world-editor.html#autotoc_md176", null ],
      [ "Problems", "md_docs_2user_2world-editor.html#autotoc_md177", null ],
      [ "Combine worlds", "md_docs_2user_2world-editor.html#autotoc_md178", null ],
      [ "Save and share", "md_docs_2user_2world-editor.html#autotoc_md179", null ]
    ] ],
    [ "Feature tour", "md_docs_2project_2features.html", [
      [ "Screenshots", "md_docs_2project_2features.html#autotoc_md181", null ]
    ] ],
    [ "Roadmap", "md_docs_2project_2roadmap.html", [
      [ "Start from what already works", "md_docs_2project_2roadmap.html#autotoc_md183", null ],
      [ "First priority: make existing decisions easier", "md_docs_2project_2roadmap.html#autotoc_md184", null ],
      [ "Release confidence and football quality", "md_docs_2project_2roadmap.html#autotoc_md185", null ],
      [ "In-game editing: safe changes before arbitrary worlds", "md_docs_2project_2roadmap.html#autotoc_md186", [
        [ "1. Edit supported data for a new career", "md_docs_2project_2roadmap.html#autotoc_md187", null ],
        [ "2. Make creations shareable and recoverable", "md_docs_2project_2roadmap.html#autotoc_md188", null ],
        [ "3. Separate countries from today's league-pyramid convention", "md_docs_2project_2roadmap.html#autotoc_md189", null ],
        [ "4. Expose competition rules, then expand supported formats", "md_docs_2project_2roadmap.html#autotoc_md190", null ]
      ] ],
      [ "Friendlies, invitations and summer competitions", "md_docs_2project_2roadmap.html#autotoc_md191", null ],
      [ "Community building: people and ownership", "md_docs_2project_2roadmap.html#autotoc_md192", null ],
      [ "Turn the roadmap into a contribution", "md_docs_2project_2roadmap.html#autotoc_md193", null ]
    ] ],
    [ "Add yourself as a player", "md_docs_2contributing_2player-cameo.html", [
      [ "1. Add the player in the World editor", "md_docs_2contributing_2player-cameo.html#autotoc_md195", null ],
      [ "2. Or add one line by hand", "md_docs_2contributing_2player-cameo.html#autotoc_md196", null ],
      [ "3. Check it in a new career", "md_docs_2contributing_2player-cameo.html#autotoc_md197", null ],
      [ "4. Include it in your contribution", "md_docs_2contributing_2player-cameo.html#autotoc_md198", null ]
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
"classAudio_1_1CrowdBed.html#a592476989ede2580e82596db47ec1db5",
"classAwardSystem.html#a8d48ad27cee82b170990de5a40208c9f",
"classCalendar.html#a40276008c6e09e0c35c3a0d5d66d8c5c",
"classContinentalCompetitions.html#ae78880cee4192914f04799b69f119245",
"classDrawCeremonyDialog.html#aa1c101a320b95fc8b1873e0632432aee",
"classFileDialog.html#a43b18e7f6756c0c57fde047f9ef5f34e",
"classGame.html#acf6fb0042bd90d27f09818bd99ee5c61",
"classGameController.html#a748f856a8deee1ceb6be8387d01f55f8",
"classGameController.html#afa4bbd91c41b4a896344c73af0978059",
"classGameXgTable.html",
"classInteractionSystem.html#aa2f310470d7966169d09965510ba80ed",
"classMainGameScene.html#a368b36303d5a03e8a2e19740405794f9",
"classManagerCareer.html#abab0fb284a346b9f6bdd8bd2e0c6869c",
"classMatchAudio.html#aff063e8e3b1ac3de271de3c5909609f6",
"classMatchEngine.html#a2aacdb8bfcc5fa0e17f18dc6b0d96d0a",
"classMatchEngine.html#a60922729ede5ff924f042a65a2cb8037",
"classMatchEngine.html#a9217a3c23e7337081b9458ff7b520e53",
"classMatchEngine.html#ad5cf7e3ad5af0d2d84e96fb63fd9a2de",
"classMatchPlayController.html#a6161bfb50523f9d2edd3e42da449d262",
"classMatchScene.html#a252b30e70519e3ff10f7a37fd66180ad",
"classMatchTrueView.html#ae5fa50682c1a26d4905f5f19e1815d91",
"classNewsScene.html#ae6f31cf1cbaf48d4703779268cd3583c",
"classPlayerProfileScene.html#ad59e1056640d85b59d2500c8ede045a6",
"classRosterScene.html#a2affa9fe6e3f6d5410196c8b8b2e3bc5",
"classScopedRenderScale.html#af08c3f17fc2c91bffa6a32d36bbd7731",
"classSeasonArchive.html#a186d7f1d0b2b398dd5fed5d639c74c37",
"classSmallSidedGameDrill.html#a79528e5e3a2a4235b94edf8726711d96",
"classStoryEngine.html#a2a7f9b712b8a23aeff0f8452619b3fe3",
"classTechniqueBenchScene.html#a0cfd6d224f0f469440d521d8f244d9e8",
"classTransferMarket.html#a265550f556597fa6f38e826701f6a080",
"classTransferRepository.html#a85480fcab76d811fb0b7093e3b41b349",
"classWorldSimulation.html#a3ac4ad92559421fee26e6712b147122b",
"classXgMapScene.html#afc4fd0b09637d22ca17da6fce2507fd0",
"club__economy_8h_source.html",
"editor__fields_8h_source.html",
"globals_e.html",
"inbox_8h.html#aefbfe5315c710b2b30ed3cd277a43c2b",
"interactions_8h.html#a8c2335c34c01fca4cac1c2643e524149",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da87a47565be4714701a8bc2354cbaea36",
"manager__career_8h.html#a3c49ebb8fea620a3c3ddecada918e054a2d13df6f8b5e4c5af9f87e0dc39df69d",
"match__body__aardvark__members_8h.html#ab6d7ecd046e87560ca2d9659bd98411a",
"match__brain__binturong__members_8h.html#a140a06e4fc6aa28f401869630a74346c",
"match__brain__capybara__members_8h.html#aff971c6cd35f1e1e4bb7568e1d921eea",
"match__engine_8h.html#a3a95e590e865b6b96f47bd736b5dd2feaed8e8497a6a4c2315790d3d56b7c5065",
"match__first__touch__knobs_8h.html#a1cbcef95209a1d93d71493b72d7d421ca6869d641606d8743a13d280557897e6d",
"match__out__of__play__binturong__members_8h.html#a8e095f76842ad2d4633a9a41c2307ee5",
"match__possession__control_8h.html#a69ac9dc2834f772712f637e53e3e2000",
"match__sandbox__drill_8h.html#a9f83a1458fec822c78dcf6a8a28c511f",
"match__sandbox__training__scene_8cpp.html",
"match__state_8h_source.html",
"md_docs_2project_2roadmap.html#autotoc_md186",
"namespaceBoardRequestModel.html#a9219143cbd1eb1270da927281c911e7c",
"namespaceDerivedStats.html#ab75ca1a04c2674ae33121f652d0d2566",
"namespaceInternational.html#a0aa1208292429b450cecf3d453b113eba1bffe83319aa33c19c944e23aae9e4ce",
"namespaceMatchEngineInternal.html#a320d5e6b5e55e9375b643cca86978573",
"namespacePlayerFace.html",
"namespaceSandboxPageUI.html#aa4a351872fb0f9e54a30f33441dc2861",
"namespaceStaffModel.html#a7c99b3dfafa6bd745e82c49ffcf36842",
"namespaceTransferNegotiation.html",
"namespaceWorld.html#a263d5d3f76d6868c4964786fefd63221a0b2260462d62bfac13c5f5c7a5b0b8f2",
"namespacemembers_k.html",
"number__format_8h.html#a6aec65679756b0792d787cea94ed425c",
"player__repository_8cpp.html",
"scout__expertise_8h.html#a063005e1d2934925bedea0ac7fa84ec6a4a381af0acb73586922151afb3aec82f",
"squad__planner_8cpp.html",
"standings__race_8h.html#ac2bda5e5da85f073617beff752d3f1f5",
"structAwardClubTally.html#ad86e389f148e01dc34f89b2408a43717",
"structBrainFlowScene_1_1ExampleSettings.html#a42f640dafd522ef12d4d28ca3bdb36d1",
"structBuyerNegotiation_1_1BuyerContext.html#accf2514ab6f252cf16210aced73d9ebc",
"structCompetitionView_1_1StandingRow.html#ac20d82507c25cd8fcd918aeb18eb6607",
"structContactViewScene_1_1Inputs.html#af22c003e9800fd9d14ae16056e09a38e",
"structDerivedStatInfo.html#a80e3f80ab642bfb7850027fd6fbcaa2b",
"structFriendlySlot.html#aa3de95697e7b5662b6749833226c803c",
"structGameController_1_1YouthPlayerView.html#ac961635ce40b002be616074f92453d78",
"structInboxDilemmaCard_1_1EffectLine.html#abbbd4a7ed9a4f0feefddde720afb3b64",
"structInternational_1_1Fixture.html#a81b678eeca3428fb44b987ea4a82a2a6",
"structLab_1_1MatchJob.html#a8c8164bf9fb91b09b463c6ed89dfd1aa",
"structLab_1_1MatchSample.html#a7346936b4f036e781686c100392b620f",
"structLab_1_1MatchSample.html#add4440efdc2864c5d1f535bb8ead6159",
"structLab_1_1TextTable.html#ae698ba9edd0cd0d141c13ae8f8bbb52c",
"structManagerContract.html",
"structMatchBall.html#a49b1eefed4e0e909f36aea277962b404",
"structMatchEngine_1_1BallAction.html#afec6fc54d4ae18b1eb1eadf599b1bb66",
"structMatchEngine_1_1PendingStrike.html#a4df79974c50aead3128c37882afb0c8c",
"structMatchInsightsView_1_1ShotMark.html#af992e4327b50c5b1a356e9a9fdd94a5f",
"structMatchRecording.html#a918d645803ce2a629fa8cb80578c981d",
"structMatchRender3DTuning_1_1Crowd.html#a7caa324eb12aaa0e577fe1186dc7b558",
"structMatchRender3DTuning_1_1Markings.html#ad7e015ad59eb8126c71cc280b68bb91e",
"structMatchRender3DTuning_1_1TouchlineFigure.html#a1f21a47099643b1b987be24ecd37aa0b",
"structMatchRenderer2D_1_1State.html#af20562aa19c07e4ea3db6511157b2a7f",
"structMatchRules_1_1TackleContext.html#a14c786376a33cb61ad2e67c50d642df2",
"structMatchSimulationResult.html#ae61c0803afb93d758fafd43532db54c7",
"structMatchStats.html#aedf3a143f752b2d5e7ccbd10cf87b09f",
"structMatchTuning_1_1Control.html#a04d3fdc99d9fbd56b2b39cc514604b50",
"structMatchTuning_1_1Dribble.html#a482610443e367f8bba8deadbc244103f",
"structMatchTuning_1_1KeeperHands.html#ab334f9303bffb33c8a42fdf9906592c6",
"structMatchTuning_1_1Player.html#a189c008af49d41f94a7f8230a9604ff3",
"structMatchTuning_1_1Shape.html#acf24b3cc233e6bed3e432fb7c47349b3",
"structMatchTuning_1_1Strike_1_1Profile.html",
"structMedicalInjuryRow.html#abfa332fc8fef2663d04d141a5f0097a0",
"structNegotiation.html#a55c0d2f0be2e8800147d050d9383fb27",
"structPitchKit_1_1Cone.html#aa255f4974ea4d8199628d3fa884800c5",
"structPlayerMatchStats.html#a117fb9939bef10d5d273f1fecec47b74",
"structPlayerTalkDialog_1_1PromiseLine.html#a6ac3fd7084fcb9d188a502d3ea299534",
"structProjectRequestContext.html#a48fedf8c5b61021145d8dfd8a0b37bb7",
"structReservesScene_1_1PendingAction.html#a2797199235551caff44af755b37fd60aac2e26e257fdbb435b39cc022429b95b5",
"structSaveMetadata.html#ac949a8228979105a472044269b23d51b",
"structSeasonReview.html#aa08afb32ded62a39d29018b259f08a69",
"structSideSummary.html#ac3f48d5c7cfaef52fd7cde35075f23c8",
"structStadium3D_1_1GroundPolygon.html",
"structStoryChoice.html#a180cf2b3383b858f184dd4c6e393d979",
"structTechniqueTuning.html",
"structTransferMarketSceneTuning_1_1Filters.html#a75a666b83a845a80feba817fa05ffbf9",
"structTransferNegotiation_1_1ContractResponse.html#ab60dcde94c248b42c50851f39797a459",
"structTransferTuning_1_1Contract.html#aa3256b3848846e02b0d952554d3ec76f",
"structTrueView_1_1Entry.html#a2fec893e5d740a0d95a3ec42e478509a",
"structWorldEditorScene_1_1State.html#a6314678ba1bc20e4488399daa3d377dd",
"structWorld_1_1CombineResult.html",
"structYouthScene_1_1PendingAction.html#aca0bfde5f2158b8e39ac009dfec0a4eea7f10b7b76869bf2e029b6ce4632e1323",
"tactics_8h.html#ad1183ccd3091b71fb8c653631ad21023aa350bfb4f38512cf049c398edad9d140",
"training_8h.html#ad959649b78e0b24561170e083999dd7fa4905ac9d6a22bdfc1ae096094ce6248d",
"types_8h.html#ae1e198be4ce1cfce8be42795524c8900a5c6dc3d436504b7a65191cafe28212ee",
"world__editor__scene_8cpp.html#a67f740adf0d384831bd3cc9c80efff53",
"world__tuning_8h.html#a4956902b9ba2aae9310c1dcc8fa643b0"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';