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
"classGame.html#ad8a80b068401f633d916f79b9e6f1ded",
"classGameController.html#a7966c6c29d960156c1c6bda9677d18c7",
"classGameController.html#affc947bcaefdd7a2c627827daf64994b",
"classGameXgTable.html#a3a1d41f6bd2dfeba0c3fdf41d112b9ed",
"classInteractionSystem.html#ac00188b7cf2897eacf303f5195d75b91",
"classMainGameScene.html#a4eb2619943415f8232d906f1a85c6c21",
"classManagerCareer.html#ad488265f8323fbc0b8b0d243fb470332",
"classMatchCamera3D.html#a2cbe06598ad376507153d19631cdd33a",
"classMatchEngine.html#a2c4f5e939f8f270a631c799e3fe87957",
"classMatchEngine.html#a62203ac14d7b6683b6f54da3b0dcc61d",
"classMatchEngine.html#a9432e49aee8ce937b58ea40a600e24f7",
"classMatchEngine.html#ad773d33cc35434829b2b10a96b69d577",
"classMatchPlayController.html#a7de584b785855fdc8a5047ad3c270202",
"classMatchScene.html#a346f502b4b48c05dfa5852715e512ffb",
"classMedicalDesk.html#a9f32fde35b8862d212292c7e85314927",
"classOfferNegotiationDialog.html#a1ca5b7ef3db5788dc67e54ef7de84272",
"classPlayerRepository.html#a9245e15d62a8f845cb6cb8e802c8ea00",
"classRosterScene.html#a85c4364bec0f336e3f15d03b133b906e",
"classScoutingScene.html#a0b3d71a44990d64d7091a469bb2f83a2",
"classSeasonArchive.html#abfb4c76ccfed37d23be29166ed6541f0",
"classSmallSidedGameDrill.html#a9ed923129c95acd7193251c6ed08ca19",
"classStoryEngine.html#a79bf2b00ef177b5448d41a661a6b5c59",
"classTechniqueBenchScene.html#a40b5cde52d6262f6758188ca5695c771",
"classTransferMarket.html#a4717aac30ac3ef4581b12d1abee34128",
"classTrueViewScene.html#a3ef0a01ee6f37b4305569362b93475aa",
"classWorldSimulation.html#a55bc5ae25d6be66ff7d0a93b33d23a86",
"classYouthAcademy.html#a2517e21364eca244c95eecdc991b37c8",
"club__stature_8h.html#a9d3cb84dff1dcdee3c23d207c924d50e",
"face_8h_source.html",
"globals_enum_q.html",
"index.html",
"interactions_8h.html#ab866f0ddf742fef1b8c248e9e747688d",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da9b7d173b068dc4d5517bfae92d676437",
"manager__career_8h.html#a5800ef10bd1343c8f0860ddb0123461da0d61f8370cad1d412f80b84d143e1257",
"match__body__binturong_8cpp.html#a19df3b3f096e7c4509f9839890fca16d",
"match__brain__binturong__members_8h.html#a8f552e0d131899059616b2454ed21f97",
"match__brain__flow_8h_source.html",
"match__engine_8h.html#a74d48cee81fd8ff1d50e3846c8a99dd3",
"match__first__touch__knobs_8h.html#ac259e597873db43ab403f52b2208a2e1",
"match__pitch_8h_source.html",
"match__recorder_8h.html#a481d04d95a95a6747966a74fe53b4666a71233d73cc90bba8f4d5bbea0792e551",
"match__sandbox__inspector__detail_8cpp.html",
"match__sandbox__true__view__shapes_8cpp.html#ac7daade83c682d89162eee09dd5cda95",
"match__strike__knobs_8h.html#ac8f4f586c44035afce9b9c927aff2441ac82b8aeadb0235468f486e502193e354",
"medical__centre_8h.html#a63ac6cd42023ec7a6f964544e0369073",
"namespaceBuyerNegotiation.html#adcfa219ffeb419f93b6ca37c3b7c0d6aa2e3819a2f2f0730b3942c6b17f9d481e",
"namespaceGuidanceUI.html#afa689d883df097b2b9009b729b1cfc4b",
"namespaceLab.html#a7e9ed7436f0572aa8191b0c5f1472811",
"namespaceMatchRules.html#afc4bdb59c2614b6698982acc7263b2e0a3e41528f77533b82229a08b31609e7ed",
"namespacePlayerView.html#a1ad09a03892ed7588ce9368b35128111",
"namespaceScoutingUi.html",
"namespaceSupporterModel.html#a609be14f9aeb205ea081228546ee8a29",
"namespaceTransferNegotiation.html#affe89e2019e51407b16644875a25792b",
"namespaceWorld.html#a96ae327e1bce11bf377d164fd4152fa5ab2ee912b91d69b435159c7c3f6df7f5f",
"national__teams_8h.html#a173a931ae9ee5f2e7fd1050ae7eade61",
"player__agent_8cpp.html#a79e3ae4763e71dea7d38ac377ea2301e",
"queries_8h.html#a9eb5191b99123f36e7ee07068f87be85af2706bc378b7402d4410663a0d70b70c",
"scouting_8h.html#a3fc45f985c677a40868b3f169330accb",
"staff_8cpp.html#a166c536d51d9e30aff063547c22f97a7",
"strategy__scene_8h.html",
"structBenchStat.html#adbf61b023c6909397df16deba28713bc",
"structBrainFlow_1_1OffBallRecord.html#a0401cbcf42afbe4be46c51825cad01fa",
"structCarrierWeightsCapybara.html#a7ef438f40ea2e05e85a5ed33c5bdf7ad",
"structContactFactor.html#ab9faae6599f4e1c34fea729779b5b0a2",
"structContinental_1_1Prizes.html#ae3bdc50655bc6c5f738981df43fd3ade",
"structDrillMetric.html",
"structGameController_1_1DataHubView.html#af13471abd09a8e427dd4511ed4f79b99",
"structGame_1_1CupRun.html#a0007599b5bb0e149a74ddd8184f5715b",
"structInput_1_1ActionRegistry_1_1StringHash.html#af95b4e518c099738cec77558149d2675",
"structKeeperDive.html#aab47382ed461ef25997a74bb86ba565b",
"structLab_1_1MatchSample.html#a2c286edf463352f7882cd3e8343a96d4",
"structLab_1_1MatchSample.html#a9d5329975a96110b748ad2209b3ed9a8",
"structLab_1_1SeasonVitals.html#a0e1cf56d80ea5eed8ebef5bc8dff8040",
"structLoadChartDay.html",
"structManagerScene_1_1PendingAction.html#ad655c14912c96664a7069a9536535affaf3356a60b97279b946272f9696a43256",
"structMatchChanges_1_1TacticPreset.html#ab4a625c7c4ccfdcb72ebc8a77847c7ac",
"structMatchEngine_1_1FitnessLanes.html#ab67f5191d2b12ce61c836b25aed520d9",
"structMatchEngine_1_1XgBreakdown.html#a4b18eb353560b6f3c3cd464298745396",
"structMatchPlayer.html#a9b40f906836b3f986c21d7f64c341332",
"structMatchRender2DTuning_1_1Token.html#aea740395dc61ad9351ebeea6cac18f27",
"structMatchRender3DTuning_1_1Free.html#ac8eca042817a92ea2e56add61f8f95be",
"structMatchRender3DTuning_1_1Rig.html#a53c48454a2bb09c7152e68d1b01fa36a",
"structMatchRenderTouchlinePerson.html#aad67ab169e0d5ad75670bb971049f680",
"structMatchReport.html#a401fab1a0ad882ef6cb0e9bdceaa9569",
"structMatchSceneTuning_1_1Pitch.html#ac955b133f305839b6a6d498de592c96e",
"structMatchStats.html#a89dce170611a7ceb310faf826f28a87f",
"structMatchTuning_1_1Ball.html#a3d84722d22370854c67420e29e975afb",
"structMatchTuning_1_1Defending.html#a2e2a55ddcfc226fcea95d715bd0246f6",
"structMatchTuning_1_1FirstTouch.html#afe525fcfa657facc382e63a3165d024b",
"structMatchTuning_1_1Passing.html#aad89e7caba86a82e6be10711f7779aae",
"structMatchTuning_1_1SetPiece.html#a81f6b64f717bbb18bfa5b71107f01d24",
"structMatchTuning_1_1Stride.html#a67c59b52e31216ad72f8697d28b28e60",
"structMatchTuning_1_1Timing.html#ae7eef40d0584a1a602cffbacc86d721b",
"structNationalApplication.html#af24ee35a4ca98d4b6591bf7be8dde018",
"structOpponentOption.html#a9e3b7cb51143b3a3da61fe0ec08f4f0c",
"structPlayerAnalyticsRow.html#ace5bcc23ffb35c2bf6bb8937fdc98b50",
"structPlayerRig_1_1GaitBands.html#a0080fd650c46511eba9b25eb8ecb185e",
"structPossessionHistory_1_1PendingTackle.html#a5552aa83d5066b36417e923372e47d58",
"structRegistrationScene_1_1Row.html",
"structSandboxPageUI_1_1ActivityLayout.html",
"structScoutingScene_1_1ComparisonLine.html#ab6d0949ec6e829cae6af154e59abdc75",
"structShotBodyHit.html#aa5a67cbbc56148cb820d1178bcda0db5",
"structStadium3D_1_1CrowdClump.html#accdf74684f2e34bb93b2d0dcb620e7cb",
"structStandingRow.html#acc888b70efedb797171618c152a9cb1a",
"structTeamMatchStats.html#ad30f1436897a5bf70a7417afbeded586",
"structTrainingAdvice.html#a3b50cd8cf8970d190c03a51e264de73b",
"structTransferMarketScene_1_1TargetRow.html#aeaf5c681436eee90b846461107fff3af",
"structTransferRecord.html",
"structTransferTuning_1_1Valuation.html#a8d797e19710bef10ee2c88888abddde6",
"structWalkState.html#a75b9be46109ddc3125962bee65839b94",
"structWorldTuning_1_1Fitness.html#a7ea0a9f8df3246e386a00988f7df62d2",
"structWorld_1_1RemoveImpact.html",
"tactics_8h.html",
"training_8h.html#a0e16137329e84f1345fa0a10d432be61",
"transfer__negotiation_8h.html#af18c1169d0c21942a15eaa33bfcf31bf",
"world__document_8cpp.html#a4dfae0b7782505c5cf30f51de89c1bc8",
"world__runtime_8h.html#a1e75c9462e580bd995bafbfd2e9402c8"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';