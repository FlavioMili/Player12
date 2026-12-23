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
"classGameController.html#a759bfff7ab466b6333e9e4a31aed51a0",
"classGameController.html#afcaad68cf0d6412a81bc0bb492575e28",
"classGameXgTable.html#a17666100e13df8a40b786551b2c68d80",
"classInteractionSystem.html#aa923c433fd76724eb2f2b5c0f0cf765e",
"classMainGameScene.html#a3c222cfd2746d7c79ca68b03737d2f8d",
"classManagerCareer.html#abe933bddc652b9f251c536542a6c8294",
"classMatchCamera3D.html#a11d155b64b5c618556c9b01fa9e705ab",
"classMatchEngine.html#a2b4563c8959feb00a3abbcd8d7bfe37d",
"classMatchEngine.html#a60cfe04da1b0071c1c6346fe7a7344a3",
"classMatchEngine.html#a92f648ac51b278a7d29d99ae75e9211f",
"classMatchEngine.html#ad64e96824f91bcdd38520046cd09c361",
"classMatchPlayController.html#a651a3114431bac0ec7cfae0d9994087f",
"classMatchScene.html#a29cbbfaf69ec3a7d23295ed41eaf5c30",
"classMedicalDesk.html#a2e1df31939852cc5d7ff862adb493175",
"classNextStepsCard.html#aeb42479b51a3f7d368c8c2b1ac329c0e",
"classPlayerRepository.html#a062bd7268d91204bf609fe6dad6278d4",
"classRosterScene.html#a6674a31c43bd2d0d537c782ea8e355d0",
"classScoutingScene.html#a02e7ec01b81d37374534b172e7d13773",
"classSeasonArchive.html#a7f2fb1ca5750f7fec38c0ac80affc4fe",
"classSmallSidedGameDrill.html#a975af70dd080426b8031538c51d38543",
"classStoryEngine.html#a54565939f6e1271b2b58e40c2ca4c001",
"classTechniqueBenchScene.html#a2848ebaaca4c632b9fffd7ded2ccbb5e",
"classTransferMarket.html#a3cc865ae6348e86fd9a50bdc5da5c1d5",
"classTrueViewScene.html#a1245065479b6cd84ffe1c44818d63d99",
"classWorldSimulation.html#a4aa974bdc81a25a926c73aab10539f0f",
"classYouthAcademy.html#a0bfb4993fc06ab17ae9702576b2e961b",
"club__stature_8h.html#a0612c9db2081bcd8adcdf915532a26a3",
"editor__form_8h.html#ae3e1ca572c559bbd51f16a9f990c29c8",
"globals_enum_g.html",
"inbox__dilemma__card_8h.html#a5179326032dbb67ee7212c0bbe313533",
"interactions_8h.html#aa8e7a97ca6d6cad147e8a063859337ffa9435279dd9ff1eba4c8eb99146fec1ce",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da90a7c45eaffbd575ca6fb361e6d170a4",
"manager__career_8h.html#a4c72aaa98b6dec8cb28a2faf31fe6c0ea222a267cc5778206b253be35ee3ddab5",
"match__body__aardvark__members_8h.html#aed1418f59682d105060541eae2ef59a6",
"match__brain__binturong__members_8h.html#a355e3ac8eafadf577270df4d9933ce02",
"match__brain__flow_8h.html#aa8151e63c2befd1880b08f691d53d893",
"match__engine_8h.html#a3f2bffb7346b7caffae490d09ed55083a9bc5e7fe934fe08249e3aa2e0d3678ed",
"match__first__touch__knobs_8h.html#a1cbcef95209a1d93d71493b72d7d421ca9a38a2c40cb454daffc5be1e53df312e",
"match__pitch_8h.html#a4825feca22090ea81155e6698eb7a011",
"match__possession__coordination_8h.html#a77f9a274234a179e0070ea0e5b376b2b",
"match__sandbox__drill_8h.html#ac20d7fb9a10309c552b99875a597ecdf",
"match__sandbox__true__view__shapes_8cpp.html#a148e3876077787926724625411d6e7a9",
"match__strike__knobs_8h.html#a78a115c20291f5fbc01e6a8933c3a9e3aee7d251bc472e35dbdbca1fbab0a1e11",
"md_docs_2user_2controls.html#autotoc_md140",
"namespaceBoardText.html#a769abc62a99bd19b66cc173cb32cda47",
"namespaceDrillDraw.html#a07e5b81949d97d6d686c5f5efbaee5fa",
"namespaceInternational.html#a6193c753aa18195fe6c6da32fc956eaa",
"namespaceMatchEngineInternal.html#aa583c8800e8605df54f6e7583dfc25f9",
"namespacePlayerFace.html#a8d22c3a9b3cfc99c87ae290b94a448b6a8394f0347c184cf156ac5924dccb773b",
"namespaceSandboxTypography.html#a1d0370cb119f81aadf46610b13b34ad2",
"namespaceStandings.html#a6a8e7f0f4a3fa0dd1038650959481a95",
"namespaceTransferNegotiation.html#aa025c5c60896373651da65fef9455c98a8f042594a2ff6d1d038d8ea415769bf8",
"namespaceWorld.html#a263d5d3f76d6868c4964786fefd63221ae3c397262ab2b34e68417b580e7d69e8",
"namespacemembers_vars_j.html",
"onboarding_8h.html#a90ff1381c79d6b3eb3a853e22f612426a7381655f6e41ebb51d11cfe92f4ded71",
"player__view_8h.html#a1ad09a03892ed7588ce9368b35128111",
"scout__expertise_8h.html#abcc854802601d1e9a2c8f007a226a121",
"squad__planner_8h.html#ad689f0a3bf94522005e5b816b6793b04",
"stories_8cpp.html#a910a7031d1e8690ce3092f5b0110b5c9",
"structAwardRecord.html#a99ba1d7ea6efc4e16f78e82cb7818c75",
"structBrainFlow_1_1CarrierRecord.html#a3028e8393c1c759f6f2a64a2a0f55723",
"structBuyerNegotiation_1_1RejectionEffect.html#ad39bfcebded9930f5121290b89a3c2b0",
"structCompetitions_1_1CupRound.html",
"structContinentalCompetitions_1_1Season.html#a97bd18f68d3b03be205f3ba840a5f4e6",
"structDetailRecorder_1_1At.html#a9ff205c57b3ebf5b2b169057b062de95",
"structGameController_1_1AcademyOverview.html#ad87f1d13800e6bbb230825c621cb6381",
"structGameXgBand.html#a0c30acdf072932af03432286d14be1a5",
"structInboxScene_1_1Decision_1_1Option.html",
"structInternational_1_1GroupRow.html",
"structLab_1_1MatchSample.html#a06c9fa681ece4ef8b2e1c9b82bb0bbdc",
"structLab_1_1MatchSample.html#a7ed548f08e1bdad6239a2f2a6c54a5a0",
"structLab_1_1MatchSample.html#ae862f91b2f12a80e4f3915b8643645db",
"structLab_1_1TierVitals.html#ad848be1366b4ebaad21ff5fc9e041e71",
"structManagerOpponentRecord.html",
"structMatchBall.html#acaeca01dddaed484b89799e11cb85009",
"structMatchEngine_1_1CarriedPlayer.html#a9bc8240fbab93213a5212766c99c984f",
"structMatchEngine_1_1RestartLineUp.html#a114d3124f4391a9f72e16197821bd032",
"structMatchPitch.html#a9725a155f56162047ec56f5f45b83743",
"structMatchRender2DTuning_1_1Ball.html#ae7a43c8edee02979243c7671b7b27d8d",
"structMatchRender3DTuning_1_1Crowd.html#af782084caf5aab3967ef4e62c73511a2",
"structMatchRender3DTuning_1_1Play.html#aff51bf131b32512d5d8ee62094fb27e9",
"structMatchRenderBall.html#a0d17a8ac92c9ba6efad55e90d6bb39c7",
"structMatchRenderer3D_1_1State.html#a159faeb8aa52d80167d93eda8ca7b3c6",
"structMatchSandboxScene_1_1MatchClick.html#a584cb24d122732f50a4334ffe5ea5f3b",
"structMatchStats.html#a0f72441abbfd31bbf3c8bad911d562f5",
"structMatchSubsPanel_1_1PitchMarker.html#abfc25ced2f3c7e9285d5b3309d5560e7",
"structMatchTuning_1_1Control.html#acb5ec569b06d1ba0799a14f803bf8d84",
"structMatchTuning_1_1Dribble.html#a9ef0d339d2cbea8b3e84bef15b62da3d",
"structMatchTuning_1_1Load.html",
"structMatchTuning_1_1Player.html#a6b96486c00ed36957c72cd2986c2f02d",
"structMatchTuning_1_1Shape.html#afa59fa83320859c29e7f009461c49421",
"structMatchTuning_1_1Strike_1_1Profile.html#ab018976fbde3e15cb8e15de363241aba",
"structMedicalScene_1_1InjuryLine.html#ae66e686c1043a6daf3c6f81872c6ee9c",
"structNewsItem.html#ac1d7a4ae3d053dd635fb81e2d6feb597",
"structPitchKit_1_1Layout.html#a5c060e10258a992cedf6d2ae84a1e48a",
"structPlayerMatchStats.html#a8f646dfc657a2d96ab3f350fc5bd708b",
"structPlayerView_1_1AttributeGroup.html#adcddb0e026eca55db4f50d63de5cf720",
"structRecordBook_1_1SeasonTeam.html#a381ee102ca5b6c156e8659aee3b5cf20",
"structRestartReadiness.html#a58991b34be262834be7d7af3d09a7e51",
"structScoreTerm.html#ac1b57ce58b075789b68ca9c2c640c6b4",
"structSeasonReviewModel_1_1EventNames.html#a7f50f9260eef2137fc3b72ff4d4ac42a",
"structSlotInstruction.html#a7a896c8f394a6fce8fab1911f8801de2",
"structStadium3D_1_1PitchGrid.html#a9239de8f6aeec5d75e56cda77a38775f",
"structStrategySliders.html#a35c87fdf3e3b41efc46cd18607c9dd2a",
"structTheme_1_1Palette.html",
"structTransferMarketSceneTuning_1_1Tables.html#a913a244f28c271093719ac910b883ac9",
"structTransferNegotiation_1_1LoanTerms.html#a41ef1c4b59fcaedf69da201bbd513520",
"structTransferTuning_1_1Loan.html#aecbd0f4698a670be85ee01f6a22379c3",
"structTrueView_1_1Layers.html#a8d30dcc226a02543ae12435400fc39b1",
"structWorldEditorScene_1_1State.html#a9fb70f4961f0d32a29168ed1366b0f93",
"structWorld_1_1ConfederationData.html#aadc597ed869eb3e0ce463e9f93509b7a",
"structYouthScene_1_1Row.html#ab6eef716dafbd1f7b14958d4a23733e0",
"team__talk__dialog_8h_source.html",
"transfer__market_8h.html#a7a05699291aa9f682bfc408b9180ea1fa0a6ca973a1827f9fa116f976383332e4",
"widgets_8cpp.html#a2577026df7f134687995b80c01b881b6",
"world__export_8cpp.html#a517e96cf5484652de36ada294f329fc0",
"world__validate_8h.html#a263d5d3f76d6868c4964786fefd63221a24ae8fed748abc5009fd9c79fbccc0ed"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';