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
"classXgMapScene.html#ac29fd414b5af2623a34c85fabb8f4f2f",
"club__economy_8h.html#a3a8efa8bd6fbbb8b9472998f86d499c4",
"editor__fields_8h.html",
"globals_func_d.html",
"injury_8h.html#a36cc25ab0bb862bae4ca7565830f7807",
"interactions_8h.html#afea26ea4b7d11421992212fcd043ba2d",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084dab4b6e894569917b9ca2210bae107c888",
"manager__career_8h.html#a6e3e6bc4ea1141bb3f3de9cf8a2f95c8a87298025e6b0bf64594766abd2a04f1b",
"match__body__binturong__members_8h.html#a6bc97b9cacc28dfba4c90d86384cce1f",
"match__brain__capybara__members_8h.html#a23c1f64d9d276e5a02d9077e146ef0d8a11fc2b331ff5a046cef1c8a5080a8f33",
"match__commentary_8h_source.html",
"match__engine_8h.html#ae8b176d0be8e12cfab4b464547ab8891a62d8267e6490c2cd97fb32b7b55d0f4b",
"match__handshake__binturong__members_8h.html#a197eeb35a3c275d506439b0d0591e9ab",
"match__point_8h.html#ae3574988dc02f3ffb4826b26de69a5c6",
"match__render__snapshot_8h.html#a795958d9e9510c863d858c226751f61d",
"match__sandbox__page__ui_8h.html#af9d53987aea52c977c6ec3190bf3ba56",
"match__scene_8h_source.html",
"md_CONTRIBUTING.html#autotoc_md14",
"migrations_8h.html#a53d303531a97a1e882b21e67f2c32b82",
"namespaceContinental.html#ac2397ff13a3c01f9c0e64168bf816113",
"namespaceInteractions.html#ae9eab6279f728e3efea85fbe5814719f",
"namespaceMatchEngineInternal.html#a61de46a279d773a26698b09b9156d273",
"namespacePlayerRig.html#a03d6fa85e3be60b2cfbf681db5a6ccd8acca27e05a0d9959b296e8215620f8f72",
"namespaceScoutingTuning.html#a0295f037e5b3c77a0cafb351035267ee",
"namespaceTactics.html#ab10b653a9225df9759a89de3b05f9180",
"namespaceTransferTermsEditor.html#ab1d6bd85c8d4c409eac7de70537dd4d1",
"namespaceWorld.html#ace0dc5621c2c620153915641134e2cd0a9bfe773312569d82b4190687fdf1e669",
"national__teams_8h.html#a6193c753aa18195fe6c6da32fc956eaaa0e6813681a8b9355f59d93d912ce60f3",
"player__profile__scene_8h_source.html",
"scout__expertise_8h.html#a0ebea4fe19e6c38af56f564325e45ea7",
"squad__planner_8h.html#ad689f0a3bf94522005e5b816b6793b04a3500ba09d0538297440ca620c9dd46bf",
"structAgendaEvent.html#aeaaf7c045596e602dd603693f57f1846",
"structBoardState.html#af9689288fa8b03fcbbd79305924b8afa",
"structBuyerNegotiation_1_1BuyerContext.html#a25f7c3e2840b7868b0a58f077eea297e",
"structCompetitionView_1_1StandingRow.html#a74fbd0e1283e2120a96f7cae3dcb377c",
"structContactViewScene_1_1Inputs.html#ac7709d92a887097333aaa949e44c7c58",
"structDetailPlayer.html#ae2fd1b54f0342465b08c1971808f62fc",
"structGameController_1_1AcademyOverview.html#a2b63b14a278624c7f11b13df19c85296",
"structGameXgLegSweep_1_1Cell.html#abac1be6e02081d48ac242505b2094dff",
"structIncomingOffer.html#a55b3084b9f5fd79cadb745ba5bc3df25",
"structInternational_1_1Record.html#ab417a6e0859bca854a0e8d29fd0ea74a",
"structLab_1_1MatchSample.html#a19c7c70177fc70b114f1a08d27bdbdf6",
"structLab_1_1MatchSample.html#a8b3154ccca8a2c62888fdbfab25e22e2",
"structLab_1_1ReportRow.html#a00f35af7409928aab81fe6d2a710d559",
"structLeagueProfile.html#ab56affa6372fa9302d41c5e279d20af5",
"structManagerScene_1_1VacancyRow.html",
"structMatchCommandRecord.html#a697d2290e5b38fcc980944a157028347",
"structMatchEngine_1_1ForcedPass.html#a1cb1039462c1fc16b95120bb47e3ccb6",
"structMatchEvent.html#a543f95df4927b37e8b8a84a0f49da455",
"structMatchPlayer.html#ad2524759d4c838729d3c616900454e48",
"structMatchRender3DTuning_1_1Ball.html#a1df71374f27919a450a78c3a3503df5a",
"structMatchRender3DTuning_1_1Goal.html",
"structMatchRender3DTuning_1_1Rig.html#a91842dc55b3d78f57bae6e401a1b75e6",
"structMatchRenderer2D_1_1State.html#a211a48d80942d9e69840c3b66a51bf81",
"structMatchReport.html#ad98e14dac2c7190d24462b4b9feb5a43",
"structMatchSceneTuning_1_1Stadium.html#a2d5a908f1033a53bbd85719cb1f0ae37",
"structMatchStats.html#a9a5fb8ae708bb5ce3d271ae69957740e",
"structMatchTuning_1_1Ball.html#a7ec1a45bc479a4d566a61769d0486f36",
"structMatchTuning_1_1Defending.html#a50c11cee8dc01730375c7c6bef4b9602",
"structMatchTuning_1_1Goalkeeper.html#a4ffa1758176eb8416c49176e225c220d",
"structMatchTuning_1_1Passing.html#ad574304feb36bfb2363584c8dfc02791",
"structMatchTuning_1_1Shape.html",
"structMatchTuning_1_1Stride.html#aea72b8c9688f867abb32bc7fae3ea137",
"structMatchTuning_1_1Touchline.html#ab0fe12c4206bcd9fb58a969c249d56fc",
"structNationalJobOffer.html",
"structOppositionOrder.html#a898c26b95cb881f7bdcf0b2f40360b17",
"structPlayerDynamics.html#a254949ebced4dae0172c5b14c6728a5d",
"structPlayerRig_1_1TwoBone.html#a74bbc769ade555d83200d6ba7eeae2db",
"structPressJobsCapybara.html",
"structRoleProfile.html#a4a67b6ceeaa404f85568ea2c48a1727a",
"structScoutAssignment.html#ae8ae4c5a0f47f36aa8f0d785917e0902",
"structSeasonVerdictInputs.html#ae203639910df261e209e54a486123367",
"structSquadPlan.html#a4acd7cf13a02194244df048cc2451a30",
"structStaffScene_1_1PendingAction.html#a343b6bab4606e0f7bc8143f665289ab3",
"structTalkOutcome.html#afed94e692772a7d4743f0549ed616b8e",
"structTouchResult.html#a48ffec6a3e1f262aa04374b7d2e8360f",
"structTransferMarketScene_1_1TargetRow.html#a24a885ca5b2f91916ed2b01244babf9b",
"structTransferNegotiation_1_1Valuation.html#a686723956eddef9fc4b87ffc372424d1",
"structTransferTuning_1_1Valuation.html#a0f4c342dac46302b9e1a57a4f4776527",
"structVacancy.html#af558f5ff8c86bce38349868cf75ea4d3",
"structWorldTuning_1_1Finance.html#af1c096674b7210529024f993f6945214",
"structWorld_1_1Region.html",
"tactics_8cpp.html#a989c897a1c06771b16afe0d98da20460",
"training_8cpp.html#ad6430d50a6974114a5c159d285bd62b7",
"transfer__negotiation_8h.html#ae57dd911ea66a593cdaf297aed3eaa68",
"world__combine_8h.html#a477f775553108ff0ec42e83ffa83a952",
"world__runtime_8cpp.html#aec37918a75be4bde73cf849e6bdfe6b1"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';