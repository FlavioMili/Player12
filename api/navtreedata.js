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
"classCalendar.html#a3e41345afc3cd622b0cecc0b55d1daa8",
"classContinentalCompetitions.html#ae54d746f6e443d58b87e23d871d980b1",
"classDrawCeremonyDialog.html#a76397468431ecc4e89a750195e446e12",
"classFileDialog.html",
"classGame.html#a92c1eedc97e863989c9690782fa9e814",
"classGameController.html#a642cc1a4c8063fb497ca4796dfc9eda4",
"classGameController.html#ae6809c6c3c0c3b9e6208f0af81ffba40",
"classGameXgSweep.html#a4b14e8f481446f125229815ecd83bb90",
"classInput_1_1ActionRegistry.html#a96daca870f2868c189ce309052e7bc66",
"classLineupScene.html#a47af4b22598fde97089f7d00f462a1d6",
"classManagerCareer.html#a307ed3206433876acb069a139e74436d",
"classMatchAnalysisPanel.html#a607546d30edb6296c75b05ff837d0754",
"classMatchEngine.html#a1d7a5c54b70006bb3d4169ab89076104",
"classMatchEngine.html#a53cb04fb7f12e2660a1a96a335cec6fb",
"classMatchEngine.html#a874cb3ef745937bfe92abf621f6ecec6",
"classMatchEngine.html#ac94f9a3baf8b7491d4e7e30134cd4c04",
"classMatchInsightsView.html#a55a0cb401b53d01ed0c9b83e9c0df427",
"classMatchSandboxScene.html#a9bb7b0de32f97d4dd1245dc9a454a8f5",
"classMatchTacticsPanel.html#a39612c72bee6beeb6d20c4fad1c24f3c",
"classNationalTeams.html#acc931b8bfa9d0e1317d834e30db5139a",
"classPlayerCompareScene.html#a8a978484b940331d626c8a45e492f17e",
"classRegistrationScene.html#ae4963f5868eb3d30d62f6b6db4ace9d7",
"classSandboxRecorder.html#aa87f476fa5c0fec8a8e35955f2388c24",
"classScoutingSystem.html#a16110e64a511a481d4e192e588091751",
"classSettingsScene.html#af8e6f421afd4bbf95fc3b3d640ed8b4e",
"classStaffRoster.html#aec1935a88e0aedd8bd9ede4d17afeb6d",
"classTeam.html#a60969b02f12752ed452bbdca8a69821f",
"classTrainingRegistry.html#a4015d6b2dd92db749eb3b916240ba0d1",
"classTransferMarketScene.html#a41091d9f4ed14bfe6eb73b24a8da3054",
"classWelcomeTour.html#a39f8b0c74cf0d1ad38d5f1131d61e5fb",
"classWorld_1_1Document.html#ab078e4b0ee2e268ecdfc4b92f93fd67c",
"classZoneReplayScene.html#a4dda271c47e0e3a68e56ac6a2057be92",
"data__hub_8h.html#aaf7b3e49163eb9dc17b8857d4e4d053e",
"functions_s.html",
"gui__scene_8h.html#aaf4bddc3ff70ab62a07943e024b9942faed6f7aca7887a927b9ed3d62aa347a86",
"input__actions_8h.html#ad1d07e35e8df3a6225e8c7cd35b3abbb",
"lab__stats_8h.html#a0630ae14998d5a31bba3c8f90a4347cd",
"loan__negotiation_8h.html#a335a9bb17533ea37c418b45adde6a495",
"match__analysis_8h.html#a71cfd1a5dd4dbe666892410f5ac993d1",
"match__body__binturong__members_8h.html#adb9baa225f609f702d5b030e06cbf1cb",
"match__brain__capybara__members_8h.html#a63622435f60316b2b3310c9e7b76b66f",
"match__derived__stats_8h.html#a64343db498eb20ecb263819930bef09ba0b74c3bd47ffd56dc4c9f03cb48fe58b",
"match__engine__internal_8h.html#a61de46a279d773a26698b09b9156d273",
"match__insights__view_8h.html",
"match__possession_8h.html#ab6201f5c903b3901ca43081d4cf1171da1588484a98aca5d032d63fe0ba5e4c70",
"match__rules_8cpp.html#a0aa9e08d57d3e9b3ce2dcabb2bbaa845",
"match__sandbox__scenario_8h.html#ae57ba6e446b45b64b1ec7b2bdf0e2537",
"match__stadium__3d_8cpp.html#a3afb5edb1e3ee526dc11b72bce420f18",
"md_docs_2ARCHITECTURE.html#autotoc_md29",
"migrations_8h.html#accee6659f6c4f3f5ebdfe0ba69d6069d",
"namespaceClubStature.html#a39896d89e063068712e28c894efe73b3",
"namespaceInjuryModel.html#a5b78f53d9cb20d503e14fb24d7845777",
"namespaceManagerContractModel.html#a3e50ceec4e7bdb53740534f5fc4f1bb0",
"namespaceMentoring.html#a091e2bf319ea6c6c4663b992bb5ce950",
"namespacePossessionControl.html#ad6ba57e1ed096a314ebd404795f5a25f",
"namespaceSeasonStats.html#a5a25536186d0612c1c8f013ae8df218c",
"namespaceTacticsTuning.html#adfcb79cb7c87647ed40c3028c559a6ce",
"namespaceTrueView.html#a2a2b2457c3db9ad49931b9013e3deb05aba7de5bc6888294e5884b024a4c894f1",
"namespaceWorldGeneration.html",
"nationality_8h.html#aa8c152c6683eec8f64befe37d4c6fcdd",
"player__face_8h.html#ab1b1d7433d6db582b33003c607889872a0e9498bd18e441969b23cb70819abc3c",
"roles_8h.html",
"scouting_8h.html#ae93ef1d50125d740ebb1645da58d9b4ca0b2c663226933ceafbc5d5955cb94e19",
"staff_8h.html#aae09d0ac82ac02c9f14da22f734754fda8abd002ea36128383f3269de7e74039b",
"structAiManager.html",
"structBoardAnswer.html#a4e392f0c097e685da5e4fa949e27e391",
"structBrainFlow_1_1OffBallRecord.html#a94cad9e7867fe19752bc1ec349a7db10",
"structChartCurve.html#ae269a71caa82640e8b0406349962fcd5",
"structContactProfile.html#a20ecfe1f1684b2e7c77fc2b7a3c2234c",
"structContractTalksDialog_1_1Line.html#a80fe5fd66d7d1d7366be4ee08fbb0342",
"structDrillPreset.html#a1f300221e831d17d1c97710780437bb7",
"structGameController_1_1IncomingOfferView.html#aa4998341b1f99e47273e2db286e1afd3",
"structHabitEffects_1_1Situation.html",
"structIntakeInputs.html#aa6adf9f7e2bf30697c433b1153bcfbbd",
"structKeyMoment.html#a5512fa56b1786687e8d84baca55173c2",
"structLab_1_1MatchSample.html#a30d0f60bd9f617256b98dc64fad3a687",
"structLab_1_1MatchSample.html#aa88547d9d4684acbe9b4f1dea767bfd5",
"structLab_1_1SeasonVitals.html#a2fad0b4b1dfc923cdc3b34eea364bfef",
"structLoadProfileStats.html#ac717fb2ee23e70fbd66539bfadde298f",
"structManagerScene_1_1StintRow.html#a28e4d25d427bfb6cf98df94daf3b3bf7",
"structMatchCommandRecord.html#a30a64cd76a34c432c54e727d41de888a",
"structMatchEngine_1_1DribbleTurnAhead.html#a2a4aa80d7d093d7e0b72325bff573a49",
"structMatchEngine_1_1SetPieceAttackers.html#afac66c4e058caa23c2f9c25d30159165",
"structMatchPlayer.html#a1e67a872354e73e4af117f13106559cd",
"structMatchRender2DTuning_1_1Offside.html",
"structMatchRender3DTuning_1_1Director.html#a529aaf09ee5e508126d39ae0fd7565cf",
"structMatchRender3DTuning_1_1Player.html#a9215c11f63b1249da47eb527fa7ff04a",
"structMatchRenderPlayer.html#a91ebae82aa29e2b3842eed7fc0da23a3",
"structMatchRenderer3D_1_1State.html#a69009903aed7bdb8425ea78904776f55",
"structMatchSceneTuning_1_1GoalFrame.html",
"structMatchStats.html#a3aee4145c2f629094a51b072ae77077a",
"structMatchTuning_1_1Aerial.html#a107bf0c7f99ce7dfe61521d3e1fc9c9f",
"structMatchTuning_1_1DeadBall.html#aa29a714d8230542fbb8f378abe34ad9a",
"structMatchTuning_1_1Dribble.html#afb89afe11778ec2203b2be0401c30ee2",
"structMatchTuning_1_1Passing.html#a0a701b83d62534506abe3d90612f3707",
"structMatchTuning_1_1Serve.html#a1a443d545722b9039fe766d60b18fb96",
"structMatchTuning_1_1Stoppage.html",
"structMatchTuning_1_1Timing.html#a339e8d664c3d311efc3a64ac59e3ebd1",
"structMovementJitterStats_1_1ByIntent.html#a415ee9ee472f5d725e012f68dc6d27f7",
"structNumberFormat_1_1MoneyParse.html#af462cb02c2967b43cb150f8e9eab69d2",
"structPlayerAgent_1_1Reply.html",
"structPlayerRig_1_1ActionInput.html#ae4fe38a593dd07b7d1df58e2ef4c7b12",
"structPossessionControl_1_1Evidence.html#a94e9910b2a2be501951126b0209aa029",
"structRegistrationMember.html#a17f5fabd6c3e03805c3477e90a557cf6",
"structRuntimeEditor_1_1Relation.html#a02bee32d52303b7264375f9effbf8a27",
"structScoutedPlayerRow.html#a56e4ad3fe3fc861a447b2f0bdffe1190",
"structSettings.html#a72f12a1d77353346ae6029ee11604f7f",
"structSquadPlannerScene_1_1View.html#aa72990d3457ba42924569c41030c5958",
"structStaffScene_1_1LeadChoice.html#af5a1da3ff0122ccacdf58d86f3d2074d",
"structTalkOptionView.html#a4c2fb1d6344c217bbfcb0b8a13fe5b01",
"structTouchKnobInfo.html#ad5d3a9b340b08298d58804570a143873",
"structTransferMarketScene_1_1ReleaseDialog.html#ae90d1b101a1bca8b36cc2f423fe4f82d",
"structTransferNegotiation_1_1SaleContext.html#aca79bc27b4db5b9f77bf7251699e57f0",
"structTransferTuning_1_1Negotiation.html#ab837073468625368ab7851f7b8439aef",
"structUI_1_1Column.html#afc388f3f96c2a1ef9b79ddb7cababf65",
"structWorldTuning_1_1Board.html#a7fd3ea1e4b66f2798eedd73748b70b1c",
"structWorld_1_1Library_1_1Entry.html#ac74c671e689c3dbb308d438d41aa9dfb",
"supporters_8h.html#aa48394cc3d97914b23573a4c83b1a4eaa7e3c720afe1e04eadd7459f072be745b",
"thread__pool_8cpp.html",
"transfer__negotiation_8h.html#ac16348065bc0972cf21588fc7f36cd50a10a86f8ffebf2fa916f082ac4906f9aa",
"widgets_8h.html#a9e8244857dc0d021ee246f609cb84307",
"world__library_8h.html#af285509219357a3457adaf8a5ff97b40",
"youth__academy_8h.html#a6844e7625060098bb556f52498b4c961"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';