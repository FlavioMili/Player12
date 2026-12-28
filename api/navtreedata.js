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
      [ "Fast builds", "md_docs_2development_2builds.html#autotoc_md36", null ],
      [ "Presets", "md_docs_2development_2builds.html#autotoc_md37", null ],
      [ "clang-tidy", "md_docs_2development_2builds.html#autotoc_md38", null ],
      [ "Dependency updates", "md_docs_2development_2builds.html#autotoc_md39", null ]
    ] ],
    [ "Design notes recovered from Spec Kitty", "md_docs_2development_2design-notes.html", [
      [ "Source provenance", "md_docs_2development_2design-notes.html#autotoc_md41", null ],
      [ "Rationale that still applies", "md_docs_2development_2design-notes.html#autotoc_md42", null ],
      [ "Planned contracts versus current implementation", "md_docs_2development_2design-notes.html#autotoc_md43", null ],
      [ "This documentation and extension pass", "md_docs_2development_2design-notes.html#autotoc_md44", null ]
    ] ],
    [ "Extending and modding", "md_docs_2development_2extending-and-modding.html", [
      [ "Edit data without rebuilding", "md_docs_2development_2extending-and-modding.html#autotoc_md46", null ],
      [ "Per-match settings for C++ tools", "md_docs_2development_2extending-and-modding.html#autotoc_md47", null ],
      [ "Choose the smallest behavior extension", "md_docs_2development_2extending-and-modding.html#autotoc_md48", null ],
      [ "Validate a behavior change", "md_docs_2development_2extending-and-modding.html#autotoc_md49", null ]
    ] ],
    [ "Match engine: implementation and rationale", "md_docs_2development_2match-engine.html", [
      [ "Ownership and data flow", "md_docs_2development_2match-engine.html#autotoc_md51", null ],
      [ "Coordinates and clocks", "md_docs_2development_2match-engine.html#autotoc_md52", null ],
      [ "One authoritative simulation step", "md_docs_2development_2match-engine.html#autotoc_md53", [
        [ "Round the pitch", "md_docs_2development_2match-engine.html#autotoc_md54", null ],
        [ "Training pitches", "md_docs_2development_2match-engine.html#autotoc_md55", null ],
        [ "Training sessions", "md_docs_2development_2match-engine.html#autotoc_md56", null ]
      ] ],
      [ "Choosing an advance API", "md_docs_2development_2match-engine.html#autotoc_md57", null ],
      [ "Ball flight, contacts and rules", "md_docs_2development_2match-engine.html#autotoc_md58", [
        [ "Calibrating finishing without changing keeper reach", "md_docs_2development_2match-engine.html#autotoc_md59", null ]
      ] ],
      [ "Determinism, replay and observation", "md_docs_2development_2match-engine.html#autotoc_md60", null ],
      [ "Implementation map and checks", "md_docs_2development_2match-engine.html#autotoc_md61", null ]
    ] ],
    [ "Player behavior: from attributes to actions", "md_docs_2development_2player-behavior.html", [
      [ "Persistent player versus match slot", "md_docs_2development_2player-behavior.html#autotoc_md63", [
        [ "Habits and taught positions", "md_docs_2development_2player-behavior.html#autotoc_md64", null ]
      ] ],
      [ "Behavior between matches", "md_docs_2development_2player-behavior.html#autotoc_md65", null ],
      [ "Team phase and coordinated assignments", "md_docs_2development_2player-behavior.html#autotoc_md66", null ],
      [ "Shape, roles and duties", "md_docs_2development_2player-behavior.html#autotoc_md67", null ],
      [ "Off-ball intentions and physical movement", "md_docs_2development_2player-behavior.html#autotoc_md68", null ],
      [ "On-ball choice and execution", "md_docs_2development_2player-behavior.html#autotoc_md69", null ],
      [ "Defending, keepers and external control", "md_docs_2development_2player-behavior.html#autotoc_md70", null ],
      [ "Reproducing a suspicious decision", "md_docs_2development_2player-behavior.html#autotoc_md71", null ]
    ] ],
    [ "Possession migration close-out", "md_docs_2development_2possession-validation.html", [
      [ "Evidence and reproduction", "md_docs_2development_2possession-validation.html#autotoc_md73", null ],
      [ "Scenario coverage", "md_docs_2development_2possession-validation.html#autotoc_md74", null ],
      [ "Ownership and compatibility audit", "md_docs_2development_2possession-validation.html#autotoc_md75", null ],
      [ "Remaining acceptance and follow-ups", "md_docs_2development_2possession-validation.html#autotoc_md76", null ]
    ] ],
    [ "Possession architecture", "md_docs_2development_2possession.html", [
      [ "Storage and mutation ownership", "md_docs_2development_2possession.html#autotoc_md78", null ],
      [ "Read queries and compatibility meanings", "md_docs_2development_2possession.html#autotoc_md79", null ],
      [ "Foot-control policy", "md_docs_2development_2possession.html#autotoc_md80", [
        [ "Claim expiry", "md_docs_2development_2possession.html#autotoc_md81", null ]
      ] ],
      [ "Friendly collection and receiver preference", "md_docs_2development_2possession.html#autotoc_md82", null ],
      [ "Version selection and persistence", "md_docs_2development_2possession.html#autotoc_md83", null ],
      [ "Boundary checks and diagnostics", "md_docs_2development_2possession.html#autotoc_md84", null ]
    ] ],
    [ "Building and releasing desktop packages", "md_docs_2development_2release.html", [
      [ "Development builds for main commits", "md_docs_2development_2release.html#autotoc_md89", null ],
      [ "Cutting a release", "md_docs_2development_2release.html#autotoc_md90", null ],
      [ "What each job does", "md_docs_2development_2release.html#autotoc_md91", null ],
      [ "Package layout and runtime paths", "md_docs_2development_2release.html#autotoc_md92", [
        [ "Crash reports and save recovery", "md_docs_2development_2release.html#autotoc_md93", null ]
      ] ],
      [ "Building a package locally (Linux)", "md_docs_2development_2release.html#autotoc_md94", null ],
      [ "Known limitations", "md_docs_2development_2release.html#autotoc_md95", null ]
    ] ],
    [ "Runtime editor architecture", "md_docs_2development_2runtime-editor.html", [
      [ "Persistence", "md_docs_2development_2runtime-editor.html#autotoc_md97", null ],
      [ "Runtime replacement", "md_docs_2development_2runtime-editor.html#autotoc_md98", null ],
      [ "Preserving custom data", "md_docs_2development_2runtime-editor.html#autotoc_md99", null ],
      [ "Extending a page or feature", "md_docs_2development_2runtime-editor.html#autotoc_md100", null ],
      [ "Checks", "md_docs_2development_2runtime-editor.html#autotoc_md101", null ]
    ] ],
    [ "Sandbox activity and Tools pages", "md_docs_2development_2sandbox-activities.html", [
      [ "Validation", "md_docs_2development_2sandbox-activities.html#autotoc_md103", null ],
      [ "Matches", "md_docs_2development_2sandbox-activities.html#autotoc_md104", null ],
      [ "Running a drill", "md_docs_2development_2sandbox-activities.html#autotoc_md105", null ],
      [ "Scrollbars", "md_docs_2development_2sandbox-activities.html#autotoc_md106", null ],
      [ "True View", "md_docs_2development_2sandbox-activities.html#autotoc_md107", null ],
      [ "Technique Bench", "md_docs_2development_2sandbox-activities.html#autotoc_md108", null ],
      [ "Contact Difficulty", "md_docs_2development_2sandbox-activities.html#autotoc_md109", null ],
      [ "Live training sessions", "md_docs_2development_2sandbox-activities.html#autotoc_md110", null ],
      [ "Drill Measure", "md_docs_2development_2sandbox-activities.html#autotoc_md111", null ],
      [ "Shot Map", "md_docs_2development_2sandbox-activities.html#autotoc_md112", null ],
      [ "Embedded recordings and analysis", "md_docs_2development_2sandbox-activities.html#autotoc_md113", null ]
    ] ],
    [ "Shared Sandbox engine settings", "md_docs_2development_2sandbox-engine-settings.html", [
      [ "Validation", "md_docs_2development_2sandbox-engine-settings.html#autotoc_md115", null ]
    ] ],
    [ "Sandbox sidebar", "md_docs_2development_2sandbox-sidebar.html", null ],
    [ "Sandbox splash", "md_docs_2development_2sandbox-splash.html", [
      [ "Timing", "md_docs_2development_2sandbox-splash.html#autotoc_md118", null ],
      [ "Validation", "md_docs_2development_2sandbox-splash.html#autotoc_md119", null ]
    ] ],
    [ "Tests and tools", "md_docs_2development_2testing.html", [
      [ "Lanes, labels and shards", "md_docs_2development_2testing.html#autotoc_md121", null ],
      [ "Shared fixtures (<tt>test/support/test_worlds.h</tt>)", "md_docs_2development_2testing.html#autotoc_md122", null ],
      [ "Run one area first", "md_docs_2development_2testing.html#autotoc_md123", null ],
      [ "Balance lab", "md_docs_2development_2testing.html#autotoc_md124", null ],
      [ "Screenshots", "md_docs_2development_2testing.html#autotoc_md125", null ],
      [ "Performance benchmarks", "md_docs_2development_2testing.html#autotoc_md126", null ],
      [ "Historical calibration failures", "md_docs_2development_2testing.html#autotoc_md127", null ]
    ] ],
    [ "Website documentation rendering", "md_docs_2development_2website.html", [
      [ "Lists and code examples", "md_docs_2development_2website.html#autotoc_md129", null ],
      [ "Diagram sizing and themes", "md_docs_2development_2website.html#autotoc_md130", null ],
      [ "Rendering repair walkthrough", "md_docs_2development_2website.html#autotoc_md131", null ],
      [ "Media and publication size", "md_docs_2development_2website.html#autotoc_md132", null ]
    ] ],
    [ "Controls", "md_docs_2user_2controls.html", [
      [ "Anywhere in the game", "md_docs_2user_2controls.html#autotoc_md134", null ],
      [ "Main menu and club choice", "md_docs_2user_2controls.html#autotoc_md135", null ],
      [ "Management screens", "md_docs_2user_2controls.html#autotoc_md136", [
        [ "Back and Forward", "md_docs_2user_2controls.html#autotoc_md137", null ],
        [ "Sidebar hubs", "md_docs_2user_2controls.html#autotoc_md138", null ],
        [ "Mouse on management screens", "md_docs_2user_2controls.html#autotoc_md139", null ]
      ] ],
      [ "Match day", "md_docs_2user_2controls.html#autotoc_md140", [
        [ "Playback", "md_docs_2user_2controls.html#autotoc_md141", null ],
        [ "Substitutions board and tactics", "md_docs_2user_2controls.html#autotoc_md142", null ],
        [ "Touchline shouts", "md_docs_2user_2controls.html#autotoc_md143", null ],
        [ "3D cameras", "md_docs_2user_2controls.html#autotoc_md144", null ],
        [ "Mouse in the match view", "md_docs_2user_2controls.html#autotoc_md145", null ],
        [ "Play mode", "md_docs_2user_2controls.html#autotoc_md146", null ]
      ] ],
      [ "Where your files are", "md_docs_2user_2controls.html#autotoc_md147", null ]
    ] ],
    [ "Saves, settings and troubleshooting", "md_docs_2user_2files-and-troubleshooting.html", [
      [ "Recover a save", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md149", null ],
      [ "Report a problem", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md150", null ],
      [ "Use an isolated test career", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md151", null ],
      [ "Player12 and earlier careers", "md_docs_2user_2files-and-troubleshooting.html#autotoc_md152", null ]
    ] ],
    [ "Getting started", "md_docs_2user_2getting-started.html", [
      [ "1. Start a career", "md_docs_2user_2getting-started.html#autotoc_md154", null ],
      [ "2. Your first day", "md_docs_2user_2getting-started.html#autotoc_md155", null ],
      [ "3. Get to know the squad", "md_docs_2user_2getting-started.html#autotoc_md156", null ],
      [ "4. Lineup and tactics", "md_docs_2user_2getting-started.html#autotoc_md157", null ],
      [ "5. Training and staff", "md_docs_2user_2getting-started.html#autotoc_md158", null ],
      [ "6. Scouting and transfers", "md_docs_2user_2getting-started.html#autotoc_md159", null ],
      [ "7. The youth academy", "md_docs_2user_2getting-started.html#autotoc_md160", null ],
      [ "8. Advancing the calendar", "md_docs_2user_2getting-started.html#autotoc_md161", null ],
      [ "9. Match day", "md_docs_2user_2getting-started.html#autotoc_md162", [
        [ "3D camera controls", "md_docs_2user_2getting-started.html#autotoc_md163", null ]
      ] ],
      [ "10. Beyond the first season", "md_docs_2user_2getting-started.html#autotoc_md164", null ],
      [ "Tips", "md_docs_2user_2getting-started.html#autotoc_md165", null ]
    ] ],
    [ "In-game editor", "md_docs_2user_2in-game-editor.html", null ],
    [ "Install and run", "md_docs_2user_2installation.html", [
      [ "Download and play", "md_docs_2user_2installation.html#autotoc_md168", null ],
      [ "Build from source", "md_docs_2user_2installation.html#autotoc_md169", [
        [ "Linux", "md_docs_2user_2installation.html#autotoc_md170", null ],
        [ "macOS", "md_docs_2user_2installation.html#autotoc_md171", null ],
        [ "Windows", "md_docs_2user_2installation.html#autotoc_md172", null ],
        [ "Other build options", "md_docs_2user_2installation.html#autotoc_md173", null ]
      ] ],
      [ "Running", "md_docs_2user_2installation.html#autotoc_md174", null ]
    ] ],
    [ "Worlds: play, build and share", "md_docs_2user_2world-editor.html", [
      [ "Start a career in another world", "md_docs_2user_2world-editor.html#autotoc_md176", null ],
      [ "Build a world", "md_docs_2user_2world-editor.html#autotoc_md177", null ],
      [ "Problems", "md_docs_2user_2world-editor.html#autotoc_md178", null ],
      [ "Combine worlds", "md_docs_2user_2world-editor.html#autotoc_md179", null ],
      [ "Save and share", "md_docs_2user_2world-editor.html#autotoc_md180", null ]
    ] ],
    [ "Feature tour", "md_docs_2project_2features.html", [
      [ "Screenshots", "md_docs_2project_2features.html#autotoc_md182", null ]
    ] ],
    [ "Roadmap", "md_docs_2project_2roadmap.html", [
      [ "Start from what already works", "md_docs_2project_2roadmap.html#autotoc_md184", null ],
      [ "First priority: make existing decisions easier", "md_docs_2project_2roadmap.html#autotoc_md185", null ],
      [ "Release confidence and football quality", "md_docs_2project_2roadmap.html#autotoc_md186", null ],
      [ "In-game editing: safe changes before arbitrary worlds", "md_docs_2project_2roadmap.html#autotoc_md187", [
        [ "1. Edit supported data for a new career", "md_docs_2project_2roadmap.html#autotoc_md188", null ],
        [ "2. Make creations shareable and recoverable", "md_docs_2project_2roadmap.html#autotoc_md189", null ],
        [ "3. Separate countries from today's league-pyramid convention", "md_docs_2project_2roadmap.html#autotoc_md190", null ],
        [ "4. Expose competition rules, then expand supported formats", "md_docs_2project_2roadmap.html#autotoc_md191", null ]
      ] ],
      [ "Friendlies, invitations and summer competitions", "md_docs_2project_2roadmap.html#autotoc_md192", null ],
      [ "Community building: people and ownership", "md_docs_2project_2roadmap.html#autotoc_md193", null ],
      [ "Turn the roadmap into a contribution", "md_docs_2project_2roadmap.html#autotoc_md194", null ]
    ] ],
    [ "Add yourself as a player", "md_docs_2contributing_2player-cameo.html", [
      [ "1. Add the player in the World editor", "md_docs_2contributing_2player-cameo.html#autotoc_md196", null ],
      [ "2. Or add one line by hand", "md_docs_2contributing_2player-cameo.html#autotoc_md197", null ],
      [ "3. Check it in a new career", "md_docs_2contributing_2player-cameo.html#autotoc_md198", null ],
      [ "4. Include it in your contribution", "md_docs_2contributing_2player-cameo.html#autotoc_md199", null ]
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
"classAudio_1_1CrowdBed.html#a569d4aafe63612bb7803308ddb4a09a8",
"classAwardSystem.html#a884a93f0bad571d7f150d7f72eea1063",
"classButtonManager.html#aefcb8b8c7964dddd2565b68643f2f9ad",
"classContinentalCompetitions.html#aae5afcabba6c39d9d511c9593f4f64e6",
"classDrawCeremonyDialog.html#a20ae6fe2c3c1eac7c5c8d01e7452939d",
"classFacilityProjects.html#ad7c810575b084db6fd19f366fece1228",
"classGame.html#a7841fd91c9e2a64a9fe705880ebdafc4",
"classGameController.html#a5ffdff94cd4873d7e3e8839293aa45df",
"classGameController.html#ae447f81e469dda029d0033d8e7bb5a1c",
"classGameXgSweep.html#a26519af109ddcfc5bc220a3748c184c8",
"classInput_1_1ActionRegistry.html#a7ec0bd92cce71908d65fe476c8d74faf",
"classLineupScene.html#a1215ee6102e2e148fa0c9edb4e8a34f7",
"classManagerCareer.html#a18a7120b18ed07a34f44eb763cb0d32b",
"classMatch.html#aef9153357b070968e88c2cd4cff8b19a",
"classMatchEngine.html#a196bf0cd0a441ec0e968c37dd9d6f0eb",
"classMatchEngine.html#a4c188c2682c86f95dd94964d190302ed",
"classMatchEngine.html#a7a3292ba833a7e0e4a06942fb8d2c507",
"classMatchEngine.html#aabf23568d580b10e152dd688759beafd",
"classMatchEngine.html#aeae6cc4335731ab2f46601b7a71fce3c",
"classMatchRenderer2D.html#aea55578148d41e1c2d690b390b168b38",
"classMatchScene.html#a95356f6cc6ed87099a7256783261409b",
"classMentoringDialog.html#a3b7abaf8719aa43c93a53303aad779c7",
"classOfferNegotiationDialog.html#ac5acac750e276771cfc6b04f6d1e4a21",
"classPlayer_1_1OverallCache.html",
"classRosterScene.html#aee770c7c6cb6a1122692bef0ad77fef8",
"classScoutingScene.html#a05d9e1df797019344b98eed2be9a0517",
"classSeasonArchive.html#a7f2fb1ca5750f7fec38c0ac80affc4fe",
"classSmallSidedGameDrill.html#a95a0bdef17940205138e71b77012d3be",
"classStoryEngine.html#a3b2194a86ee00df301163498556cfa8b",
"classTechniqueBenchScene.html#a0afb3fa720b0efad4d0e0f289cd8b451",
"classTransferMarket.html#a2528ea7331d35efeb14f59d5c2a2aeb0",
"classTransferRepository.html#a48fa4583e2e123444395382d75ec5ab0",
"classWorldSimulation.html#a2e801e1182e86741179105580b1dfb2e",
"classXgMapScene.html#aed15751c6c4f99deff2f90b0f1f47278",
"club__economy_8h.html#acb1593a6da3b9ea777622a464fb91a00",
"editor__fields_8cpp.html#a6f2e54dc44a04775cf4a7c87094b0068",
"global_8h.html#ae29a32dd2def5003ea2a46f11ae8ad41",
"inbox_8h.html#a31343273402baf03a41b70c99567b786a4905ac9d6a22bdfc1ae096094ce6248d",
"interactions_8h.html#a79a2ca2ecc5f303378fb6bec918261ada13b9b94d008ed3808f033d9fb6b82124",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da68caa82010645c82f5e37cbe337cae1c",
"manager__career_8h.html#a0ebe2a89ee81608c30e995e9df7d49f9a4905ac9d6a22bdfc1ae096094ce6248d",
"match__body__aardvark__members_8h.html#a7c7235484cb691101522d527e88d032f",
"match__brain__aardvark__members_8h.html#a0d08b7135ccce2529aecd6eb81f7ed1b",
"match__brain__capybara__members_8h.html#abb9c8e7980bef4afabfe2726ccc37d08a8cf125b0e31559ba75a9d9b4f818a554",
"match__derived__stats_8h.html#ae42178eb08665e5044f49811374c7086adb737af467b5e9432fae403dbe57fce6",
"match__events_8h.html#a6af6e0b936779ad5be26463896f0e5fdaf5cf47ab06d0d98b0d16d10c82d87953",
"match__manager__binturong__members_8h.html",
"match__possession_8h.html#ab6201f5c903b3901ca43081d4cf1171daa7cee27fdf941548d6fed04dd49d3325",
"match__sandbox__bench_8cpp.html",
"match__sandbox__setup_8cpp.html#a8b3ced9c8695626731cbf8f9207c8b33",
"match__stadium__3d_8h_source.html",
"md_docs_2development_2player-behavior.html#autotoc_md71",
"namespaceAwards.html#af13bb8231dc839d92f59f5db9476692b",
"namespaceContinental.html#a5c37cb9eb5ac4ff4a1a032d666c501cd",
"namespaceInput_1_1Ids.html#a5e89f56de6f64345113d751ea8e3270e",
"namespaceMatchAnalysisRules.html#a468e57066fe3647f66cc1443cfdb288f",
"namespaceNavigation.html#acd36df145816b2a48bd0fd63bc212ea8",
"namespaceRenderMath.html#a053de1098b3725b98a59dc111048ee48",
"namespaceSquadPlanner.html#a3666a3a2f6bc63f8dcb636e3d37126d3",
"namespaceTheme.html#a9aad1a40a4202562d695419552368878",
"namespaceUI.html#a4e3e02023e3c9d99f68862819df6b608a0f544d682c3a664870f025f48c4b04b5",
"namespaceYouthModel.html#a2fbe5924a806fefdeed77fee0c504714",
"nav__history_8h.html#a0b03b54aa57b04c56e6486b1dcaa875daea68388b0642cfd18735a4a166494310",
"player__habits_8h.html#a26cfe8b88b75be797a71b56a8dd1d34b",
"runtime__editor_8cpp.html#a813a4a7a3247bc84fa076f362b272233",
"scouting__scene__internal_8h.html#acac374fae48a64010b35ce13baf504f2",
"staff__careers_8cpp.html",
"structAnalysisInput.html#ace3db18221d03f3fabfde3065218744d",
"structBoardRequestRecord.html#a06f7401cfe3238d9bdb0396b7175cd4e",
"structBrainFlow_1_1OffBallRecord_1_1CommitCall.html#a5dde337d32679e2f7a6a126071edfdbd",
"structClubIdentity.html#acdcafa94da46c4b070bff7ad2c0f9daa",
"structContactProfile.html#acf714f0b515279e669cb1bf3ae0390b6",
"structDataHubScene_1_1LeaderRow.html#a7e69b55985d8503b2048db2349b318c1",
"structEditorField.html#ae105961539c002209a2591799759e1f0",
"structGameController_1_1PotentialEstimate.html#a83d964c4a3c4a5377d95c9c8f05677e7",
"structHeldShotAimCapybara.html#a13d75e03b298d79fc8e5940fe75826fb",
"structInternationalScene_1_1EntrantLine.html",
"structLab_1_1Band.html#a38547d42a3f104d724c3f2c911e444af",
"structLab_1_1MatchSample.html#a4565453a7a45cbf1c94955d516170416",
"structLab_1_1MatchSample.html#ab6c15faf176ee790add43ccff3df23f8",
"structLab_1_1SeasonVitals.html#aa6de2bac7dbf98a6e73dd857595695a6",
"structLoanNegotiation_1_1BorrowerContext.html#a2d81bec513b3b28cec939630c5ebecd0",
"structManagerSeasonLine.html",
"structMatchCommandRecord.html#aba82dd97c0e03ab90c9a7ae665e2a604",
"structMatchEngine_1_1ControlledShot.html",
"structMatchEngine_1_1MovementLanesAardvark.html#a42f4e29a455eef12e089a15d1e5dd57f",
"structMatchEngine_1_1ShotScoreParts.html#a7a00c623f3b926acbe945a46debba326",
"structMatchPlayer.html#a3f0edc99624210a312e83c461ca1a6dc",
"structMatchRender2DTuning_1_1RefereeSignal.html#a5bcc8a42bdd3ddbc3851a6dc0a67fdce",
"structMatchRender3DTuning_1_1End.html#a70c21acdd97b10db64c419a9806aab6e",
"structMatchRender3DTuning_1_1Player.html#ad6eb34d97ecb34aff87fa60d15a68ce5",
"structMatchRenderSnapshot.html#a09a3ca38c2c8afb0f3be8fac1265dd20",
"structMatchRenderer3D_1_1State.html#a9426da1d5894362094481550054217d5",
"structMatchSceneTuning_1_1Marker.html#a5d6fa5a3cb1eddc099056dc6144a6d2f",
"structMatchStats.html#a5060b19b9f094b4b99688ec3e6eb473e",
"structMatchTuning_1_1Aerial.html#a601aeb485c3164457bc60f09bacd2251",
"structMatchTuning_1_1Decision.html#a25501d75f4d4586e21410e94a5ebb826",
"structMatchTuning_1_1Fatigue.html#aebc1d342dc0568cce9b60527edc93c12",
"structMatchTuning_1_1Passing.html#a2cb971aa9b54b816a5903dc552b84a4a",
"structMatchTuning_1_1SetPiece.html#a5d8775ee3ebb3c6b09aaf18f5ca96611",
"structMatchTuning_1_1Stride.html#a4589e6f6655913dd5c8e771c329107e0",
"structMatchTuning_1_1Timing.html#ac8bc7e55bbdfbf8b515a4d701ef7c085",
"structNamePool.html#ab40f720719dcbb052221de010ec1d3fb",
"structOfferRound.html#ad48fda6a0db43f9b42ce4b3b820b0796",
"structPlayerAnalyticsRow.html#a93a4645d9512e25e4103227bcfa79f53",
"structPlayerRig_1_1FootState.html#a8878b1e83fb921e54543e80c4b00bf30",
"structPossessionControl_1_1Evidence.html#a48bc57bf9ef7570c86bf77714d33a8e6",
"structRegistrationList.html#a797060be1ac0949af647f75231ec93f3",
"structRuntimeEditor_1_1Payloads_1_1Payload.html#ab4e34f70f0b8f30966310ad38d8d2a27",
"structScoutedPlayerRow.html#a07833a1d8c6db4f581f717f7a9dc953b",
"structSettings.html#a3d28191427be4bd21df6bf77e689790b",
"structSquadPlannerScene_1_1View.html#a4811e3637a555d6904ba7e7e82f3dce0",
"structStaffScene_1_1LeadChoice.html",
"structTalkListener.html#a23c17a9cbc50d3664d652008bfe30013",
"structTouchKnobInfo.html#a16c48a8ec86e1294731dc4b869073d5d",
"structTransferMarketScene_1_1OfferRow.html#ae747a3c6eab5ff8b5a6f5e71995b967e",
"structTransferNegotiation_1_1SaleContext.html#ab7c0e25ea01c4a2a3a066783f33044b1",
"structTransferTuning_1_1Negotiation.html#a98905ae98a72351b5630e4c5c87b21ea",
"structUI_1_1Column.html#a9af7c71862e3e44343df8b46b41a319d",
"structWorldTuning_1_1Board.html",
"structWorld_1_1Library_1_1Entry.html#a62a696a5e39ab114c8f3591f4549c873",
"supporters_8h.html#aa48394cc3d97914b23573a4c83b1a4ea",
"theme_8h.html#acb873c6511385bfad8203c9a90796312",
"transfer__negotiation_8h.html#ac16348065bc0972cf21588fc7f36cd50",
"widgets_8h.html#a8d086012129ca7bce92bcd53f1fb8c65",
"world__library_8h.html#aa2d444395b21f616beca179456c771f8",
"youth__academy_8h.html#a4cf489828ce8aeac27b9a0f446c5d86e"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';