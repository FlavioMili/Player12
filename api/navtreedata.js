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
"classXgMapScene.html#a902618a0833501b2162edfbd60775870",
"club__economy_8cpp.html#a7e02210046065ddb4bc41d53a863fdcd",
"dir_e95c27c36958c1b6c7cdcdab3867624d.html",
"global_8h.html#a5490d8954e233c9eca52690f69a7e172",
"inbox__dilemma__card_8cpp.html",
"interactions_8h.html#aa8e7a97ca6d6cad147e8a063859337ffa38a4235e931c8cad1dc6267354022db5",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da8d36b361a4794422c70681586a957350",
"manager__career_8h.html#a4c72aaa98b6dec8cb28a2faf31fe6c0e",
"match__body__binturong__members_8h.html#a3e756a03e5c20483408c568333665ca0",
"match__brain__capybara__members_8h.html#a02d342486577495043ba86f00d629d9b",
"match__changes_8h.html#aa0c7a8c1fad8daa8c2b7ab93d1d22c9ba428c1847c94e47645196d33c19d8f5f2",
"match__engine_8h.html#abda29f16afa6758b217a10755c432d2baad70de8c964b79a3046bdbd709d468c5",
"match__ground_8h.html#afcbe5557ea10bcab0a8788c72beec58f",
"match__player__rig_8h.html#a3b0f2b33465a0d91a5b987a01b7ee1be",
"match__referee__binturong__members_8h.html#ac6ef80445b936300ac5f1545d76000c9",
"match__sandbox__page__ui_8h.html#a20b61118cb6f9b2a5bd9ba3fd0f8ffc0",
"match__sandbox__typography_8h.html#a1d0370cb119f81aadf46610b13b34ad2",
"match__touchline_8h.html#ac982d385be82d25ff5277868a31634b7",
"mentoring_8h.html#a18a3f2780dfeb32c1c2e4421ce111265a0e2017ff1fd991136e20c381deac64bd",
"namespaceCompetitionView.html#a8337b9df30413062aaab6b87b0508a78",
"namespaceInput_1_1Ids.html#aab2651cf9db1f5d1846618a644702f5c",
"namespaceMatchChanges.html#ab97632059aaace8971a7a47c0d10d7c5a61e4884ee75d210eadd9695b29505c64",
"namespaceOppositionRules.html#af125c4e38043b6ecfd5d872badd9b291",
"namespaceSandboxPageUI.html#af24215d888c2feb41ef3ea87cc9a9782",
"namespaceStories.html#a4e198b83b58a2c1213e11d450695dade",
"namespaceTransferNegotiation.html#ac16348065bc0972cf21588fc7f36cd50ab6cb75cc54a5888e685f4ee814b0876f",
"namespaceWorld.html#a8050d443f9f9fecaa3571ac5a373f89aa30157a81363c10bfa24a5f9ff901ccf9",
"national__job_8h.html#a85e27015bc99f80cf1847ac30b01c82aaa60852f204ed8028c1c58808b746d115",
"opposition__report_8h.html#ab1c12d8ff77fba38afd3a22a73ddf7d8",
"runtime__paths_8h.html",
"settings__manager_8h_source.html",
"stories_8h.html#ae8fc5ec958770d095b5670dfa83a38f6",
"structBenchSpec.html#a85776a85bfa94e0078da0ccddd0efaa2",
"structBrainFlow_1_1Option.html",
"structClubStature_1_1Honours.html#a13261b6ac7dbc5fc60ef07cb080ed2e9",
"structContactRequest.html#ab4b4f19dbe2f9270dd35297049738be9a2a3cf7444e4d1a7b8ecb1f5c05a98a0a",
"structDebugInspector_1_1PlayerTotals.html#ac1e03d49313efd39e23a482a76fc9e4e",
"structFinanceTransaction.html#a4a836893db3d9c41dd44986de7908b0c",
"structGameController_1_1YouthPlayerView.html#a79d3a89171d50c674f1cee94c68fb227",
"structInboxDilemmaCard_1_1EffectLine.html",
"structInternational_1_1Fixture.html#a7e963c4bbba0a10972efb89676d0e383",
"structLab_1_1MatchSample.html#a008c72e04de30b6414cecf36540374f2",
"structLab_1_1MatchSample.html#a78a8c85ee7f4f1c06f81e4d4c4729b9e",
"structLab_1_1MatchSample.html#ae195806f47dd8b983a8d6837d18b4236",
"structLab_1_1TierVitals.html#a69745861e52374c3bf36975f69faee21",
"structManagerScene_1_1NationalOfferRow.html#a3332f93c589a47733655a0f9edfc75ea",
"structMatchChanges_1_1ShoutInfo.html",
"structMatchEngine_1_1EnduranceLanes.html#abc5ad786da79e932d47e4b8879d4f5cf",
"structMatchEngine_1_1ShotBounce.html#a7cb8e0b4b6be56ed3248770d267b8297",
"structMatchPlayer.html#a49f3fc308a53966bf255fbab743e3427",
"structMatchRender2DTuning_1_1RefereeSignal.html#afd7373ed45a1dc3594c75933cac526bb",
"structMatchRender3DTuning_1_1Fixtures.html#a9ae59158fb3a1c6e47495fca84dcfc8b",
"structMatchRender3DTuning_1_1Player.html#af4c481245360e63edf415916b12bc0f0",
"structMatchRenderSnapshot.html#a454a0f5d214404128c5d535b9dd45644",
"structMatchRenderer3D_1_1State.html#ab94cd9a78df296c2bda907beffc2a0dd",
"structMatchSceneTuning_1_1Marker.html#aff56c7e95e48ccccbe5b0945d1381487",
"structMatchStats.html#a5de3f7cf4c589da6503dae7112f15491",
"structMatchTuning_1_1Aerial.html#aab53a933cfb9015339397e15c1740b48",
"structMatchTuning_1_1Decision.html#a8255936c63684beee9e6a1bf6a735203",
"structMatchTuning_1_1FirstTouch.html#a58fb2032a99b570a06edf3c4a8230e5c",
"structMatchTuning_1_1Passing.html#a64babba00222ec1dea6773cc583ca304",
"structMatchTuning_1_1Rules.html#a4ca2aa8d7d2c6b162ce03b1cbff05685",
"structMatchTuning_1_1ShotBlock.html#abe2f886a65b546241de3c57c99a5222e",
"structMatchTuning_1_1Substitution.html#ae51bdf62163805ae8659404f57aad4c5",
"structMigrations_1_1MigrationReport.html#a50cc5e763671e46d6914ce4b11392441",
"structNumberFormat_1_1Locale.html#a8b277186726e53880ece5ad61e59d89c",
"structPlayerAgent_1_1Demands.html#a9f331400228b01ec8b89cac494a6fb4e",
"structPlayerRig_1_1GaitBands.html#a5cf4f0eccbdba769f051c4a95792427f",
"structPossessionSnapshot.html#a6e1678ca79bb5eaed2f23f3337fe3d48",
"structRenderMath_1_1Vec4.html#ab329cc18ae13965098689627c546857e",
"structSaveInspection.html#a8c99f9044d31655a3b230ff99d93e7d1",
"structSeasonReview.html#a5ca0ca681d085830d18bfcf18f2e04a9",
"structSideSummary.html#ad86e48d2c425231cccb9dafa8f8c07a2",
"structStadium3D_1_1PitchGrid.html#a430761254c6cd2c07853713530ef050c",
"structSupporterReason.html#a8208e929c42407aa07bf819f88d399e2",
"structTimelineEntry.html#abf285c7ab9b58b373b96b56480bb3438",
"structTransferMarketScene_1_1OfferDialog.html#ab0528f10add61600d9eba18af912ae73",
"structTransferNegotiation_1_1PositionNeed.html#ae7bf309e00a8450ea7addbf72d17f595",
"structTransferTuning_1_1Negotiation.html#a259f24d20093ac47c6895429502ec05e",
"structTrueView_1_1Tuning.html#af0eae1b5c37151ae3f39fd6d2e53be2e",
"structWorldEditorScene_1_1State.html#af347cf308e2b677f726bc9421448ad89",
"structWorld_1_1Issue.html#a8eaacc73d8b5f505ddae0b15ded4a859",
"structZoneRecordings_1_1Replay.html#a60d18333ac412212d9dcf8df2210994d",
"theme_8h.html#a89571a2b3b81b6c1e7d24f0d8f1a19b2",
"transfer__negotiation_8h.html#a3cf5b0d9b3ca0166c43652df30d2a063",
"widgets_8h.html#a63201059a21d235f2b349ae2ba50ecb2",
"world__library_8h.html#aa2d444395b21f616beca179456c771f8",
"youth__academy_8h.html#a652063a7a026cd025f686c64f67fd210"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';