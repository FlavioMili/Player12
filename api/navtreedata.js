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
"classGameController.html#afa497ca3650e511864b6cf176e77bab1",
"classGameXgSweep.html#aff44fad2f7129a726a442c345bb5fe42",
"classInteractionSystem.html#adb8dbe2235222210e1d79b2e41cc3e5b",
"classMainGameScene.html#a8f14d936ed15a758a1286588ab520d39",
"classManagerScene.html#a5bd612a3af310225eb9a5657f2bb5260",
"classMatchEngine.html#a04209a41dcec6781587711d44519f60d",
"classMatchEngine.html#a3d8920accc6f23239fd7c67ae1b5b6d4",
"classMatchEngine.html#a724b1b55dff9bbea3833fd6a8bf12291",
"classMatchEngine.html#aa71f57ccfbf8fc46b41ab2035b084678",
"classMatchEngine.html#aeb6bb6bea1e2ebe1d8b5875ba5e4fb8b",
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
"namespaceScenarioExport.html#ae57ba6e446b45b64b1ec7b2bdf0e2537",
"namespaceSupporterModel.html#a1681b238b467fdc3a0319e64b3a488f4",
"namespaceTransferNegotiation.html#af18c1169d0c21942a15eaa33bfcf31bf",
"namespaceWorld.html#a96ae327e1bce11bf377d164fd4152fa5ab2ee912b91d69b435159c7c3f6df7f5f",
"national__teams_8h.html#a1e352cdc635718cd494825bcf5e42dfb",
"player__agent_8cpp.html#add8479d8b722bb70b26a4ef3806da2b5",
"save__manager_8h.html#abf1f0af75cd8512c6f166b46bc234e67ac512b685438f41daa7386329a3b8f8d3",
"squad__planner_8h.html#a356c57ba5df2e9d6043336b7fd9c2833",
"structAcademyRatings.html#aafef8a544972c9f87954c15f96102c0c",
"structBenchTest.html#a4de62fd5b6284c750d02d7f94d3e05c2",
"structButton.html#a7c393b63851f6641fa4b5eb33d86bc54",
"structCompetitionView_1_1FixtureRow.html#adfdeff184ddc7d2977a80f26fe12590a",
"structContactSituation.html#ae2ee9db03df8a708b4b2835902c3b23c",
"structDerivedStatInfo.html#a3b845a918c74b3fe68731d9fbb8d4802",
"structFormation_1_1Slot.html#ad129e77502eae0c8902d13bb59a9a3a2",
"structGameXgBand.html#af1d484e553e6d298993dfae9ef6edeb8",
"structInboxScene_1_1Thread.html#a68f598c110a6c573e405df601730e2ce",
"structInternational_1_1GroupRow.html#aa82be555c222b55588d6e6cd46f68fc3",
"structLab_1_1MatchSample.html#a11f5241dd697c1db6dd72327ba9e5398",
"structLab_1_1MatchSample.html#a83c7b230c379d7842ad5635797950d15",
"structLab_1_1MatchSample.html#af5e9a4051775666f6c4d1b443841ceee",
"structLeagueEconomy.html#a9525e7b08ac4171bda2b2add19b0fece",
"structManagerScene_1_1PendingAction.html#ad655c14912c96664a7069a9536535affa81d5ea6ab36d1c18c1fcc69ab82d4d8d",
"structMatchChanges_1_1TacticPreset.html",
"structMatchEngine_1_1FitnessLanes.html#a7beef5136229f786442f6d7c0c05679c",
"structMatchEngine_1_1XgBreakdown.html",
"structMatchPlayer.html#a927dad111e60d0e16b4fc6ca14a475a2",
"structMatchRender2DTuning_1_1Token.html#a7c2a2fe15f9a13d89647360319c954c9",
"structMatchRender3DTuning_1_1Free.html#a88b086393996372db647119740cf5037",
"structMatchRender3DTuning_1_1Rig.html#a47609114532a4e052e9e3424d395e306",
"structMatchRenderTouchlinePerson.html#a9d0e24cf81c3abe4b1fd4a84d33da3c8",
"structMatchReport.html#a0b6bb40ec7186023a6b07d80be706191",
"structMatchSceneTuning_1_1Pitch.html#a8e874618041848eda65944f80c987b3a",
"structMatchStats.html#a8375af52ebfdf48ad3af1a7ad406e2ce",
"structMatchTuning_1_1Ball.html#a3415e67d66b1e21449e1890618f3d837",
"structMatchTuning_1_1Defending.html#a1aa8ce57d9f0bd84e2ec4b57116437af",
"structMatchTuning_1_1FirstTouch.html#ae1ab9008990e68608f7a6142ad3cf525",
"structMatchTuning_1_1Passing.html#a9ff7ed86107ef0134cf634179a0025a9",
"structMatchTuning_1_1SetPiece.html#a6c2bf9c8381561715500fee6ddad1460",
"structMatchTuning_1_1Stride.html#a38add5217b3cece1b146db912981c6aa",
"structMatchTuning_1_1Timing.html#ac8ec4abbaf405bd60234f426ff8f440e",
"structNamePool.html#ab40f720719dcbb052221de010ec1d3fb",
"structOfferRound.html#ad48fda6a0db43f9b42ce4b3b820b0796",
"structPlayerAnalyticsRow.html#a9ebc713133276b7b29cd06bf9f2f7d38",
"structPlayerRig_1_1StrideInput.html#ab495c4f0dafaf2c12963cd4d1c27cab3",
"structPreseasonScene_1_1FriendlyLine.html#a7843f1a50e0026884e0c89da541e4f90",
"structReservesScene_1_1Row.html#af5449b1713657adefc46b2645abc62e9",
"structScenarioDecision.html#a8d25bdd5e0e15f1acaac19c134c0deea",
"structSeasonReviewModel_1_1EventNames.html#a7f50f9260eef2137fc3b72ff4d4ac42a",
"structSquadComparisonRow.html#a3a92eeb0ffcb61fa8d0d24dbd8d24adc",
"structStaffEffects.html#a3b0db5ae0f493b56a07595c5b35492eb",
"structTalkContext.html#afe130209da537cbdcb0ab598ad4e6482",
"structTouchIntent.html#af12dbbf54a398d6c1ef88cb86a9c9935",
"structTransferMarketScene_1_1SquadRow.html",
"structTransferNegotiation_1_1SquadFit.html",
"structTransferTuning_1_1Negotiation.html#ad1267e5ba1bff659422bc94cde8f33ef",
"structUI_1_1MoneyInputOptions.html",
"structWorldTuning_1_1Development.html#aa4b71fd1574a82dcfaeaf2fd2f6408e4",
"structWorld_1_1LoadResult.html#a32bcda34ed46c087775aa8a14d21b867",
"synth_8cpp.html#a6150639f5295064e97e299a9206d16b1",
"training_8cpp.html#a0e16137329e84f1345fa0a10d432be61",
"transfer__negotiation_8h.html#ac16348065bc0972cf21588fc7f36cd50a4eb077cc4ea051270d44c2e1192cfebe",
"widgets_8h.html#ae15e5d82b489b25c399b55ee07cd456d",
"world__rng_8h.html#a524e3a7f11d051a2d8ad8b3d22ab4407ae9f3e01335524bb27f0938d3b7d7a452",
"youth__academy_8h.html#aec36927d7064c9f8a379a3fb4c991275"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';