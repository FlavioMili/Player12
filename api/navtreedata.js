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
"classBrainFlowScene.html#a81ba911cf64d30014e53202b55fc9283",
"classContactViewScene.html#a84520009a09aa103398204190270dc2e",
"classDelegationPolicy.html#ac85849e003128b10e2bbf04ad884ce58",
"classDropdown.html#ada1eb2c45f5e4b1eadc569dee6ee4c92",
"classGame.html#a42d83745dd32304645e3185713fc3e1b",
"classGameController.html#a6bee65561c9176d5f27e7775da465a00",
"classGameController.html#afa497ca3650e511864b6cf176e77bab1",
"classGameXgSweep.html#aff44fad2f7129a726a442c345bb5fe42",
"classInteractionSystem.html#adb8dbe2235222210e1d79b2e41cc3e5b",
"classMainGameScene.html#a8f14d936ed15a758a1286588ab520d39",
"classManagerScene.html#a5bd612a3af310225eb9a5657f2bb5260",
"classMatchEngine.html#a04209a41dcec6781587711d44519f60d",
"classMatchEngine.html#a3d0f1d6ae6e212f0f4db7d4af231a53a",
"classMatchEngine.html#a71f60da83de87a092e8d3a4fe38384e3",
"classMatchEngine.html#aa636c5df810114d82709a41c1816a598",
"classMatchEngine.html#aeb4e20f35eb27b2ea165b6b2768532a4",
"classMatchReportScene.html#a431dfad79eb481bce962122e3595f8db",
"classMatchScene.html#ab405efd5cde1ff68cbb9abf450fc1771",
"classMigrations_1_1FutureVersionError.html#add4bc2943ffc2d33d151f8a5215bceb7",
"classOppositionScene.html#a1c57492a9b859eae85f54f3d7d92d20b",
"classPreseasonScene.html#af02035ae21b9b36d3fdb1ec0c27be80a",
"classRuntimePaths.html",
"classScoutingScene.html#ae98b707459eb38c2a1dfd30a4e300f59af0bd3c680787624d2a2eebd0cad7d13c",
"classSettingsScene.html#acbf84706315acdbbcff95c01b2d5871a",
"classStandingsScene.html#a5fbef1d3698d650d7608f589e3373dad",
"classTeamSelectionScene.html#af70851c82f5c5d3e1b6b40e55b6d8532",
"classTrainingSessionScene.html#aa2796b22d9f88a2360d58d3f2de9f95a",
"classTransferMarketScene.html#acd8aeb5ba33837e9c38563c1d14d0bc9",
"classWorldRng.html#a398f511eeec90809931c0c7b646b7daf",
"classXgMapScene.html#a9bb6b60ef7c49475bf45518566939b1d",
"club__economy_8cpp.html#a9ebd64ef9b924b516ca97c21524158cf",
"draw__ceremony__dialog_8cpp.html",
"globals_b.html",
"index.html#autotoc_md3",
"interactions_8h.html#ab866f0ddf742fef1b8c248e9e747688daae1d1ea3807f6f002a10f17c063ea6d0",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084daa57b8491d1d8fc1014dd54bcf83b130a",
"manager__career_8h.html#a61f323713da9bea0c4e79638b4f052b0",
"match__body__binturong__members_8h.html#a54ae2e292eff36844ed71469f87af743",
"match__brain__capybara__members_8h.html#a14e68bd232bbaf497153a2c493cc83db",
"match__clock_8cpp.html",
"match__engine_8h.html#acf127105351500adc2ce5955c312f835a813461e0c58e7ad59a2fd83ca2237fec",
"match__handshake__aardvark__members_8h.html#a416a5646509ecf1dfacc65a5587f2d35",
"match__player__rig_8h.html#aeb38c7b4fe89278c6096b9dbe5de4921",
"match__render__math_8h.html#a88af5acf36e84dea41b91fb07bbe619f",
"match__sandbox__page__ui_8h.html#a99395a336dce0672eb17399a0e6a8c52",
"match__sandbox__zone__recording_8h.html#af784e70a7952d1821332426b964e12d9",
"match__tracking_8h_source.html",
"mentoring_8h.html#ab81c0b12d633622bcb767d493f3007ea",
"namespaceContinental.html#a0119cfd16d5abeec4b3f522b4cf870f2",
"namespaceInteractions.html#a5ee39fa4aa8382836c9c4fb6e9237742",
"namespaceMatchEngineInternal.html#a31de89c783bdbfbf02b9b66e7f055673",
"namespacePlayerRig.html#a03d6fa85e3be60b2cfbf681db5a6ccd8a2ac9e5790771f403f29325a77d9e4a2a",
"namespaceScoutExpertiseModel.html#a195cf1b29aaeaa1c47fc3b01d737941c",
"namespaceSupporterModel.html#a8bd422156c41b6cbcb961f0814705e53",
"namespaceTransferTermsEditor.html#a19e170fce7a14af18509724de20e0a6d",
"namespaceWorld.html#ab7dc04068e072293c8d7b29e47ab32c6",
"national__teams_8h.html#a3921d546cbf3f93bed2b6e96a7af8dc1",
"player__agent_8h.html#a79e3ae4763e71dea7d38ac377ea2301e",
"scout__expertise_8cpp.html#af8a7ccbef5b1864975bf73f1d9daa57b",
"squad__planner_8h.html#a54a302ffe3a25407ad38fe85aef18408aed763140fd17ac989240574987fdc504",
"structAdviceInputs.html#a93a3ac91767838085af35dd656b22f3f",
"structBoardState.html#a5424b3d2a88daa38c9af051463e3bc08",
"structButtonStyle.html#a28498056da5bd3559e7baeb77c5f24e3",
"structCompetitionView_1_1StandingRow.html#a1c56ab6359a71c9b5d250933dc3d89f0",
"structContactViewScene_1_1CircleFrame.html#abce296ad8ca4019f2c4c4b9d77c0dbe8",
"structDerivedStats_1_1Part.html",
"structFriendlySuggestion.html#aa48302d7f742cb129b38655ca8eea656",
"structGameXgLegSweepSpec.html#a75128a99829f7dc0d52f45bd519af8b9",
"structInboxView.html#ab31096ee36cfe79f2d0cbe3e3073719f",
"structInternational_1_1GroupRow.html#af400b0b5947a9bdefe42e5a6ceabdace",
"structLab_1_1MatchSample.html#a1717690510de8b965094e73ecd0a7f45",
"structLab_1_1MatchSample.html#a87d434749bfacbaecacc87b2cfe9956b",
"structLab_1_1MatchSample.html#af981f5ce171e75f83c3eee3e66c8b371",
"structLeagueProfile.html#a2a481f196e51a845b95319ee67148662",
"structManagerScene_1_1SeasonRow.html#ab2527ebe07b283a6fae32df9853280a0",
"structMatchCommandRecord.html#a1b3a0662827ccfd1932b01bce45aeb5e",
"structMatchEngine_1_1FitnessLanes.html#af5950f25dfd9280352b2ff3d1416d27f",
"structMatchEngine_1_1XgBreakdown.html#acb1f0a56e340ece9759d458b9f111905",
"structMatchPlayer.html#aa669d7af49e5c60fbd3b406ae0178c5b",
"structMatchRender2DTuning_1_1Touchline.html",
"structMatchRender3DTuning_1_1Gait.html#a31e9722cf467c12e37f19ea758c2b1ff",
"structMatchRender3DTuning_1_1Rig.html#a667298fc39831078d733bc18a4a8a502",
"structMatchRenderZone.html#adf8f39defac5cba418ed4d2a2934fefb",
"structMatchReport.html#a73adb939def1febeb99cf7092b4e4db2",
"structMatchSceneTuning_1_1Pitch.html#ae50f763b2ca77c02e2709b8fea67c3f1",
"structMatchStats.html#a8f4e0426ecc467dd74710f75d54c47da",
"structMatchTuning_1_1Ball.html#a51c1aef157a70c369efed58c636af577",
"structMatchTuning_1_1Defending.html#a395f6da364f5d43579af1ca920617844",
"structMatchTuning_1_1Goalkeeper.html#a0a56e70883303bda76a711af88836a67",
"structMatchTuning_1_1Passing.html#aba3c55f6e2e87db87c222c9eae0681f8",
"structMatchTuning_1_1SetPiece.html#ab0a330cac861bf1ecad54a65946a79a2",
"structMatchTuning_1_1Stride.html#a9247920ea1bd97eed6333e30fd2a2b53",
"structMatchTuning_1_1Touchline.html#a242279c945f18ef5924b6162b113b8fa",
"structNationalJob.html",
"structOppositionAverages.html#a80d1a608b52824cc681af9300cac82f8",
"structPlayerCompareScene_1_1Candidate.html#afb9ff04737e19d55097b4fcd33a9c704",
"structPlayerRig_1_1StrideInput.html#afe9054c490fd36abfcb219b4012b1f1b",
"structPreseasonState.html",
"structRestartReadiness.html#ab32bae8d76cb1b020f749dd24b15a0d1",
"structScoreTerm.html#ac2ea34b6abe4944bba8485027cee4f8d",
"structSeasonVerdictInputs.html#a060c7b07c2ffe48f47357816e95cbcf2",
"structSquadNumbers_1_1Entry.html#a0ea2a3a5f181dafa3151d7a61acd6e98",
"structStaffMember.html#a19962b1d05667952627f7347f6b6ae0f",
"structTalkOptionView.html#ac2c9a206fc46575664ae09047c822898",
"structTouchMoment.html#a885f60952c06e810c81c5da7800c7d87",
"structTransferMarketScene_1_1TalkRow.html#a777fb66e357518a0aa3cd84ffbb195d0",
"structTransferNegotiation_1_1SquadNeeds.html#a408d19ab9ba4158dcb6dd960743d3e9a",
"structTransferTuning_1_1Offer.html#accce196b467b9892452a5b7bed2f4107",
"structUpgradeQuote.html",
"structWorldTuning_1_1Finance.html#a74304199528aaf3c083ec7891c17a461",
"structWorld_1_1Manifest.html#aef3b0ae56496a0db78f1bf754b8582cb",
"synth_8h.html#aeb7198c9ce166b6675d6eeca9af9d109",
"training_8cpp.html#a7a5c126f499bb188dc38af5b15aee456",
"transfer__negotiation_8h.html#ac16348065bc0972cf21588fc7f36cd50ad9fcc74d7d6bd48e39f70a18044814cf",
"world__combine_8cpp.html#adb9f4b270ec5c6c78698a425bd5a087c",
"world__runtime_8cpp.html#a1be3f7fa26e4521098de5f1ec0f865f3"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';