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
"classGame.html#abe83a5a333c166a7ae0ae579e49fdbcf",
"classGameController.html#a7089a7f1a1a23afb47242d531389cf99",
"classGameController.html#af4ebd854a22a502043045b021ed4c781",
"classGameXgSweep.html#ab3c2db8e315ca70c6529972d6d077d59",
"classInteractionSystem.html#a0bd601f0cba2274b90254d704f547c1b",
"classLogger.html#ad9f38f9cc2d75a6207f4972427aa74f1",
"classManagerCareer.html#a7ea7808cdef2ad229b6703eaae8f48d7",
"classMatchAudio.html#a6048ee07f70d2913a872726af844de7d",
"classMatchEngine.html#a23a5087f7fa2c8dc3dc8821c98d06677",
"classMatchEngine.html#a5b08975bc47993e22451a142d0a69de7",
"classMatchEngine.html#a8dd4eb4b082354a76953f55729e2edbc",
"classMatchEngine.html#ad0bf6c33ae1226c0645d8bd1efba1417",
"classMatchInsightsView.html#aff4730cdfa2d332a45344039697d12b7",
"classMatchScene.html#a0618a131c3a4040663fa7bd0a4135b4b",
"classMatchTracker.html#a957f22627d1f37e5158e3a811d8a85bd",
"classNavHistory.html#ae43a026958c6c7c88961d53685273463",
"classPlayerProfileScene.html#a514a9702a52d2cdf5136e74ee1665855",
"classReservesScene.html#a5632bb604b4e970369f95fc0f01e44e4",
"classSandboxSplashScene.html#a7193d5ae5848c765ccae26c32a36dd24",
"classScoutingSystem.html#ac2483c42115c2266ac863b318d29df4f",
"classSkillTrainingDialog.html#a23af9f374e165480215c23232617f1f8",
"classStandingsScene.html#a404f382b5cc7ec5c25027ab9739303ce",
"classTeamSelectionScene.html#acb7742ba0f6852eefa196c106692462b",
"classTrainingSessionScene.html#a4fe714a24dd0c764b7230ba51fccd4e5",
"classTransferMarketScene.html#aaed56d37336c56400b4a9bdfefa50f8c",
"classWorldEditorScene.html#a776f83ebafd235883956de78cd65fa5c",
"classXgMapScene.html#a4dfe6e754b9684d9a793500ebe322a93",
"club__article_8cpp.html",
"dir_41ef5d8a90b9cc03a02949a5c062e6f0.html",
"game__controller__guidance_8cpp.html",
"icons_8h.html#a4e3e02023e3c9d99f68862819df6b608a6cadb977eb42df1fc6ab3887104fe85e",
"interactions_8h.html#a2e37346dfbf84b788f61d7e3ef3cb150aab3c1340df51028ec8500a61b7de8bf6",
"languages_8h.html#a15be38758ec16bd1229f53bd53c7084da35357b9c8fe4d3273d0237ecc8ff2e75",
"management__scene_8h.html#a89a748f14a9364b02901a7cba7018997",
"match__body_8h.html#a0ac9259e69087864cc3813503f23d872",
"match__brain__aardvark__members_8h.html#a02f35ef6e01522afd44fe62e7614b0e6",
"match__brain__capybara__members_8h.html#abb9c8e7980bef4afabfe2726ccc37d08",
"match__derived__stats_8h.html#ae42178eb08665e5044f49811374c7086a7f9809f57fe134f104da8cc4230da225",
"match__events_8h.html#a6af6e0b936779ad5be26463896f0e5fdaf5cf47ab06d0d98b0d16d10c82d87953",
"match__manager__binturong__members_8h.html#a039484a07b6c560a26f16bfc5167bccb",
"match__possession_8h.html#ab6201f5c903b3901ca43081d4cf1171dad618870b6c18b3fe934c53cdf911203a",
"match__sandbox__bench_8h.html#a6a4902e04452dc1e0db93bf9e467a4bc",
"match__sandbox__setup_8h.html#a6ea668aa9d149753b005b78721079683",
"match__state_8h.html#a142c3c51fd70298c409fad612830d4b5aba7dc3fa9bc0b1cd90bb51e1159d59d8",
"md_docs_2development_2release.html#autotoc_md89",
"namespaceBoardModel.html#a351df97d9e79a598857811bbcf8ef925",
"namespaceContinental.html#afae0a93505fc18e53ae33cd468800da8a5de9230d17cb4a4dc9b70c61bda7143d",
"namespaceInput_1_1Ids.html#aac8afecbb47294f178cb262fbc9cfd5d",
"namespaceMatchChanges.html#a5fccfef1a551b17e5109a38960208911",
"namespaceNextActionRules.html#aa226954a072560b1a43b268ff1d549ed",
"namespaceRuntimeEditor.html#a99a5437172bf91a9e7b34994a92381e9",
"namespaceStadium3D.html#acd739eb379404c05a4c7767884d06004",
"namespaceTrainingGround.html",
"namespaceUI.html#a7409ffc0db3fe8962d3693a6e9c9db97",
"namespaceYouthModel.html#af85245cf0cbe55279b3e27c78d307545",
"next__action_8cpp.html",
"player__habits_8h.html#a8e6624569e6f6fb8860b1abf04daf38f",
"runtime__editor__validation_8cpp.html#a93cca6fcc4188cc2fe249ebcd643a1be",
"season__review_8h.html",
"staff__careers_8h.html#a3951cd58ba63bcf015aca19b18bfb5a5",
"structAudio_1_1CrowdBed_1_1Channel.html#a060276809af8dde48c386612c03d7c03",
"structBoardRequestsScene_1_1RequestLine.html#ae8530d9a6f2cbe254aa40585329c02be",
"structBrainFlow_1_1Weight.html",
"structClubVision.html#a6918e0b7cbc200a16ed0fc8aeaa154c2",
"structContactRequest.html#ab4b4f19dbe2f9270dd35297049738be9af0e166c6fa2443a133f77d263161b11f",
"structDebugInspector_1_1AsOf.html#abd0ae43b9c055b7b56218a03fa510017",
"structFacilityProject.html#ac51b1e7c0f525bd2bf17e51d27046447",
"structGameController_1_1SquadNeeds.html#a18c762a5303799178eaf6f87a6060615",
"structHolidayMove.html#afbd348c6d96be55262bb73d6e2888f9e",
"structInternationalScene_1_1LeaderLine.html#ae8d2821457aa35d8af76ad4d48979e95",
"structLab_1_1LabReport.html#a1ef291cb42f9cf5c1efd0cc84639a660",
"structLab_1_1MatchSample.html#a56565ac9dfcc159da6581ad062add789",
"structLab_1_1MatchSample.html#ac687d78af982e186d3151d37b81e1756",
"structLab_1_1TacticPreset.html",
"structLoosePathPointCapybara.html#a3ee87bd392c334e8c00d6b532562ca52",
"structMatchAnalysis.html#a7a14ca4ea500a54692b1a36083c63196",
"structMatchDetail.html#af104d1c71346bd1f562100a5def30e67",
"structMatchEngine_1_1LooseBallContact.html#a1cbd8b64fe9f38415700ea91e4b8d648",
"structMatchGround_1_1Span.html#a69b8aa3f32f1dca9955da96e4a7c9de1",
"structMatchPossessionState.html#a59aba98041e3342dbdddedb21907d8f9",
"structMatchRender3DTuning_1_1Camera.html#ab498ba913abffccac9aa6c8becd289b7",
"structMatchRender3DTuning_1_1Hud.html#ab9fc6a3c4d208eeb51aea60f28db66eb",
"structMatchRender3DTuning_1_1Sky.html#add9566c363554a26fe9c1f378a827358",
"structMatchRenderer2D_1_1State.html#a6cbee56704034a58d28c327deab94b8f",
"structMatchReview_1_1TimelineFrame.html#ac2fef2f7a0497dfc09420beeba21402c",
"structMatchScene_1_1Sandbox_1_1ViewClick.html",
"structMatchStats.html#ab2d68b3a913d22e6be5dd47a2dc72776",
"structMatchTuning_1_1Collision.html#a038b13c49583917171c39998f4ad7080",
"structMatchTuning_1_1Defending.html#ae0d71e614e144d4b1c911abd5eeb1be4",
"structMatchTuning_1_1Goalkeeper.html#afd3dbe243eee01f4629c7d434c668c97",
"structMatchTuning_1_1Pitch.html#a5973ae6fa4b41532ec2a89047c831012",
"structMatchTuning_1_1Shape.html#a58ad3b0aef6b1416b3146cef3b459b9e",
"structMatchTuning_1_1Strike_1_1Cross.html",
"structMatchTuning_1_1WalkOut.html#ac878fc1ff64f8628e7ab7f30e49f216f",
"structNationalTeams_1_1Finals.html#ae9db346b137c52b46d380d7e4e149955",
"structPassDecision.html#a1170d2d63498f36e025107d83ccaf32b",
"structPlayerFace_1_1Spec.html#a8ff1ff66ae3276db1831594c91005cd5",
"structPlayerRig_1_1Swing.html",
"structPreseasonScene_1_1FriendlyLine.html#a3d4b3d47ea499f75b6a6658009e11a1d",
"structRenderMath_1_1ScreenPoint.html",
"structSandboxRecorder_1_1PhaseChange.html#a47aabcd08a0e51b0c989bdd473c07187",
"structScoutingState.html#a82edcdd62c2420f300176b7aaa263c4b",
"structShotLegs.html#aeed2b43f0cf4c3ae9109347ca84ae54f",
"structStadium3D_1_1Face.html#ab6987174d4db8913282ef23d3943bf8c",
"structStandings_1_1RaceNeed.html",
"structTeamSelectionScene_1_1LeagueEntry.html#a859bde8767b76593ec12d493d6f5f9c9",
"structTrainingScene_1_1PlayerRow.html#a07496ce7c411ff4aed706ee5e3209849",
"structTransferNegotiation_1_1ClubResponse.html#a9d4a03536f6e63f0ad71d7f4f7b1478fa64d129224a5377b63e9727479ec987d9",
"structTransferTuning_1_1Buyer.html#a4d1632698005f4962eed3de1215f4360",
"structTrueViewScene_1_1Camera.html#a74340a0ad350d3c4063fef047ae6620a",
"structWorldEditorScene_1_1State.html#a17c558afe352075995b802892ee51427",
"structWorldTuning_1_1Generation.html#ad1ed49875862450e3dfa62bed4f61f01",
"structXgMapScene_1_1Spot.html",
"tactics_8h.html#a1135a57d168b53b0cc78e60d9374021dad51f44ff76a97e47e22e43e1c0f14354",
"training_8h.html#a4f7541ba864f118a40c9dabed727f5d0a6157e8578a0a149e3c37d51f1d78b998",
"transfer__terms__editor_8h.html#a3c316579e9fda7f40c02164bfa63e5f8",
"world__document_8h.html#a763c9d6fcc944019dfda4af412a15971",
"world__schema_8cpp.html#a59ed06a77ff10ea0fa8ccc21bacd9b48"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';