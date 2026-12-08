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
"classTransferMarketScene.html#acba800aaefc7a9bbac81f49e49b4848e",
"classWorldRng.html#a348b1d42a166867ba9697a4f2122546d",
"classXgMapScene.html#a992d486b91e1def271a37551ad13d7da",
"club__economy_8cpp.html#a85e17d2a334e106498ec7b927304ada5",
"draw__ceremony_8h_source.html",
"globals.html",
"index.html#autotoc_md2",
"interactions_8h.html#ab866f0ddf742fef1b8c248e9e747688daab3c1340df51028ec8500a61b7de8bf6",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084daa25496ebf095e4198da4088449c83ac6",
"manager__career_8h.html#a5d6d2c1e0ac61fb7264957053b4e0fc8",
"match__body__binturong__members_8h.html#a4fa5d3868ad0d2a095a1474f9fa29dc2",
"match__brain__capybara__members_8h.html#a14985d4c76f360492ebc8e63f5ed558b",
"match__changes_8h_source.html",
"match__engine_8h.html#acf127105351500adc2ce5955c312f835a7a95bf926a0333f57705aeac07a362a2",
"match__handshake__aardvark__members_8h.html#a381ee75046abdc177d62af253e25dee8",
"match__player__rig_8h.html#ae67ec1e88975523e48364bd1c366c5af",
"match__render__math_8h.html#a6ac8d7485466da497654f57f29fb7442",
"match__sandbox__page__ui_8h.html#a88e5d67516e100ca49f4dd601d6282f7",
"match__sandbox__zone__recording_8h.html#aec6cfb9c1e0363e474e9daa1f383b12f",
"match__tracking_8h.html#af6bcd49f9fc48e9d3e5e7d5ce974d33a",
"mentoring_8h.html#a8b89be97e7678af553d15568871619e7",
"namespaceContinental.html",
"namespaceInteractions.html#a5e5ceeee85e970a162c292b273c038cd",
"namespaceMatchEngineInternal.html#a2f38f0dde8b46b004656fb48683ce6f1",
"namespacePlayerRig.html#a03d6fa85e3be60b2cfbf681db5a6ccd8a0506be1265b3d099b4c8415608c6fdf3",
"namespaceScoutExpertiseModel.html",
"namespaceSupporterModel.html#a17cec2971e95aec5e8652f74983f809e",
"namespaceTransferNegotiation.html#af6a19d5ad371a59aecd20c814df1f38a",
"namespaceWorld.html#a96ae327e1bce11bf377d164fd4152fa5adfe6076e1d429c24edcbb2686bb39567",
"national__teams_8h.html#a1f04a8e9dee6a7690a9290abb67ae7fb",
"player__agent_8cpp.html#af502a65a14a4ca851b38b6683996bcef",
"save__manager_8h.html#abf1f0af75cd8512c6f166b46bc234e67ad15305d7a4e34e02489c74a5ef542f36",
"squad__planner_8h.html#a3666a3a2f6bc63f8dcb636e3d37126d3",
"structAdviceInputs.html",
"structBenchTest.html#a53d2bbb457ddcae738764069538d5843",
"structButton.html#a7e814150eeb57e6088aaed9eaec2c457",
"structCompetitionView_1_1FixtureRow.html#adfdeff184ddc7d2977a80f26fe12590a",
"structContactSituation.html#ae99b0b5991cb5276e4f6e24121d74880",
"structDerivedStatInfo.html#a42dfada0707e605bf891327ed611bf0f",
"structFormation_1_1Slot.html#ad129e77502eae0c8902d13bb59a9a3a2",
"structGameXgLegSweepSpec.html",
"structInboxScene_1_1Thread.html#a89be8b65021f14dfb4b0bae2e2f64eaa",
"structInternational_1_1GroupRow.html#aa82be555c222b55588d6e6cd46f68fc3",
"structLab_1_1MatchSample.html#a11f5241dd697c1db6dd72327ba9e5398",
"structLab_1_1MatchSample.html#a83c7b230c379d7842ad5635797950d15",
"structLab_1_1MatchSample.html#af5e9a4051775666f6c4d1b443841ceee",
"structLeagueEconomy.html#a9dac9a5bc8a28489ddfa5fb41c400c8e",
"structManagerScene_1_1PendingAction.html#ad655c14912c96664a7069a9536535affa8b0cc71515061353df53c6cb1b47b402",
"structMatchChanges_1_1TacticPreset.html",
"structMatchEngine_1_1FitnessLanes.html#a83fd4569583ae7c5c503854cb841ebf1",
"structMatchEngine_1_1XgBreakdown.html#a042fb66836d70b26940fb217876d4676",
"structMatchPlayer.html#a93a6b3aa08176e4d4b1302cece65ad48",
"structMatchRender2DTuning_1_1Token.html#a8210ba38cb32e52647ffd9ef27359878",
"structMatchRender3DTuning_1_1Free.html#a8d8e9635fdfa8263dd6bb8fa43a3389b",
"structMatchRender3DTuning_1_1Rig.html#a4a5e3e414efe6cc770bcded7452bfa9c",
"structMatchRenderTouchlinePerson.html#a9d0e24cf81c3abe4b1fd4a84d33da3c8a11a755d598c0c417f9a36758c3da7481",
"structMatchReport.html#a0c3c8204abc45858571191ee92885b8b",
"structMatchSceneTuning_1_1Pitch.html#a9ce788b17b812822798d42e7a98fe979",
"structMatchStats.html#a85aceefecd24dfd8b5381641a899ffb7",
"structMatchTuning_1_1Ball.html#a36f3a4581d39c01b22456dd04f8fe54c",
"structMatchTuning_1_1Defending.html#a24eae64b6bbe81253cf0da66b5ed9ad8",
"structMatchTuning_1_1FirstTouch.html#ae4f4712b6525d90511e11380de6239c8",
"structMatchTuning_1_1Passing.html#aa46a4e48660344d847638e90d67ce81d",
"structMatchTuning_1_1SetPiece.html#a714d432e3c7592144fcfc1db8ac09a94",
"structMatchTuning_1_1Stride.html#a46b78ac73616c2950fe27d26cd131345",
"structMatchTuning_1_1Timing.html#ac9f98715c8b016fcca8bcfb16a8e7bca",
"structNamePool.html#ae0e509e7d1c0c73f6c06386bf2bbb20e",
"structOfferRound.html#affd815f916a9a8d393905ff95d5a9fd3",
"structPlayerAnalyticsRow.html#aaa58746abb8b5daa92358c345014f103",
"structPlayerRig_1_1StrideInput.html#ac0c7320f562f2f790e435ca42f82412a",
"structPreseasonScene_1_1FriendlyLine.html#aa43cd5f1a2ee7f81d53bfe423b81b2a4",
"structReservesScene_1_1TableLine.html",
"structScenarioDecision.html#aaa22a819a17e4ebb8636add0859052ab",
"structSeasonReviewModel_1_1EventNames.html#a7f50f9260eef2137fc3b72ff4d4ac42a",
"structSquadComparisonRow.html#a3f4f239d1a608101ae8d77f700e7679f",
"structStaffEffects.html#a3bc56b1dd692b3fd0ed214e780b5c830",
"structTalkListener.html",
"structTouchKnobInfo.html",
"structTransferMarketScene_1_1SquadRow.html#a01a192a218f33766df0e62ad6fb98321",
"structTransferNegotiation_1_1SquadFit.html#a517ec82cf1b42718711a401d58089737",
"structTransferTuning_1_1Negotiation.html#ad2f28f593da73f2f8859f48ef315afca",
"structUI_1_1MoneyInputOptions.html#a04542b8834329ce5c33d5ffe561192e4",
"structWorldTuning_1_1Development.html#acc930cbe0b187ff960084eaa3e8d4138",
"structWorld_1_1LoadResult.html#a32bcda34ed46c087775aa8a14d21b867",
"synth_8cpp.html#a96c2ad5611cd5302c6e5cf2a9a4bf73b",
"training_8cpp.html#a14c85111591b0d92d9d7d01343fbaede",
"transfer__negotiation_8h.html#ac16348065bc0972cf21588fc7f36cd50a525c60bc5b6fc463f44f887863122fa4",
"widgets_8h.html#aee43f0ad965a6db9efd0b144b80348e3",
"world__rng_8h.html#a524e3a7f11d051a2d8ad8b3d22ab4407aee1532a0110d6e08d330eca2f822a8c1",
"youth__academy_8h.html#af6a90776d11e8d83a0e3eb4eba13b65e"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';